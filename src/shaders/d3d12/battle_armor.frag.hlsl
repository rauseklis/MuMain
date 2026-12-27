// The armour of the Battle sets: black basalt split by molten cracks, whatever colours the original has. The
// piece's texture only supplies the sculpted detail (light and shade). Direct3D 12 only; build with dxc
// (ps_6_0, and vs_6_0 -D MU_D3D12_RAW_STORAGE_BUFFER=1 for the vertex shader) and commit the .dxil.
Texture2D tex : register(t0, space2);
SamplerState s : register(s0, space2);
cbuffer FogUniforms : register(b0, space3)
{
    uint fogEnabled;
    uint alphaDiscardEnabled;
    float alphaThreshold;
    float pad0;
    float fogStart;
    float fogEnd;
    float4 fogColor;
};
struct FSInput
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
    float4 color : TEXCOORD1;
    float fogFactor : TEXCOORD2;
    float3 normal : TEXCOORD3;
    float3 viewAxis : TEXCOORD4;
    float height : TEXCOORD5;
    float3 timeCracksPaint : TEXCOORD6;
};

float2 random2(float2 p)
{
    return frac(sin(float2(dot(p, float2(127.1, 311.7)), dot(p, float2(269.5, 183.3)))) * 43758.5453);
}

float noise(float2 p)
{
    const float2 cell = floor(p);
    float2 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(random2(cell).x, random2(cell + float2(1, 0)).x, f.x),
                lerp(random2(cell + float2(0, 1)).x, random2(cell + float2(1, 1)).x, f.x), f.y);
}

float clouds(float2 p)
{
    return noise(p) * 0.55 + noise(p * 2.13) * 0.3 + noise(p * 4.37) * 0.15;
}

// Distance to the border between the nearest two cells: thin where cracks run.
float cracks(float2 p)
{
    const float2 cell = floor(p);
    const float2 f = frac(p);
    float first = 8.0;
    float second = 8.0;
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            const float2 offset = float2(x, y);
            const float2 difference = offset + random2(cell + offset) - f;
            const float d = dot(difference, difference);
            if (d < first) { second = first; first = d; }
            else if (d < second) { second = d; }
        }
    }
    return sqrt(second) - sqrt(first);
}

float4 main(FSInput input) : SV_Target
{
    const float4 texel = tex.Sample(s, input.uv);
    const float alpha = texel.a * input.color.a;
    if (alphaDiscardEnabled && alpha <= alphaThreshold) discard;

    const float time = input.timeCracksPaint.x;
    const float3 n = normalize(input.normal);
    const float edge = saturate(1.0 - abs(dot(n, normalize(input.viewAxis))));
    const float height = input.height;

    const float light = saturate(dot(texel.rgb, float3(0.299, 0.587, 0.114)) * 1.45);
    const float shade = light * light * (3.0 - 2.0 * light);
    // The lightest painted parts of any set: its ornaments and edges.
    const float ornament = smoothstep(0.55, 0.85, light);
    const float gloss = pow(saturate(abs(dot(n, normalize(float3(0.35, -0.55, 0.75))))), 22.0);
    const float rim = pow(edge, 3.0);
    float3 color;

    // Sculpted detail: how much each painted point differs from its neighbours, brought out again
    // so that plates, rivets and engravings stay readable on the dark stone.
    float2 size;
    tex.GetDimensions(size.x, size.y);
    const float2 step1 = 1.5 / size;
    const float3 weights = float3(0.299, 0.587, 0.114);
    const float around = (dot(tex.Sample(s, input.uv + float2(step1.x, 0)).rgb, weights)
                        + dot(tex.Sample(s, input.uv - float2(step1.x, 0)).rgb, weights)
                        + dot(tex.Sample(s, input.uv + float2(0, step1.y)).rgb, weights)
                        + dot(tex.Sample(s, input.uv - float2(0, step1.y)).rgb, weights)) * 0.25;
    const float relief = clamp((dot(texel.rgb, weights) - around) * 2.6, -0.16, 0.3);
    // Pale textures must still read as black stone, so light paint only lifts it a little; what stands
    // out is light catching the sculpted edges.
    const float paint = input.timeCracksPaint.z;
    color = float3(0.028, 0.024, 0.03)
          + (float3(0.21, 0.19, 0.21) * shade * light + float3(0.06, 0.05, 0.05) * light) * paint;
    color = max(color + min(relief, relief * paint), 0.015);
    const float edges = saturate(relief * 7.0);
    color += float3(0.3, 0.19, 0.12) * ornament * (0.15 + 0.85 * edges)
           + float3(0.55, 0.45, 0.42) * gloss * (0.15 + shade * 0.5);
    color *= 0.4 + 0.6 * paint; // unchanged at 1

    // How many cells the texture is cut into; fewer cells keep the lines as thin as before.
    const float cells = input.timeCracksPaint.y;
    const float2 warp = float2(clouds(input.uv * cells * 0.83), clouds(input.uv * cells * 0.83 + 9.1)) * 0.6;
    const float2 place = input.uv * cells + warp;
    const float border = cracks(place);
    // Thin lines with half a screen pixel of softness. Where a line would be finer than the screen can
    // draw, it gets dimmer instead of wider, and very fine patterns fade out, so nothing flickers.
    const float pixel = length(fwidth(input.uv * cells));
    const float nominal = 0.068 * cells / 6.0;
    const float core = max(nominal, 0.34 * pixel);
    const float soft = max(0.45 * pixel, nominal * 0.5);
    const float line0 = (1.0 - smoothstep(core - soft, core + soft, border))
                      * lerp(1.0, nominal / core, 0.15) * saturate(1.5 - pixel * 2.5);
    const float spill = 1.0 - smoothstep(0.0, core * 2.6, border);
    const float pulse = 0.55 + 0.45 * sin(height * 0.06 - time * 3.0);
    const float heat = saturate(line0 * (0.45 + pulse));
    // The molten rock lights the stone next to it.
    color += float3(0.28, 0.04, 0.0) * spill * spill * (0.35 + 0.65 * pulse);
    color = lerp(color, lerp(float3(0.95, 0.12, 0.0), float3(1.0, 0.8, 0.22), heat * pulse) * 0.82, heat);
    color += float3(1.0, 0.25, 0.02) * rim * 0.8 * paint;

    color *= lerp(float3(1.0, 1.0, 1.0), saturate(input.color.rgb * 1.4), 0.2);
    color *= min(1.0, 0.97 / max(max(color.r, color.g), max(color.b, 0.001)));

    float4 result = float4(color, alpha);
    if (fogEnabled) result.rgb = lerp(fogColor.rgb, result.rgb, input.fogFactor);
    return result;
}
