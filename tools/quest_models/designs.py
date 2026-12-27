#!/usr/bin/env python3
"""Builds the model and texture of every quest item of the chain, and picture sheets of them.

install.py runs it.
"""
import colorsys
import io
import zlib
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

import catalogue
import monster_skins
import shapes
from build import SIZE, Mesh, render, write_bmd, write_ozj

HALF = SIZE // 2
# Monsters without a model of their own: the textures, relative to the Data folder, which stand for them.
FALLBACK = {
    15: ["Skill/bons.jpg"], 16: ["Skill/bons.jpg"], 34: ["Monster/wizard_upper_02.jpg", "Monster/wizard_head_02.jpg"],
    364: ["Monster/starp00.jpg"], 480: ["Monster/zombie02_body.jpg"], 482: ["Monster/pk_mon01.jpg"],
    484: ["Monster/pk_mon02.jpg"], 486: ["Monster/pk_mon04.jpg"], 489: ["Monster/lavagiantAa.jpg"],
}


def open_texture(data, folder, name):
    stem = Path(name).stem
    for suffix, header in ((".OZJ", 24), (".OZT", 22)):
        path = data / folder / (stem + suffix)
        if not path.exists():
            continue
        raw = path.read_bytes()
        if suffix == ".OZJ":
            return Image.open(io.BytesIO(raw[header:])).convert("RGB")
        width, height = int.from_bytes(raw[16:18], "little"), int.from_bytes(raw[18:20], "little")
        pixels = np.frombuffer(raw, np.uint8, width * height * 4, header).reshape(height, width, 4)
        pixels = pixels[::-1, :, [2, 1, 0, 3]]
        flat = np.where(pixels[:, :, 3:] > 40, pixels[:, :, :3], 0)
        return Image.fromarray(flat.astype(np.uint8))
    return None


def skins(data, models, monster):
    if monster in FALLBACK:
        found = [open_texture(data, *name.split("/")) for name in FALLBACK[monster]]
    else:
        path = monster_skins.model_file(data, models[monster])
        found = [open_texture(data, "Monster", name) for name in monster_skins.texture_names(path)]
    found = [image for image in found if image is not None]
    if not found:
        raise FileNotFoundError(f"no skin for monster {monster}")
    return found


def patches(images):
    """Square pieces of the skins, the most detailed first. Flat backgrounds and black score low."""
    result = []
    for image in images:
        big = image.resize((128, 128), Image.BICUBIC)
        for size in (64, 48):
            for x in range(0, 129 - size, 16):
                for y in range(0, 129 - size, 16):
                    part = big.crop((x, y, x + size, y + size))
                    pixels = np.asarray(part, float)
                    grey = pixels.mean(axis=2)
                    useful = ((grey > 18) & (grey < 215)).mean()
                    saturation = (pixels.max(axis=2) - pixels.min(axis=2)).mean()
                    result.append((useful ** 3 * (min(grey.std(), 55) + 0.35 * saturation), part))
    result.sort(key=lambda entry: -entry[0])
    return [part for _, part in result]


def colours(images):
    """The main colour and the liveliest colour of the skins, as hue, saturation, value."""
    pixels = np.concatenate([np.asarray(i.resize((64, 64)), float).reshape(-1, 3) for i in images]) / 255.0
    lit = pixels[(pixels.max(axis=1) > 0.12) & (pixels.mean(axis=1) < 0.85)]
    lit = lit if len(lit) else pixels
    main = np.median(lit, axis=0)
    spread = lit.max(axis=1) - lit.min(axis=1)
    lively = lit[spread >= np.percentile(spread, 96)].mean(axis=0)
    return colorsys.rgb_to_hsv(*main), colorsys.rgb_to_hsv(*lively)


def rgb(hue, saturation, value):
    return tuple(int(c * 255) for c in colorsys.hsv_to_rgb(hue % 1.0, min(saturation, 1.0), min(value, 1.0)))


def gradient(stops):
    v = np.linspace(0, 1, HALF)
    at = [s for s, _ in stops]
    column = np.stack([np.interp(v, at, [c[i] for _, c in stops]) for i in range(3)], axis=1)
    return np.repeat(column[:, None, :], HALF, axis=1)


def streaks(pixels, random, count, strength, long=True):
    image = Image.fromarray(np.clip(pixels, 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    for _ in range(count):
        x, y = int(random.integers(0, HALF)), int(random.integers(0, HALF))
        base = image.getpixel((x, y))
        shade = int(random.integers(-strength, strength + 1))
        end = (x, y + int(random.integers(6, 26))) if long else (x + int(random.integers(-9, 10)), y + int(random.integers(-9, 10)))
        draw.line((x, y, *end), fill=tuple(max(0, min(255, c + shade)) for c in base))
    return np.asarray(image, float)


def paint(images, random, variant):
    """The four quarters of an item's texture from the monster's skins."""
    pieces = patches(images)
    skin = pieces[min(variant * 7, len(pieces) - 1)].resize((HALF, HALF), Image.BICUBIC)
    skin = skin.filter(ImageFilter.UnsharpMask(2, 130, 2))
    pixels = np.asarray(skin, float)
    mean = pixels.mean()
    skin = np.clip((pixels - mean) * 1.15 + max(mean, 82), 0, 255)

    (hue, saturation, value), (lively_hue, lively_saturation, lively_value) = colours(images)
    ivory = gradient([(0.0, rgb(hue, saturation * 0.7, 0.28)), (0.4, rgb(hue, saturation * 0.45, 0.66)),
                      (1.0, rgb(hue, saturation * 0.2 + 0.08, 0.94))])
    ivory = streaks(ivory, random, 110, 34)
    gold = 0.04 <= lively_hue <= 0.16 and lively_saturation > 0.35
    metal_hue, metal_saturation = (0.11, 0.62) if gold else (hue, saturation * 0.3)
    metal = gradient([(0.0, rgb(metal_hue, metal_saturation * 0.4, 0.97)), (0.3, rgb(metal_hue, metal_saturation, 0.55)),
                      (0.55, rgb(metal_hue, metal_saturation * 0.7, 0.85)), (1.0, rgb(metal_hue, metal_saturation, 0.3))])
    metal = streaks(metal, random, 60, 26)
    glow_saturation = max(lively_saturation, 0.6)
    y, x = np.mgrid[0:HALF, 0:HALF] / HALF
    distance = np.clip(np.hypot(x - 0.5, y - 0.3) * 1.7, 0, 1)[..., None]
    bright, deep = np.array(rgb(lively_hue + 0.03, glow_saturation * 0.35, 1.0)), np.array(rgb(lively_hue, glow_saturation, 0.55))
    glow = bright + (deep - bright) * distance ** 0.7
    glow = streaks(glow, random, 45, 45, long=False)

    texture = np.zeros((SIZE, SIZE, 3))
    texture[:HALF, :HALF], texture[:HALF, HALF:] = skin, ivory
    texture[HALF:, :HALF], texture[HALF:, HALF:] = metal, glow
    texture += random.normal(0, 4, (SIZE, SIZE, 1))
    return Image.fromarray(np.clip(texture, 0, 255).astype(np.uint8))


def file_name(name):
    return "Quest" + "".join(c for c in name.title() if c.isalnum())


def build(data, out, sheets=None):
    """Writes every item's model and texture into `out`, and picture sheets into `sheets`."""
    out.mkdir(parents=True, exist_ok=True)
    models = monster_skins.monster_models()
    seen, pictures = {}, {}
    for chapter, monster, name, shape in catalogue.items():
        random = np.random.default_rng(zlib.crc32(name.encode()))
        mesh = Mesh()
        getattr(shapes, shape)(mesh, random)
        variant = seen.get(monster, 0)
        seen[monster] = variant + 1
        texture = paint(skins(data, models, monster), random, variant)
        write_bmd(mesh, file_name(name), out / f"{file_name(name)}.bmd")
        write_ozj(texture, out / f"{file_name(name)}.OZJ")
        if sheets:
            picture = render(mesh, texture, 260)
            ImageDraw.Draw(picture).text((7, 5), name, fill=(240, 240, 240), font=ImageFont.load_default(15))
            pictures.setdefault(chapter, []).append(picture)

    if sheets:
        save_sheets(pictures, sheets)


def save_sheets(pictures, folder):
    """Five chapters to a sheet, a chapter to a row."""
    folder.mkdir(parents=True, exist_ok=True)
    chapters = sorted(pictures)
    for first in range(0, len(chapters), 5):
        part = chapters[first:first + 5]
        sheet = Image.new("RGB", (70 + 8 * 264, len(part) * 264), (88, 88, 96))
        draw = ImageDraw.Draw(sheet)
        for row, chapter in enumerate(part):
            draw.text((10, row * 264 + 110), f"Ch\n{chapter}", fill=(255, 215, 120), font=ImageFont.load_default(26))
            for column, picture in enumerate(pictures[chapter]):
                sheet.paste(picture, (70 + column * 264, row * 264))
        sheet.save(folder / f"quest-items-chapters-{part[0]:02}-{part[-1]:02}.png")
