// <copyright file="TrafficReport.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.Client.Library;

using System;
using System.Buffers.Binary;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using MUnique.OpenMU.Network.Packets.ClientToServer;

/// <summary>
/// Sends, every 30 seconds, how many messages this client has sent on its game server connection. The server compares
/// the number with what it received; a program between client and server which adds or removes messages is found.
/// The report is signed, so it cannot be changed on the way without the key.
/// </summary>
internal sealed class TrafficReport : IDisposable
{
    /// <summary>The length of the report message.</summary>
    public const int Length = 31;

    private const string DefaultKey = "openmu-traffic-report-v1";

    private static readonly TimeSpan Interval = TimeSpan.FromSeconds(30);

    private static readonly byte[] Key = Encoding.UTF8.GetBytes(ReadKey());

    private readonly Action<uint> _send;
    private readonly Timer _timer;
    private uint _sequence;

    /// <summary>
    /// Initializes a new instance of the <see cref="TrafficReport"/> class and sends the first report soon.
    /// </summary>
    /// <param name="send">Sends a report with the given sequence number.</param>
    public TrafficReport(Action<uint> send)
    {
        this._send = send;
        this._timer = new Timer(_ => this.Tick(), null, TimeSpan.FromSeconds(5), Interval);
    }

    /// <summary>
    /// Writes a report into the span.
    /// </summary>
    /// <param name="span">The span, at least <see cref="Length"/> long.</param>
    /// <param name="sequence">The sequence number.</param>
    /// <param name="packets">The messages sent before this report.</param>
    /// <param name="bytes">The bytes sent before this report.</param>
    /// <returns>The length of the written report.</returns>
    public static int Write(Span<byte> span, uint sequence, uint packets, uint bytes)
    {
        var packet = new ClientTrafficReportRef(span[..Length]);
        packet.Sequence = sequence;
        packet.PacketCount = packets;
        packet.ByteCount = bytes;
        Sign(sequence, packets, bytes).CopyTo(packet.Signature);
        return Length;
    }

    /// <summary>
    /// Counts the messages in raw bytes which are sent as they are.
    /// </summary>
    /// <param name="bytes">The bytes.</param>
    /// <returns>The number of messages.</returns>
    public static int CountPackets(ReadOnlySpan<byte> bytes)
    {
        var count = 0;
        while (bytes.Length >= 2)
        {
            var length = bytes[0] switch
            {
                0xC1 or 0xC3 => bytes[1],
                0xC2 or 0xC4 when bytes.Length >= 3 => (bytes[1] << 8) | bytes[2],
                _ => 0,
            };

            count++;
            if (length <= 0 || length > bytes.Length)
            {
                break;
            }

            bytes = bytes[length..];
        }

        return count == 0 && !bytes.IsEmpty ? 1 : count;
    }

    /// <inheritdoc />
    public void Dispose() => this._timer.Dispose();

    private static byte[] Sign(uint sequence, uint packets, uint bytes)
    {
        Span<byte> data = stackalloc byte[12];
        BinaryPrimitives.WriteUInt32LittleEndian(data, sequence);
        BinaryPrimitives.WriteUInt32LittleEndian(data[4..], packets);
        BinaryPrimitives.WriteUInt32LittleEndian(data[8..], bytes);
        return HMACSHA256.HashData(Key, data)[..16];
    }

    private static string ReadKey()
    {
        // A release build can carry its own key (set at build time, never in the repository).
        var key = typeof(TrafficReport).Assembly.GetCustomAttributes<AssemblyMetadataAttribute>()
            .FirstOrDefault(a => a.Key == "TrafficReportKey")?.Value;
        return string.IsNullOrEmpty(key) ? DefaultKey : key;
    }

    private void Tick()
    {
        try
        {
            this._send(Interlocked.Increment(ref this._sequence));
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: traffic report failed: {ex.Message}");
        }
    }
}
