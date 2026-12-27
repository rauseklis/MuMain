"""Finds the skin textures of a monster, the way the game picks its model."""
import re
import struct
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[2] / "src/source"
XOR = [0xD1, 0x73, 0x52, 0xF6, 0xD2, 0x9A, 0xCB, 0x27, 0x3E, 0xAF, 0x59, 0x31, 0x37, 0xB3, 0xE7, 0xA2]


def enum_values(text, prefix):
    """The values of the enum members which start with prefix."""
    values, current = {}, -1
    for name, value in re.findall(r"^\s*(%s\w*)\s*(?:=\s*([^,/\n]+?))?\s*,?\s*(?://.*)?$" % prefix, text, re.M):
        if value:
            value = value.strip()
            current = int(value) if value.isdigit() else values.get(value, current + 1)
        else:
            current += 1
        values[name] = current
    return values


def monster_models():
    """{monster number: model type} read from the switch which creates monsters."""
    enums = (SOURCE / "Core/Globals/_enum.h").read_text(encoding="utf-8", errors="replace")
    numbers, models = enum_values(enums, "MONSTER_"), enum_values(enums, "MONSTER_MODEL_")
    files = [SOURCE / "Engine/Object/ZzzCharacter.cpp", *sorted((SOURCE / "World/GameMaps").glob("*.cpp"))]
    result = {}
    for file in files:
        waiting = []
        for line in file.read_text(encoding="utf-8", errors="replace").splitlines():
            label = re.match(r"\s*case\s+(MONSTER_\w+)\s*:", line)
            if label and not label.group(1).startswith("MONSTER_MODEL_"):
                waiting.append(label.group(1))
                continue
            opened = re.search(r"OpenMonsterModel\((MONSTER_MODEL_\w+)\)", line)
            if opened and waiting:
                for name in waiting:
                    if name in numbers:
                        result.setdefault(numbers[name], models[opened.group(1)])
            if re.match(r"\s*(break;|return )", line):
                waiting = []
    return result


def decrypt(data):
    out, key = bytearray(len(data)), 0x5E
    for i, byte in enumerate(data):
        out[i] = ((byte ^ XOR[i % 16]) - key) & 0xFF
        key = (byte + 0x3D) & 0xFF
    return bytes(out)


def model_file(data, model_type):
    """The model file of a model type in the game's Data folder, or None."""
    for name in ("Monster%02d.bmd" % (model_type + 1), "Monster%d.bmd" % (model_type + 1)):
        if (data / "Monster" / name).exists():
            return data / "Monster" / name
    return None


def texture_names(path):
    """The texture names of a model, mesh by mesh."""
    raw = path.read_bytes()
    data = decrypt(raw[8:8 + struct.unpack_from("<i", raw, 4)[0]]) if raw[3] == 0x0C else raw[4:]
    meshes = struct.unpack_from("<h", data, 32)[0]
    pos, names = 38, []
    for _ in range(meshes):
        verts, normals, uvs, triangles, _ = struct.unpack_from("<hhhhh", data, pos)
        pos += 10 + verts * 16 + normals * 20 + uvs * 8 + triangles * 64
        names.append(data[pos:pos + 32].split(b"\0")[0].decode("latin1"))
        pos += 32
    return names
