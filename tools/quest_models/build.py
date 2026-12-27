#!/usr/bin/env python3
"""Meshes, the shapes' building blocks, the writers of the game's model files and a preview renderer."""
import io
import math
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

XOR = [0xD1, 0x73, 0x52, 0xF6, 0xD2, 0x9A, 0xCB, 0x27, 0x3E, 0xAF, 0x59, 0x31, 0x37, 0xB3, 0xE7, 0xA2]
SIZE = 256


class Mesh:
    """Triangles with a normal and texture position of their own for every corner."""

    def __init__(self):
        self.pos, self.nrm, self.uv = [], [], []

    def tri(self, points, uvs, normals=None):
        a, b, c = (np.array(p, float) for p in points)
        flat = np.cross(b - a, c - a)
        length = np.linalg.norm(flat)
        if length < 1e-6:
            return
        for i, point in enumerate((a, b, c)):
            normal = flat / length if normals is None else normals[i] / np.linalg.norm(normals[i])
            self.pos.append(point)
            self.nrm.append(normal)
            self.uv.append(uvs[i])


def crystal(mesh, base, top, radius, sides, turn):
    """A pointed, faceted prism from base to top."""
    base, top = np.array(base, float), np.array(top, float)
    axis = top - base
    axis /= np.linalg.norm(axis)
    side = np.cross(axis, (0.0, 1.0, 0.0))
    side /= np.linalg.norm(side)
    other = np.cross(axis, side)
    length = np.linalg.norm(top - base)

    def ring(height, scale):
        return [base + axis * length * height +
                (side * math.cos(turn + i * math.tau / sides) + other * math.sin(turn + i * math.tau / sides)) *
                radius * scale * (1.0 + 0.18 * (i % 2)) for i in range(sides)]

    foot, low, high = ring(0.04, 0.55), ring(0.18, 1.0), ring(0.68, 0.82)
    for i in range(sides):
        j = (i + 1) % sides
        u0, u1 = i / sides, (i + 1) / sides
        mesh.tri((base, foot[j], foot[i]), ((u0, 1.0), (u1, 0.96), (u0, 0.96)))
        for lower, upper, v0, v1 in ((foot, low, 0.96, 0.82), (low, high, 0.82, 0.32)):
            mesh.tri((lower[i], lower[j], upper[j]), ((u0, v0), (u1, v0), (u1, v1)))
            mesh.tri((lower[i], upper[j], upper[i]), ((u0, v0), (u1, v1), (u0, v1)))
        mesh.tri((high[i], high[j], top), ((u0, 0.32), (u1, 0.32), ((u0 + u1) / 2, 0.0)))


FUR = (0.52, 0.98)  # the right half of the claw texture


def claw(mesh, root, lean, length, thickness):
    """A hooked claw growing up from root and curving forwards to a point; lean tilts it to a side."""
    steps, sides = 12, 8
    root = np.array(root, float)

    def centre(t):
        angle = math.radians(-18 + 125 * t)
        forward = length * 0.62 * (math.cos(math.radians(-18)) - math.cos(angle))
        up = length * 0.95 * (math.sin(angle) - math.sin(math.radians(-18)))
        return root + np.array((forward + lean * up, 0.0, up))

    rings, normals = [], []
    for s in range(steps + 1):
        t = s / steps
        ahead = centre(t + 0.01) - centre(t - 0.01)
        ahead /= np.linalg.norm(ahead)
        across = np.array((0.0, 1.0, 0.0))
        out = np.cross(ahead, across)
        out /= np.linalg.norm(out)
        radius = thickness * (1 - t) ** 0.8 + 0.12
        circle = [out * math.cos(i * math.tau / sides) + across * math.sin(i * math.tau / sides) * 0.72
                  for i in range(sides)]
        rings.append([centre(t) + c * radius for c in circle])
        normals.append(circle)
    for s in range(steps):
        v0, v1 = 1 - s / steps, 1 - (s + 1) / steps
        for i in range(sides):
            j = (i + 1) % sides
            u0, u1 = 0.48 * i / sides, 0.48 * (i + 1) / sides
            for corners in (((s, i, u0, v0), (s, j, u1, v0), (s + 1, j, u1, v1)),
                            ((s, i, u0, v0), (s + 1, j, u1, v1), (s + 1, i, u0, v1))):
                mesh.tri([rings[a][b] for a, b, _, _ in corners], [(u, v) for _, _, u, v in corners],
                         [normals[a][b] for a, b, _, _ in corners])


def paw(mesh, centre, radii, random):
    """The torn-off paw: a lumpy ball of the yeti's fur."""
    rows, sides = 8, 14
    centre, radii = np.array(centre, float), np.array(radii, float)
    bumps = 1.0 + random.uniform(-0.12, 0.16, (rows + 1, sides))

    def point(r, i):
        down = math.pi * r / rows
        around = math.tau * (i % sides) / sides
        direction = np.array((math.sin(down) * math.cos(around), math.sin(down) * math.sin(around), math.cos(down)))
        return centre + direction * radii * (bumps[r, i % sides] if 0 < r < rows else 1.0)

    def place(r, i):
        return (FUR[0] + (FUR[1] - FUR[0]) * i / sides, r / rows)

    for r in range(rows):
        for i in range(sides):
            for corners in (((r, i), (r + 1, i), (r + 1, i + 1)), ((r, i), (r + 1, i + 1), (r, i + 1))):
                mesh.tri([point(*c) for c in corners], [place(*c) for c in corners],
                         [(point(*c) - centre) / radii for c in corners])


def tube(mesh, points, radii, sides, u_range, v_range, flat=1.0):
    """A round (or flattened) tube along points, closed where a radius is near zero."""
    points = [np.array(p, float) for p in points]
    rings, normals = [], []
    for i, point in enumerate(points):
        ahead = points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]
        ahead /= np.linalg.norm(ahead)
        side = np.cross(ahead, (0.0, 1.0, 0.0))
        if np.linalg.norm(side) < 0.05:  # running along y
            side = np.cross(ahead, (0.0, 0.0, 1.0))
        side /= np.linalg.norm(side)
        across = np.cross(side, ahead)
        circle = [side * math.cos(k * math.tau / sides) + across * math.sin(k * math.tau / sides) * flat
                  for k in range(sides)]
        rings.append([point + c * radii[i] for c in circle])
        normals.append(circle)
    last = len(points) - 1
    for s in range(last):
        v0 = v_range[0] + (v_range[1] - v_range[0]) * s / last
        v1 = v_range[0] + (v_range[1] - v_range[0]) * (s + 1) / last
        for k in range(sides):
            j = (k + 1) % sides
            u0 = u_range[0] + (u_range[1] - u_range[0]) * k / sides
            u1 = u_range[0] + (u_range[1] - u_range[0]) * (k + 1) / sides
            for corners in (((s, k, u0, v0), (s, j, u1, v0), (s + 1, j, u1, v1)),
                            ((s, k, u0, v0), (s + 1, j, u1, v1), (s + 1, k, u0, v1))):
                mesh.tri([rings[a][b] for a, b, _, _ in corners], [(u, v) for _, _, u, v in corners],
                         [normals[a][b] for a, b, _, _ in corners])


def ball(mesh, centre, radii, u_range, v_range, rows=10, sides=16):
    """An ellipsoid whose pole faces the viewer, so that a picture on it is seen head on."""
    centre, radii = np.array(centre, float), np.array(radii, float)

    def unit(r, k):
        out, around = math.pi * r / rows, math.tau * k / sides
        return np.array((math.sin(out) * math.cos(around), -math.cos(out), math.sin(out) * math.sin(around)))

    def place(r, k):
        return (u_range[0] + (u_range[1] - u_range[0]) * k / sides, v_range[0] + (v_range[1] - v_range[0]) * r / rows)

    for r in range(rows):
        for k in range(sides):
            for corners in (((r, k), (r + 1, k), (r + 1, k + 1)), ((r, k), (r + 1, k + 1), (r, k + 1))):
                mesh.tri([centre + unit(*c) * radii for c in corners], [place(*c) for c in corners],
                         [unit(*c) / radii for c in corners])


def plate(mesh, outline, depth, u_range, v_range):
    """A flat piece with a raised middle, from an outline in the x and z plane."""
    points = [np.array((x, 0.0, z), float) for x, z in outline]
    middle = sum(points) / len(points)
    xs, zs = [p[0] for p in points], [p[2] for p in points]

    def place(p):
        return (u_range[0] + (u_range[1] - u_range[0]) * (p[0] - min(xs)) / (max(xs) - min(xs)),
                v_range[0] + (v_range[1] - v_range[0]) * (max(zs) - p[2]) / (max(zs) - min(zs)))

    for i, point in enumerate(points):
        following = points[(i + 1) % len(points)]
        for way in (-1.0, 1.0):
            top = middle + (0.0, way * depth, 0.0)
            corners = (point, following, top) if way < 0 else (following, point, top)
            mesh.tri(corners, [place(c) for c in corners])


def curve(start, control, end, steps=14):
    start, control, end = (np.array(p, float) for p in (start, control, end))
    return [(1 - t) ** 2 * start + 2 * (1 - t) * t * control + t ** 2 * end for t in (i / steps for i in range(steps + 1))]


# The textures of the following items: material on the left half, a second one on the right half.
LEFT, RIGHT, ALL = (0.02, 0.48), (0.52, 0.98), (0.02, 0.98)


def ice_texture(data):
    """Pale ice with the dark swirls of the Ice Monster turned into light inside it."""
    random = np.random.default_rng(3)
    swirls = np.asarray(skin(data, "ice_m.OZJ").resize((SIZE, SIZE), Image.BICUBIC), float).mean(axis=2)
    swirls = np.clip((swirls - np.percentile(swirls, 5)) / (np.percentile(swirls, 99) - np.percentile(swirls, 5)), 0, 1)
    v = np.linspace(0, 1, SIZE)[:, None, None]
    tip, root = np.array((190, 232, 244)), np.array((22, 70, 120))
    base = tip + (root - tip) * v ** 0.8 * np.ones((1, SIZE, 1))
    image = base * (0.72 + 0.28 * swirls[..., None]) + swirls[..., None] ** 2 * np.array((95, 120, 125))
    return speckle(Image.fromarray(np.clip(image, 0, 255).astype(np.uint8)), random, 3)


def claw_texture(data):
    """Left half horn, right half the Yeti's own fur."""
    random = np.random.default_rng(5)
    v = np.linspace(0, 1, SIZE)
    stops = [0.0, 0.3, 0.65, 1.0]  # point to root
    colours = np.array([(38, 24, 16), (122, 90, 56), (208, 182, 134), (112, 88, 66)])
    horn = np.stack([np.interp(v, stops, colours[:, c]) for c in range(3)], axis=1)
    image = Image.fromarray(np.repeat(horn[:, None, :], SIZE, axis=1).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    for _ in range(150):  # growth grooves along the horn
        x, y = int(random.integers(0, SIZE // 2)), int(random.integers(0, SIZE))
        shade = int(random.integers(-40, 37))
        base = image.getpixel((x, y))
        draw.line((x, y, x, y + int(random.integers(12, 50))), fill=tuple(max(0, min(255, c + shade)) for c in base))
    image = speckle(image, random, 5)
    fur = skin(data, "snowman.OZJ").crop((3, 45, 27, 103)).resize((SIZE // 4, SIZE), Image.BICUBIC)
    image.paste(fur, (SIZE // 2, 0))
    image.paste(fur.transpose(Image.FLIP_LEFT_RIGHT), (3 * SIZE // 4, 0))
    return image


def dagger_texture(data):
    random = np.random.default_rng(11)
    steel = gradient([0.0, 0.5, 1.0], [(238, 244, 250), (150, 160, 176), (84, 90, 104)], SIZE // 2)
    steel = speckle(grooves(steel.resize((SIZE, SIZE)).crop((0, 0, SIZE // 2, SIZE)), random, 60, SIZE // 2).resize(
        (SIZE, SIZE)), random, 4).resize((SIZE // 2, SIZE))
    hilt = crop(data, "snowking.OZJ", (0.0, 0.0, 0.6, 0.75), (SIZE // 2, SIZE))
    band = Image.new("RGB", (SIZE // 2, SIZE // 3), (126, 24, 28))
    hilt.paste(Image.blend(hilt.crop((0, 0, SIZE // 2, SIZE // 3)), band, 0.55), (0, 0))
    return halves(steel, hilt)


def eye_texture(data):
    """Top half the eyeball, seen from the pole: rings become pupil, iris and white. Bottom half the flesh."""
    random = np.random.default_rng(13)
    image = gradient([0.0, 0.12, 0.14, 0.34, 0.40, 0.46, 1.0],
                     [(10, 6, 4), (18, 8, 4), (255, 178, 30), (176, 62, 10), (70, 26, 14), (222, 206, 182),
                      (186, 96, 82)], SIZE)
    image = image.resize((SIZE, SIZE // 2))
    draw = ImageDraw.Draw(image)
    for _ in range(160):  # streaks of the iris and veins of the white
        x = int(random.integers(0, SIZE))
        draw.line((x, int(SIZE * 0.07), x + int(random.integers(-2, 3)), int(SIZE * 0.17)),
                  fill=(255, int(random.integers(120, 230)), 40))
    for _ in range(60):
        x = int(random.integers(0, SIZE))
        draw.line((x, SIZE // 2, x + int(random.integers(-14, 15)), int(random.integers(SIZE // 4, SIZE // 2))),
                  fill=(150, 30, 26))
    result = Image.new("RGB", (SIZE, SIZE))
    result.paste(speckle(image.resize((SIZE, SIZE)), random, 4).resize((SIZE, SIZE // 2)), (0, 0))
    result.paste(crop(data, "ogre.OZJ", (0.05, 0.1, 0.55, 0.55), (SIZE, SIZE // 2)), (0, SIZE // 2))
    return result


def fang_texture(data):
    random = np.random.default_rng(17)
    ivory = gradient([0.0, 0.55, 1.0], [(250, 246, 232), (214, 196, 156), (128, 92, 58)], SIZE // 2)
    ivory = speckle(grooves(ivory.resize((SIZE, SIZE)), random, 90, SIZE), random, 4).resize((SIZE // 2, SIZE))
    return halves(ivory, crop(data, "hound_head01.OZJ", (0.05, 0.02, 0.85, 0.5), (SIZE // 2, SIZE)))


def bone_texture(data):
    random = np.random.default_rng(19)
    part = np.asarray(crop(data, "../Skill/bons.OZJ", (0.0, 0.0, 0.42, 0.55), (SIZE, SIZE)), float).mean(axis=2)
    part = np.clip((part - part.mean()) / (part.std() + 1), -2, 2)[..., None]
    image = np.array((206, 192, 160)) + part * np.array((26, 26, 24))
    return speckle(Image.fromarray(np.clip(image, 0, 255).astype(np.uint8)), random, 7)


def horn_texture(data):
    random = np.random.default_rng(23)
    horn = gradient([0.0, 0.3, 0.7, 1.0], [(34, 24, 20), (96, 76, 58), (210, 196, 164), (232, 220, 190)], SIZE // 2)
    horn = speckle(grooves(horn.resize((SIZE, SIZE)), random, 120, SIZE), random, 5).resize((SIZE // 2, SIZE))
    return halves(horn, crop(data, "npc_a_05.OZJ", (0.0, 0.0, 1.0, 1.0), (SIZE // 2, SIZE)))


def crest_texture(data):
    armour = crop(data, "baron01.OZJ", (0.44, 0.56, 0.70, 0.96), (SIZE, SIZE))
    return Image.blend(armour, Image.new("RGB", (SIZE, SIZE), (196, 148, 54)), 0.25)


def encrypt(data):
    out, key = bytearray(len(data)), 0x5E
    for i, byte in enumerate(data):
        out[i] = ((byte + key) & 0xFF) ^ XOR[i % 16]
        key = (out[i] + 0x3D) & 0xFF
    return bytes(out)


def write_bmd(mesh, name, path):
    """One mesh on one bone at the origin, with a single pose."""
    count, triangles = len(mesh.pos), len(mesh.pos) // 3
    assert count < 32768
    data = bytearray(name.encode().ljust(32, b"\0"))
    data += struct.pack("<hhh", 1, 1, 1)
    data += struct.pack("<hhhhh", count, count, count, triangles, 0)
    for point in mesh.pos:
        data += struct.pack("<hh3f", 0, 0, *point)
    for i, normal in enumerate(mesh.nrm):
        data += struct.pack("<hh3fhh", 0, 0, *normal, i, 0)
    for uv in mesh.uv:
        data += struct.pack("<2f", *uv)
    for t in range(triangles):
        corners = (3 * t, 3 * t + 1, 3 * t + 2, 0)
        data += struct.pack("<bx4h4h4h", 3, *corners, *corners, *corners).ljust(64, b"\0")
    data += f"{name}.jpg".encode().ljust(32, b"\0")
    data += struct.pack("<hb", 1, 0)
    data += struct.pack("<b", 0) + b"Box01".ljust(32, b"\0") + struct.pack("<h", -1) + struct.pack("<6f", 0, 0, 0, 0, 0, 0)
    encrypted = encrypt(bytes(data))
    path.write_bytes(b"BMD\x0c" + struct.pack("<i", len(encrypted)) + encrypted)


def write_ozj(image, path):
    buffer = io.BytesIO()
    image.convert("RGB").save(buffer, "JPEG", quality=92)
    path.write_bytes(buffer.getvalue()[:24] + buffer.getvalue())


def render(mesh, texture, size=440):
    """A still picture for judging the shape; the game lights and shimmers it on top of this."""
    turn, tilt = math.radians(22), math.radians(14)
    spin = np.array(((math.cos(turn), -math.sin(turn), 0), (math.sin(turn), math.cos(turn), 0), (0, 0, 1)))
    lean = np.array(((1, 0, 0), (0, math.cos(tilt), -math.sin(tilt)), (0, math.sin(tilt), math.cos(tilt))))
    matrix = lean @ spin
    points = np.array(mesh.pos) @ matrix.T
    normals = np.array(mesh.nrm) @ matrix.T
    pixels = np.asarray(texture.convert("RGB"), float)
    lo, hi = points.min(0), points.max(0)
    scale = 0.86 * size / max(hi[0] - lo[0], hi[2] - lo[2])
    screen = np.stack(((points[:, 0] - (lo[0] + hi[0]) / 2) * scale + size / 2,
                       size / 2 - (points[:, 2] - (lo[2] + hi[2]) / 2) * scale), axis=1)
    canvas = np.full((size, size, 3), (24.0, 26.0, 30.0))
    depth = np.full((size, size), np.inf)
    light = np.array((-0.4, -0.75, 0.53))
    light /= np.linalg.norm(light)
    for t in range(len(points) // 3):
        corners = screen[3 * t:3 * t + 3]
        (ax, ay), (bx, by), (cx, cy) = corners
        area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
        if abs(area) < 1e-9:
            continue
        x0, y0 = np.maximum(np.floor(corners.min(0)).astype(int), 0)
        x1, y1 = np.minimum(np.ceil(corners.max(0)).astype(int) + 1, size)
        if x1 <= x0 or y1 <= y0:
            continue
        xs, ys = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
        w1 = ((xs - ax) * (cy - ay) - (cx - ax) * (ys - ay)) / area
        w2 = ((bx - ax) * (ys - ay) - (xs - ax) * (by - ay)) / area
        w0 = 1 - w1 - w2
        inside = (w0 >= -1e-6) & (w1 >= -1e-6) & (w2 >= -1e-6)
        z = w0 * points[3 * t, 1] + w1 * points[3 * t + 1, 1] + w2 * points[3 * t + 2, 1]
        visible = inside & (z < depth[y0:y1, x0:x1])
        if not visible.any():
            continue
        w = np.stack((w0[visible], w1[visible], w2[visible]), axis=1)
        uv = w @ np.array(mesh.uv[3 * t:3 * t + 3])
        texel = pixels[np.clip((uv[:, 1] * (SIZE - 1)).astype(int), 0, SIZE - 1),
                       np.clip((uv[:, 0] * (SIZE - 1)).astype(int), 0, SIZE - 1)]
        normal = w @ normals[3 * t:3 * t + 3]
        normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-9)
        shade = 0.45 + 0.75 * np.abs(normal @ light)
        depth[y0:y1, x0:x1][visible] = z[visible]
        canvas[y0:y1, x0:x1][visible] = np.clip(texel * shade[:, None], 0, 255)
    return Image.fromarray(canvas.astype(np.uint8))
