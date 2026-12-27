"""The shapes of the quest items. Each stands on z = 0, about 55 high, seen along y.

A texture has four quarters: the monster's skin, horn and ivory, its metal, and its glow.
"""
import math

import numpy as np

from build import ball, claw, crystal, curve, plate, tube

SKIN = ((0.02, 0.48), (0.02, 0.48))
IVORY = ((0.52, 0.98), (0.02, 0.48))
METAL = ((0.02, 0.48), (0.52, 0.98))
GLOW = ((0.52, 0.98), (0.52, 0.98))


def pipe(m, points, radii, q, sides=9, flat=1.0):
    tube(m, points, radii, sides, q[0], (q[1][1], q[1][0]), flat)


def taper(start, control, end, thick, q, m, steps=14, sides=9, flat=1.0, power=0.85):
    pipe(m, curve(start, control, end, steps), [thick * (1 - i / steps) ** power + 0.12 for i in range(steps + 1)],
         q, sides, flat)


def rod(m, start, end, r0, r1, q, sides=8, steps=4):
    start, end = np.array(start, float), np.array(end, float)
    pipe(m, [start + (end - start) * i / steps for i in range(steps + 1)],
         [r0 + (r1 - r0) * i / steps for i in range(steps + 1)], q, sides)


def blob(m, centre, radii, q, rows=8, sides=14):
    ball(m, centre, radii, q[0], q[1], rows, sides)


def slab(m, outline, depth, q):
    plate(m, outline, depth, q[0], q[1])


def circle(cx, cz, r, n, turn=0.0, star=1.0):
    return [(cx + math.cos(turn + i * math.tau / n) * r * (star if i % 2 else 1.0),
             cz + math.sin(turn + i * math.tau / n) * r * (star if i % 2 else 1.0)) for i in range(n)]


def hoop(m, centre, radius, thick, q, steps=22, start=0.0, stop=math.tau, squash=1.0):
    cx, cy, cz = centre
    points = [(cx + math.cos(start + (stop - start) * i / steps) * radius, cy,
               cz + math.sin(start + (stop - start) * i / steps) * radius * squash) for i in range(steps + 1)]
    pipe(m, points, [thick] * (steps + 1), q, 8)


def gem(m, base, top, radius, sides, turn):
    """A crystal in the glow of the texture."""
    before = len(m.uv)
    crystal(m, base, top, radius, sides, turn)
    for k in range(before, len(m.uv)):
        u, v = m.uv[k]
        m.uv[k] = (0.52 + 0.46 * u, 0.52 + 0.46 * v)


def crystals(m, r):
    for base, top, radius in (((0, 0, 0), (3, -1, 54), 8.0), ((-6, 1, 2), (-20, 2, 34), 5.0),
                              ((6, 1, 2), (19, 0, 28), 4.6), ((1, -5, 1), (6, -9, 20), 3.4)):
        gem(m, base, top, radius, 6, r.random())


def dagger(m, r):
    slab(m, [(-4.5, 17), (-6.5, 31), (-3.5, 46), (4, 59), (6.5, 45), (3.5, 32), (5, 17)], 2.0, METAL)
    slab(m, [(-14, 11), (-7, 19), (0, 16), (7, 19), (14, 11), (6, 13), (0, 9), (-6, 13)], 3.0, SKIN)
    pipe(m, curve((0, 0, 0), (0.6, 0, 6), (0, 0, 12), 8), [2.7, 2.2, 2.6, 2.2, 2.6, 2.2, 2.6, 2.2, 2.7], SKIN, 8)
    blob(m, (0, 0, 1), (3.6, 3.6, 3.6), GLOW)
    blob(m, (0, -2.6, 15), (2.6, 2.0, 2.6), GLOW)


def sword(m, r):
    """A broken blade with its hilt."""
    slab(m, [(-5.5, 20), (-5.5, 44), (-2, 41), (0, 52), (3, 46), (5.5, 55), (5.5, 20)], 2.2, METAL)
    rod(m, (0, -2.4, 21), (0, -2.4, 40), 1.1, 0.5, GLOW, 6)
    slab(m, [(-15, 15), (-13, 22), (0, 20), (13, 22), (15, 15), (0, 14)], 3.4, SKIN)
    rod(m, (0, 0, 3), (0, 0, 15), 2.8, 2.8, SKIN)
    blob(m, (0, 0, 3), (4.2, 4.2, 4.2), METAL)


def axe(m, r):
    rod(m, (-8, 0, 1), (7, 0, 52), 2.4, 2.2, SKIN)
    slab(m, [(3, 40), (-10, 54), (-20, 47), (-23, 36), (-18, 25), (-9, 24), (-6, 33), (1, 32)], 2.6, METAL)
    slab(m, [(5, 44), (15, 49), (13, 38), (3, 37)], 2.0, METAL)
    blob(m, (2, -3, 38), (3.2, 2.6, 3.2), GLOW)
    blob(m, (-8, 0, 2), (3.6, 3.6, 3.6), METAL)


def hammer(m, r):
    rod(m, (0, 0, 0), (0, 0, 36), 2.6, 2.4, SKIN)
    rod(m, (-17, 0, 43), (17, 0, 43), 9.5, 9.5, METAL, 10)
    for x in (-18, 18):
        blob(m, (x, 0, 43), (3.0, 10.5, 10.5), SKIN)
    blob(m, (0, -9.5, 43), (4.2, 2.8, 4.2), GLOW)
    blob(m, (0, 0, 55), (3.4, 3.4, 5.0), IVORY)


def spearhead(m, r):
    slab(m, [(0, 58), (-8, 40), (-4, 36), (-11, 26), (-3, 29), (-2.5, 20), (2.5, 20), (3, 29), (11, 26), (4, 36),
             (8, 40)], 3.0, METAL)
    rod(m, (0, -3.0, 30), (0, -3.0, 50), 1.0, 0.3, GLOW, 6)
    rod(m, (0, 0, 2), (0, 0, 21), 2.4, 3.2, SKIN)
    for z in (17, 20):
        hoop(m, (0, 0, z), 3.6, 1.0, IVORY, squash=0.12)
    for x in (-5, 5):
        taper((x * 0.5, 0, 18), (x * 1.8, 0, 12), (x * 1.5, 0, 1), 2.4, SKIN, m, 8, 6)


def arrows(m, r):
    for x0, x1, top in ((-9, -15, 48), (0, 1, 57), (9, 15, 46)):
        rod(m, (x0 * 0.4, 0, 1), (x1, 0, top), 1.2, 1.2, SKIN, 6)
        slab(m, [(x1, top + 9), (x1 - 4, top - 2), (x1, top + 1), (x1 + 4, top - 2)], 1.6, METAL)
        for way in (-1, 1):
            slab(m, [(x0 * 0.45, 4), (x0 * 0.45 + way * 4.5, 1), (x0 * 0.55 + way * 4.5, 10), (x0 * 0.6, 13)],
                 0.6, GLOW)
    hoop(m, (0, 0, 20), 7.0, 1.6, IVORY, squash=0.28)


def claws(m, r):
    blob(m, (-2, 0, 9), (14, 9, 9.5), SKIN)
    for x, lean, length, thick, z in ((-11, -0.25, 33, 4.8, 13), (-2, 0.0, 41, 5.6, 15), (7, 0.3, 30, 4.4, 12)):
        claw(m, (x, 0, z), lean, length, thick)
        for k in range(len(m.uv) - 12 * 8 * 6, len(m.uv)):
            u, v = m.uv[k]
            m.uv[k] = (0.52 + 0.96 * u, 0.02 + 0.46 * v)


def paw(m, r):
    claws(m, r)
    for i in range(44):
        a = i * 2.39996
        start = np.array((-2 + math.cos(a) * 12.5, math.sin(a) * 8.0, r.uniform(3, 13)))
        end = start + np.array((math.cos(a) * r.uniform(2, 5), math.sin(a) * r.uniform(1, 3), -r.uniform(5, 10)))
        end[2] = max(end[2], 0.0)
        taper(start, (start + end) / 2, end, 1.7, SKIN, m, 2, 4)


def talon(m, r):
    taper((-12, 0, 13), (-6, 0, 58), (21, 0, 50), 8.0, IVORY, m, 16, 10, 0.7)
    blob(m, (-12, 0, 11), (9, 8, 9), SKIN)
    for x, z in ((-19, 4), (-11, 2), (-4, 5)):
        taper((-12, 0, 10), (x, 0, z + 4), (x, -2, 0), 3.6, SKIN, m, 6, 6)
    hoop(m, (-10.5, 0, 17), 8.0, 1.8, METAL, squash=0.3)


def fangs(m, r):
    taper((-7, 0, 14), (-10, 0, 46), (16, 0, 55), 7.5, IVORY, m, 14, 9, 0.75)
    taper((8, 0, 12), (9, 0, 29), (20, 0, 35), 4.6, IVORY, m, 10, 8, 0.75)
    blob(m, (0, 0, 9), (16, 8.5, 9), SKIN)


def tooth(m, r):
    blob(m, (0, 0, 34), (15, 10, 13), IVORY)
    for x, y in ((-8, -3), (8, -3), (-8, 3), (8, 3)):
        blob(m, (x * 0.85, y, 43), (5.5, 4.6, 6.5), IVORY)
    for x, lean in ((-8, -12), (8, 12)):
        taper((x, 0, 30), (x * 1.2, 0, 14), (lean, 0, 0), 7.0, IVORY, m, 10, 8, 0.6)
    hoop(m, (0, 0, 28), 13.5, 2.4, SKIN, squash=0.16)


def horn(m, r):
    path = curve((-18, 0, 10), (21, 0, 4), (16, 0, 55))
    pipe(m, path, [10 * (1 - i / 14) ** 0.85 + 0.2 for i in range(15)], IVORY, 10)
    for i in (3, 6):
        a, b = path[i], path[i + 1]
        rod(m, a, a + (b - a) * 0.5, 10 * (1 - i / 14) ** 0.85 + 1.0, 10 * (1 - i / 14) ** 0.85 + 0.9, METAL, 10, 1)
    rod(m, (-21, 0, 10.8), (-13, 0, 8.6), 11.0, 10.4, SKIN, 12, 2)


def horns(m, r):
    for way in (-1, 1):
        taper((way * 6, 0, 12), (way * 34, 0, 22), (way * 17, 0, 56), 7.0, IVORY, m, 14, 9, 1.0, 0.8)
        for z in (0.0, 1.0):
            hoop(m, (way * (11 + z * 4.5), 0, 14 + z * 4), 5.6, 1.1, METAL, squash=0.5)
    blob(m, (0, 0, 10), (11, 8, 9), SKIN)
    blob(m, (0, -7.5, 11), (3.2, 2.4, 4.0), GLOW)


def tusks(m, r):
    for way in (-1, 1):
        taper((way * 4, 0, 44), (way * 30, 0, 2), (way * 22, 0, 40) if way < 0 else (way * 24, 0, 38), 6.5, IVORY, m,
              16, 9)
    rod(m, (-9, 0, 45), (9, 0, 45), 7.5, 7.5, SKIN, 10)
    for x in (-10, 10):
        blob(m, (x, 0, 45), (2.2, 8.6, 8.6), METAL)


def eye(m, r):
    ball(m, (0, 0, 29), (18, 15, 18), IVORY[0], (IVORY[1][0] + 0.26, IVORY[1][1]), 12, 20)
    blob(m, (0, -12.0, 29), (10.0, 4.6, 10.0), GLOW, 9, 18)
    dark = ((0.06, 0.2), (0.965, 0.98))
    blob(m, (0, -16.0, 29), (3.2, 1.4, 7.0), dark, 8, 12)
    blob(m, (-4.0, -16.6, 33.5), (1.6, 0.8, 1.6), ((0.6, 0.62), (0.45, 0.47)), 5, 8)
    hoop(m, (0, -9.5, 29), 14.0, 2.2, SKIN)
    for k, (x, y, lean) in enumerate(((-9, 2, -10), (-2, 5, -3), (5, 3, 7), (11, 0, 13), (0, -2, 2))):
        taper((x * 0.7, y, 17), (x, y + 2, 7), (lean, y, 0), 3.6, SKIN, m, 8, 6)


def skull(m, r):
    blob(m, (0, 1, 33), (19, 16, 18), IVORY, 10, 18)
    blob(m, (0, -4, 17), (11, 10, 9), IVORY)
    for x in (-7.5, 7.5):
        blob(m, (x, -14.5, 30), (5.4, 3.0, 6.0), METAL)
        blob(m, (x, -16.6, 30), (2.0, 1.6, 2.2), GLOW)
        taper((x * 1.9, 2, 44), (x * 4.0, 2, 52), (x * 2.4, 2, 62), 4.0, SKIN, m, 10, 7)
    slab_points = [(0, 24), (-2.6, 18), (2.6, 18)]
    plate(m, [(x, z) for x, z in slab_points], 0.1, METAL[0], METAL[1])
    for k, q in enumerate(m.pos[-18:]):
        m.pos[-18 + k] = q + np.array((0, -15.0, 0))
    for x in (-6, -2, 2, 6):
        taper((x, -12, 13), (x, -13, 9), (x, -12, 5), 2.0, IVORY, m, 5, 5)


def bone(m, r):
    start, end = np.array((-14.0, 0, 10)), np.array((14.0, 0, 46))
    pipe(m, curve(start, (-1, 0, 27), end), [4.6 - 1.6 * math.sin(math.pi * i / 14) for i in range(15)], IVORY)
    across = np.array((0.79, 0, -0.61))
    for tip, away in ((start, -1.0), (end, 1.0)):
        for way in (-1.0, 1.0):
            blob(m, tip + across * way * 4.4 + np.array((0.61, 0, 0.79)) * away * 2.0, (5.8, 5.2, 5.8), IVORY, 7, 11)
    for t in (0.45, 0.55):
        c = start + (end - start) * t
        rod(m, c - (1.2, 0, 1.5), c + (1.2, 0, 1.5), 4.6, 4.6, SKIN, 9, 1)


def ribs(m, r):
    rod(m, (0, 6, 4), (0, 6, 54), 3.4, 2.8, IVORY)
    for i in range(5):
        z, w = 46 - i * 8.5, 19 - abs(i - 1.5) * 2.6
        for way in (-1, 1):
            taper((way * 1.5, 6, z + 2), (way * w * 1.5, 2, z + 3), (way * 3.5, -8, z - 6), 3.0, IVORY, m, 12, 6,
                  power=0.35)
    blob(m, (0, -4, 30), (5.5, 4.5, 6.5), GLOW)
    blob(m, (0, 6, 57), (5, 5, 4), SKIN)


def pelt(m, r):
    """A rolled hide, tied with cord, its end hanging open."""
    rod(m, (-20, 0, 34), (20, 0, 34), 13, 13, SKIN, 14)
    for x in (-20, 20):
        for radius in (11.0, 7.0, 3.0):
            hoop(m, (x * 1.02, 0, 34), 0.1, radius * 0.6, SKIN, 6)
        blob(m, (x * 1.0, 0, 34), (2.0, 11.5, 11.5), IVORY)
    for x in (-10, 10):
        rod(m, (x - 1.4, 0, 34), (x + 1.4, 0, 34), 14.2, 14.2, METAL, 14, 1)
    slab(m, [(-19, 30), (-21, 10), (-15, 14), (-11, 3), (-5, 11), (1, 0), (6, 12), (13, 5), (15, 14), (21, 9),
             (19, 30)], 2.0, SKIN)


def mane(m, r):
    for i in range(90):
        x, z = r.uniform(-9, 9), r.uniform(34, 46)
        end = (x * r.uniform(1.4, 2.6) + r.uniform(-4, 4), r.uniform(-7, 7), r.uniform(0, 16))
        taper((x, r.uniform(-4, 4), z), (x * 1.8, end[1] * 1.3, z - 8), end, 2.4, SKIN, m, 7, 5)
    rod(m, (0, 0, 40), (0, 0, 52), 9.5, 6.0, METAL, 12)
    hoop(m, (0, 0, 55), 5.0, 1.6, IVORY)
    blob(m, (0, -8.5, 45), (3.4, 2.4, 3.4), GLOW)


def scales(m, r):
    for row, (z, count) in enumerate(((36, 2), (24, 3), (13, 2), (3, 1))):
        for i in range(count):
            x = (i - (count - 1) / 2) * 15.0
            y = -row * 2.2
            before = len(m.pos)
            slab(m, [(x - 8.5, z + 14), (x - 9.5, z + 7), (x, z - 3), (x + 9.5, z + 7), (x + 8.5, z + 14),
                     (x, z + 17)], 2.6, SKIN)
            for k in range(before, len(m.pos)):
                m.pos[k] = m.pos[k] + np.array((0.0, y, 0.0))
            rod(m, (x, y - 3.0, z + 1), (x, y - 2.6, z + 12), 0.3, 1.3, IVORY, 5)


def tail(m, r):
    path = curve((-17, 0, 6), (26, 0, -4), (13, 0, 30), 10) + curve((13, 0, 30), (0, 0, 60), (-15, 0, 46), 9)[1:]
    n = len(path)
    pipe(m, path, [8.5 * (1 - i / (n - 1)) ** 0.7 + 0.5 for i in range(n)], SKIN, 10)
    for i in range(2, n - 3, 2):
        a = path[i]
        ahead = path[i + 1] - path[i - 1]
        out = np.array((ahead[2], 0.0, -ahead[0])) / np.linalg.norm(ahead)
        radius = 8.5 * (1 - i / (n - 1)) ** 0.7
        taper(a + out * radius * 0.7, a + out * (radius + 3), a + out * (radius + 5) - ahead * 0.4, radius * 0.35,
              IVORY, m, 4, 5)
    blob(m, (-18, 0, 6), (4.5, 9.0, 9.0), GLOW)


def feather(m, r):
    spine = curve((-14, 0, 0), (-6, 0, 30), (15, 0, 58), 18)
    pipe(m, spine, [1.6 * (1 - i / 18) + 0.3 for i in range(19)], IVORY, 6)
    for i in range(3, 18):
        a = spine[i]
        width = 13 * math.sin(math.pi * (i - 2) / 17) + 2
        for way in (-1, 1):
            end = a + np.array((way * width * 0.8 - 2, 0.0, 8 - way * width * 0.45))
            slab(m, [(a[0], a[2] - 2.5), (end[0], end[2] - 1), (end[0] + 0.5, end[2] + 2), (a[0], a[2] + 3)], 0.7,
                 GLOW if i > 13 else SKIN)


def plume(m, r):
    for start, control, end, q in (((0, 0, 8), (-26, 0, 30), (-19, 0, 52), SKIN),
                                   ((0, 0, 8), (2, 0, 40), (7, 0, 60), GLOW),
                                   ((0, 0, 8), (24, 0, 26), (23, 0, 45), SKIN),
                                   ((0, -2, 8), (-8, -2, 28), (-3, -2, 40), GLOW)):
        path = curve(start, control, end, 14)
        pipe(m, path, [0.4 + 7.5 * math.sin(math.pi * (i / 14) ** 0.8) for i in range(15)], q, 8, 0.25)
    rod(m, (0, 0, 0), (0, 0, 12), 2.2, 4.0, METAL)


def wing(m, r):
    arm = curve((-17, 0, 12), (-12, 0, 56), (19, 0, 51), 14)
    pipe(m, arm, [4.2 * (1 - i / 14) + 1.0 for i in range(15)], IVORY, 8)
    tips = [(20, 30), (15, 13), (4, 4), (-9, 0), (-18, 3)]
    roots = [arm[i] for i in (14, 11, 8, 5, 1)]
    for i, (x, z) in enumerate(tips):
        rod(m, roots[i], (x, 0, z), 1.8, 0.5, IVORY, 6)
    outline = [(-18, 12)] + [(float(arm[i][0]), float(arm[i][2])) for i in (2, 5, 8, 11, 14)]
    for i, (x, z) in enumerate(tips):
        outline.append((x, z))
        if i < 4:
            nx, nz = tips[i + 1]
            outline.append(((x + nx) / 2 - 4, (z + nz) / 2 + 6))
    slab(m, outline, 0.9, SKIN)
    taper((19, 0, 51), (25, 0, 56), (24, 0, 62), 2.4, METAL, m, 6, 6)


def fin(m, r):
    slab(m, [(-17, 6), (-15, 30), (-21, 52), (-8, 43), (-2, 59), (6, 40), (18, 45), (14, 29), (22, 20), (12, 6)],
         1.4, SKIN)
    for x, z in ((-19, 50), (-2, 57), (17, 44), (21, 20)):
        rod(m, (0, -1.2, 7), (x, -1.2, z), 2.0, 0.4, IVORY, 6)
    rod(m, (-17, 0, 5), (13, 0, 5), 5.0, 5.0, METAL, 10)


def shell(m, r):
    blob(m, (0, 2, 27), (23, 10, 27), SKIN, 10, 18)
    for z, w in ((12, 17), (24, 22), (36, 21), (47, 14)):
        pipe(m, curve((-w, -2, z - 4), (0, -15, z + 3), (w, -2, z - 4), 12), [1.8] * 13, IVORY, 7)
    rod(m, (0, -9, 4), (0, -9, 50), 1.6, 1.0, METAL, 6)
    for way in (-1, 1):
        taper((way * 9, 0, 48), (way * 16, 0, 60), (way * 9, 0, 64), 3.0, IVORY, m, 8, 6)


def pincer(m, r):
    blob(m, (0, 0, 13), (13, 9, 13), SKIN)
    taper((-9, 0, 18), (-28, 0, 44), (-2, 0, 60), 8.0, SKIN, m, 14, 9, 0.7, 0.7)
    taper((8, 0, 19), (22, 0, 38), (6, 0, 52), 5.6, SKIN, m, 12, 8, 0.7, 0.7)
    for x, z in ((-15, 37), (-13, 45), (12, 35)):
        taper((x, 0, z), (x + (5 if x < 0 else -5), 0, z + 1), (x + (8 if x < 0 else -8), 0, z - 1), 2.2, IVORY, m,
              5, 5)
    rod(m, (0, 0, 0), (0, 0, 5), 7.0, 8.0, METAL, 12)


def stinger(m, r):
    blob(m, (-8, 0, 16), (13, 11, 15), SKIN)
    path = curve((-4, 0, 26), (10, 0, 56), (21, 0, 34), 14)
    pipe(m, path, [6.0 * (1 - i / 14) + 1.6 for i in range(15)], SKIN, 9)
    taper((21, 0, 35), (26, 0, 22), (13, 0, 9), 4.4, IVORY, m, 10, 7)
    blob(m, (13, 0, 7), (2.6, 2.6, 3.6), GLOW)
    for z in (9, 17, 25):
        hoop(m, (-8, 0, z), 12.4 if z == 17 else 10.6, 1.0, METAL, squash=0.12)


def sac(m, r):
    blob(m, (0, 0, 23), (18, 14, 21), GLOW, 10, 18)
    blob(m, (-13, -4, 12), (8, 7, 10), GLOW)
    blob(m, (13, -3, 15), (7, 6, 9), GLOW)
    for end in ((-19, -4, 40), (-9, -12, 8), (10, -12, 9), (18, -3, 36), (0, -15, 26)):
        pipe(m, curve((0, 0, 45), (end[0] * 1.1, end[1] * 1.3, 34), end, 10), [1.7 - 0.12 * i for i in range(11)],
             SKIN, 6)
    taper((0, 0, 42), (1, 0, 56), (9, 0, 58), 4.6, SKIN, m, 8, 8, power=0.3)


def eggs(m, r):
    for x, y, z, w, h in ((-10, 0, 17, 11, 16), (11, 2, 14, 10, 14), (2, -6, 33, 11, 16), (-2, -10, 8, 7, 9)):
        blob(m, (x, y, z), (w, w * 0.9, h), GLOW, 9, 14)
        hoop(m, (x, y - 0.2, z - h * 0.35), w * 0.94, 0.9, SKIN, squash=0.16)
    for i in range(9):
        a = i * math.tau / 9
        taper((0, 0, 3), (math.cos(a) * 17, math.sin(a) * 10, -1), (math.cos(a) * 22, math.sin(a) * 12, 12), 2.8,
              SKIN, m, 8, 5)


def pearl(m, r):
    blob(m, (0, -1, 31), (13, 13, 13), GLOW, 12, 20)
    for way in (-1, 1):
        slab(m, [(way * 2, 3), (way * 24, 14), (way * 22, 28), (way * 15, 22), (way * 13, 32), (way * 8, 17)], 3.0,
             SKIN)
    for a in range(5):
        x = (a - 2) * 9.0
        taper((x * 0.3, 2, 8), (x * 1.4, 6, 34), (x * 1.6, 3, 52 - abs(x) * 0.5), 3.2, IVORY, m, 10, 6)
    blob(m, (0, 0, 6), (13, 9, 7), SKIN)


def heart(m, r):
    for way in (-1, 1):
        blob(m, (way * 8, 0, 33), (11.5, 10, 12), GLOW, 10, 16)
    pipe(m, curve((0, 0, 4), (0, 0, 20), (0, 0, 33), 10), [0.4 + 16.5 * (i / 10) ** 0.8 for i in range(11)], GLOW,
         16, 0.6)
    for way, top in ((-1, 54), (1, 57)):
        taper((way * 6, 0, 40), (way * 6, 0, 52), (way * 14, 0, top), 4.2, SKIN, m, 8, 8, power=0.25)
    for start, mid, end in (((-13, -9, 38), (-2, -14, 28), (-4, -8, 14)), ((9, -9, 43), (5, -15, 28), (9, -7, 20))):
        pipe(m, curve(start, mid, end, 10), [1.4] * 11, SKIN, 6)


def core(m, r):
    blob(m, (0, 0, 30), (13, 13, 13), GLOW, 12, 20)
    hoop(m, (0, 0, 30), 19, 2.2, METAL)
    hoop(m, (0, 0, 30), 19, 1.6, METAL, squash=0.32)
    for i in range(4):
        a = math.pi / 4 + i * math.tau / 4
        x, z = math.cos(a), math.sin(a)
        taper((x * 17, 0, 30 + z * 17), (x * 28, -2, 30 + z * 28), (x * 24 - z * 7, -4, 30 + z * 24 + x * 7), 4.0,
              SKIN, m, 8, 7)


def lens(m, r):
    blob(m, (0, -2, 33), (13, 6, 13), GLOW, 10, 20)
    hoop(m, (0, 0, 33), 16, 4.0, METAL)
    for i in range(8):
        a = i * math.tau / 8
        blob(m, (math.cos(a) * 16, -3.5, 33 + math.sin(a) * 16), (2.0, 2.0, 2.0), IVORY, 5, 8)
    rod(m, (0, 0, 0), (0, 0, 16), 4.5, 3.4, SKIN)
    for way in (-1, 1):
        taper((way * 14, 0, 44), (way * 26, 0, 52), (way * 18, 0, 62), 3.4, SKIN, m, 8, 6)


def gear(m, r):
    teeth = []
    for i in range(10):
        a = i * math.tau / 10
        for da, radius in ((-0.2, 19), (-0.12, 26), (0.12, 26), (0.2, 19)):
            teeth.append((math.cos(a + da) * radius, 28 + math.sin(a + da) * radius))
    slab(m, teeth, 3.4, METAL)
    hoop(m, (0, -3.6, 28), 12, 2.6, SKIN)
    hoop(m, (0, -4.6, 28), 5, 1.8, IVORY)
    blob(m, (0, -4.0, 28), (4.0, 2.6, 4.0), GLOW)
    for i in range(4):
        a = i * math.tau / 4 + 0.4
        rod(m, (0, -3.8, 28), (math.cos(a) * 12, -3.8, 28 + math.sin(a) * 12), 1.5, 1.5, SKIN, 6, 1)


def chain(m, r):
    for i in range(5):
        x, z = -16 + i * 8.0, 8 + i * 11.0
        hoop(m, (x, 2.0 * (i % 2), z), 8.0, 2.4, METAL, 18, squash=1.0 if i % 2 == 0 else 0.45)
    blob(m, (-19, 0, 5), (6.0, 6.0, 6.0), SKIN)
    taper((17, 0, 54), (27, 0, 62), (26, 0, 46), 4.0, IVORY, m, 10, 7)


def hook(m, r):
    rod(m, (-4, 0, 3), (-4, 0, 30), 3.2, 3.0, SKIN)
    for z in (6, 12, 18, 24):
        hoop(m, (-4, 0, z), 3.6, 0.9, IVORY, squash=0.14)
    path = curve((-4, 0, 30), (-6, 0, 66), (17, 0, 50), 12) + curve((17, 0, 50), (27, 0, 38), (13, 0, 24), 8)[1:]
    n = len(path)
    pipe(m, path, [4.4 * (1 - i / (n - 1)) ** 0.5 + 0.15 for i in range(n)], METAL, 8, 0.6)
    blob(m, (-4, 0, 30), (5.4, 5.4, 4.0), GLOW)


def shield(m, r):
    outline = [(0, 0), (-13, 10), (-20, 26), (-20, 52), (-8, 47), (-3, 55), (4, 42), (10, 50), (13, 38), (20, 41),
               (18, 24), (11, 9)]
    slab(m, outline, 3.6, SKIN)
    for a, b in zip(outline[:4] + [outline[-2], outline[-1]], outline[1:4] + [outline[-1], outline[0], outline[1]]):
        rod(m, (a[0], 0, a[1]), (b[0], 0, b[1]), 2.0, 2.0, METAL, 7, 1)
    blob(m, (-2, -3.8, 27), (6.5, 3.6, 8.0), GLOW)
    hoop(m, (-2, -3.4, 27), 9.5, 1.3, IVORY)


def crest(m, r):
    slab(m, [(0, 0), (-12, 9), (-18, 26), (-22, 50), (-11, 40), (-7, 54), (0, 44), (7, 54), (11, 40), (22, 50),
             (18, 26), (12, 9)], 4.0, METAL)
    slab(m, [(0, 9), (-9, 18), (-10, 34), (0, 30), (10, 34), (9, 18)], 5.4, SKIN)
    blob(m, (0, -5.6, 23), (4.6, 3.0, 6.0), GLOW)


def medal(m, r):
    slab(m, circle(0, 25, 24, 16, math.pi / 2, 0.78), 2.4, METAL)
    slab(m, circle(0, 25, 15, 12), 4.0, SKIN)
    hoop(m, (0, -3.0, 25), 15, 1.8, IVORY)
    blob(m, (0, -4.6, 25), (6.0, 3.0, 6.0), GLOW)
    hoop(m, (0, 0, 54), 5.0, 1.6, METAL)


def amulet(m, r):
    pipe(m, curve((-17, 0, 58), (-18, 0, 30), (0, 0, 30), 10) + curve((0, 0, 30), (18, 0, 30), (17, 0, 58), 10)[1:],
         [1.3] * 21, IVORY, 6)
    for i in range(5):
        x = (i - 2) * 6.5
        taper((x, -1, 31 - abs(x) * 0.0), (x * 1.3, -1, 22), (x * 1.7, -1, 16 + abs(x) * 0.5), 2.4, IVORY, m, 6, 6)
    slab(m, [(0, 0), (-9, 16), (-5, 27), (5, 27), (9, 16)], 3.2, SKIN)
    blob(m, (0, -3.6, 17), (4.4, 2.8, 5.6), GLOW)


def ring(m, r):
    hoop(m, (0, 0, 22), 18, 4.6, METAL, 28)
    hoop(m, (0, -3.6, 22), 18, 1.4, SKIN, 28)
    for way in (-1, 1):
        taper((way * 8, 0, 39), (way * 13, 0, 48), (way * 4, 0, 55), 3.4, SKIN, m, 8, 6)
    gem(m, (0, 0, 37), (0, 0, 56), 6.5, 6, 0.4)


def crown(m, r):
    for z, thick in ((13, 3.4), (20, 1.6)):
        ring_points = [(math.cos(i * math.tau / 28) * 19, math.sin(i * math.tau / 28) * 12, z) for i in range(29)]
        pipe(m, ring_points, [thick] * 29, METAL, 8)
    for i in range(10):
        a = i * math.tau / 10 - math.pi / 2
        x, y = math.cos(a) * 19, math.sin(a) * 12
        high = 48 if i % 2 == 0 else 36
        taper((x, y, 14), (x * 1.05, y * 1.05, high * 0.7), (x * 1.22, y * 1.22, high), 4.2, SKIN, m, 8, 6)
        blob(m, (x * 1.04, y * 1.08, 16), (2.6, 2.6, 2.6), GLOW, 5, 8)
    blob(m, (0, -13, 25), (4.6, 2.8, 6.0), GLOW)


def mask(m, r):
    blob(m, (0, 2, 29), (19, 7, 27), SKIN, 12, 18)
    for way in (-1, 1):
        slab(m, [(way * 3, 34), (way * 12, 40), (way * 14, 33), (way * 8, 29)], 0.8, GLOW)
        for k in range(len(m.pos) - 24, len(m.pos)):
            m.pos[k] = m.pos[k] + np.array((0.0, -6.2, 0.0))
        pipe(m, curve((way * 2, -5, 38), (way * 10, -7, 46), (way * 18, -3, 42), 8), [1.8] * 9, METAL, 6)
        taper((way * 13, 2, 47), (way * 28, 2, 52), (way * 21, 2, 65), 4.6, IVORY, m, 10, 7)
    rod(m, (0, -6.5, 35), (0, -8.5, 21), 1.0, 2.8, METAL, 7)
    pipe(m, curve((-8, -4.5, 14), (0, -9, 9), (8, -4.5, 14), 8), [1.3] * 9, METAL, 6)
    for x in (-4, 4):
        taper((x, -6, 13), (x, -7, 8), (x, -6, 4), 1.6, IVORY, m, 5, 5)


def helm(m, r):
    blob(m, (0, 1, 30), (18, 16, 22), METAL, 12, 20)
    hoop(m, (0, -0.5, 20), 18.5, 2.4, SKIN, squash=0.1)
    rod(m, (-12, -14.6, 31), (12, -14.6, 31), 2.2, 2.2, GLOW, 8)
    rod(m, (0, -15.6, 14), (0, -14.0, 45), 2.0, 1.4, SKIN, 7)
    for way in (-1, 1):
        taper((way * 15, 0, 38), (way * 31, 0, 40), (way * 26, 0, 62), 5.0, IVORY, m, 12, 8)
        slab(m, [(way * 9, 4), (way * 19, 10), (way * 19, 30), (way * 12, 24)], 2.6, METAL)
    pipe(m, curve((0, 6, 50), (0, -6, 66), (14, 2, 58), 10), [3.4 - 0.3 * i for i in range(11)], SKIN, 8)


def gauntlet(m, r):
    rod(m, (0, 0, 2), (0, 0, 22), 11.5, 9.0, METAL, 14)
    hoop(m, (0, -0.2, 6), 12, 1.6, SKIN, squash=0.14)
    blob(m, (0, 0, 30), (12, 8, 11), SKIN)
    for i, (x, top) in enumerate(((-8.4, 52), (-2.8, 56), (2.8, 55), (8.4, 49))):
        pipe(m, curve((x, 0, 34), (x * 1.15, -3, 46), (x * 1.2, -8, top), 6), [3.0, 3.1, 2.7, 2.9, 2.4, 2.4, 0.4],
             METAL, 7)
    pipe(m, curve((-10, -2, 27), (-22, -5, 34), (-17, -9, 45), 6), [3.6, 3.4, 3.1, 3.0, 2.6, 2.2, 0.4], METAL, 7)
    blob(m, (0, -8, 30), (4.0, 2.4, 4.6), GLOW)


def hand(m, r):
    rod(m, (0, 0, 3), (0, 0, 24), 7.0, 6.2, SKIN, 10)
    blob(m, (0, 0, 29), (10, 6, 10), SKIN)
    blob(m, (0, 0, 3), (7.6, 7.6, 3.0), GLOW)
    for x, mid, end in ((-8, (-17, -2, 45), (-15, -9, 52)), (-3, (-6, -2, 52), (-4, -11, 60)),
                        (3, (6, -2, 52), (5, -11, 58)), (8, (16, -2, 44), (15, -9, 50))):
        pipe(m, curve((x, 0, 33), mid, end, 9), [2.9, 2.9, 3.2, 2.5, 2.4, 2.8, 2.0, 1.9, 1.6, 0.6], SKIN, 7)
        taper(end, (end[0], end[1] - 4, end[2]), (end[0], end[1] - 6, end[2] - 5), 1.5, IVORY, m, 5, 5)


def knuckle(m, r):
    rod(m, (-19, 0, 20), (19, 0, 20), 5.0, 5.0, SKIN, 10)
    for i in range(4):
        x = -15 + i * 10.0
        hoop(m, (x, 0, 26), 6.4, 2.6, METAL, 18)
        taper((x, 0, 33), (x + 1, 0, 44), (x + 3, 0, 54), 3.6, IVORY, m, 8, 7)
    for x in (-19, 19):
        blob(m, (x, 0, 20), (4.0, 6.4, 6.4), METAL)
    blob(m, (0, -5.6, 17), (4.0, 2.6, 4.0), GLOW)


def hoof(m, r):
    pipe(m, curve((0, 0, 0), (0, 0, 10), (1, 0, 20), 8), [15, 14.4, 13.6, 12.6, 11.6, 10.8, 10.2, 9.8, 9.6], IVORY,
         14, 0.8)
    for i in range(70):
        a = i * 2.39996
        z = r.uniform(19, 27)
        start = (1 + math.cos(a) * 8.5, math.sin(a) * 7, z)
        taper(start, (start[0] * 1.3, start[1] * 1.3, z - 2), (start[0] * 1.45, start[1] * 1.45, z - r.uniform(5, 10)),
              1.9, SKIN, m, 4, 4)
    rod(m, (1, 0, 20), (4, 0, 54), 9.5, 7.0, SKIN, 12)
    blob(m, (4, 0, 55), (8.0, 8.0, 3.4), GLOW)
    hoop(m, (1.6, 0, 30), 10, 2.0, METAL, squash=0.2)


def spur(m, r):
    hoop(m, (-6, 0, 18), 14, 3.0, METAL, 20, math.radians(20), math.radians(340))
    rod(m, (6, 0, 22), (17, 0, 36), 3.0, 2.6, METAL)
    slab(m, circle(18, 39, 17, 16, 0.2, 0.42), 1.8, IVORY)
    blob(m, (18, -2.6, 39), (4.0, 2.4, 4.0), GLOW)
    rod(m, (-19, 0, 10), (-19, 0, 27), 3.6, 3.6, SKIN)


def rune(m, r):
    slab(m, [(-16, 2), (-19, 26), (-17, 48), (-8, 56), (7, 54), (18, 46), (16, 24), (18, 6), (4, 0)], 4.4, SKIN)
    for a, b in (((0, 12), (0, 46)), ((0, 46), (10, 36)), ((10, 36), (0, 28)), ((0, 28), (-10, 16)),
                 ((-9, 40), (0, 34))):
        rod(m, (a[0], -4.8, a[1]), (b[0], -4.8, b[1]), 1.8, 1.8, GLOW, 6, 1)


def vial(m, r):
    pipe(m, [(0, 0, z) for z in (0, 3, 10, 20, 29, 35, 39, 48)], [8, 14, 17, 15, 9, 5.2, 5.0, 5.4], GLOW, 16)
    hoop(m, (0, 0, 48), 5.4, 1.8, METAL, squash=0.2)
    hoop(m, (0, 0, 36), 6.0, 1.4, METAL, squash=0.2)
    rod(m, (0, 0, 49), (0, 0, 56), 4.4, 5.0, SKIN)
    for way in (-1, 1):
        pipe(m, curve((way * 5, 0, 44), (way * 27, 0, 30), (way * 14, 0, 8), 14), [2.0] * 15, SKIN, 7)


def lantern(m, r):
    blob(m, (0, 0, 27), (10, 10, 13), GLOW, 10, 16)
    for z in (11, 43):
        rod(m, (0, 0, z - 2), (0, 0, z + 2), 13 if z < 20 else 14, 13 if z < 20 else 11, METAL, 14, 1)
    for i in range(6):
        a = i * math.tau / 6 + 0.3
        x, y = math.cos(a) * 12.4, math.sin(a) * 12.4
        pipe(m, curve((x, y, 12), (x * 1.35, y * 1.35, 27), (x, y, 42), 10), [1.4] * 11, SKIN, 6)
    rod(m, (0, 0, 45), (0, 0, 50), 5, 2, SKIN)
    hoop(m, (0, 0, 55), 5.5, 1.5, METAL)
    rod(m, (0, 0, 0), (0, 0, 9), 4, 7, SKIN)


def ember(m, r):
    for x, z, lean, thick in ((0, 58, 6, 10), (-11, 40, -9, 6.5), (11, 44, 8, 6.5), (-4, 32, -12, 4.5),
                              (6, 28, 10, 4.0)):
        path = curve((x * 0.5, -abs(x) * 0.2, 12), (x + lean, 0, z * 0.6), (x - lean * 0.4, 0, z), 12)
        pipe(m, path, [0.3 + thick * math.sin(math.pi * (0.25 + 0.75 * i / 12)) for i in range(13)], GLOW, 8, 0.6)
    for x, y, z, w in ((-10, 0, 8, 9), (8, 1, 7, 10), (-1, -6, 6, 8), (2, 6, 9, 9)):
        blob(m, (x, y, z), (w, w * 0.8, w * 0.75), SKIN, 6, 9)


def rock(m, r):
    for x, y, z, w, h in ((0, 0, 24, 19, 22), (-14, -3, 12, 10, 12), (14, -2, 14, 11, 13), (6, -6, 40, 8, 10)):
        rows, sides = 6, 9
        bumps = r.uniform(0.75, 1.15, (rows + 1, sides))

        def point(i, k):
            down, around = math.pi * i / rows, math.tau * (k % sides) / sides
            d = np.array((math.sin(down) * math.cos(around), -math.cos(down), math.sin(down) * math.sin(around)))
            return np.array((x, y, z)) + d * (w, w * 0.8, h) * (bumps[i, k % sides] if 0 < i < rows else 1.0)

        for i in range(rows):
            for k in range(sides):
                for tri in (((i, k), (i + 1, k), (i + 1, k + 1)), ((i, k), (i + 1, k + 1), (i, k + 1))):
                    m.tri([point(*c) for c in tri],
                          [(0.02 + 0.46 * c[1] / sides, 0.02 + 0.46 * c[0] / rows) for c in tri])
    gem(m, (-4, -10, 26), (-14, -17, 42), 4.0, 5, 0.3)


def gemstaff(m, r):
    rod(m, (-8, 0, 0), (3, 0, 33), 2.4, 2.8, METAL)
    for way in (-1, 1):
        taper((3, 0, 32), (3 + way * 22, 0, 40), (6 + way * 7, 0, 60), 3.8, SKIN, m, 12, 8)
    blob(m, (5, 0, 45), (8.5, 8.5, 9.5), GLOW, 10, 16)
    for z in (8, 14):
        hoop(m, (-8 + z / 3, 0, z), 3.4, 1.1, IVORY, squash=0.2)


def leaf(m, r):
    pipe(m, curve((-12, 0, 0), (-8, 0, 24), (6, 0, 50), 12), [3.0 - 0.18 * i for i in range(13)], IVORY, 7)
    for bx, bz, ex, ez, w in ((-8, 18, -24, 34, 8), (-4, 27, 19, 30, 9), (2, 40, -13, 54, 7.5), (6, 49, 18, 62, 7)):
        along = np.array((ex - bx, ez - bz), float)
        side = np.array((-along[1], along[0])) / np.linalg.norm(along) * w
        mid = np.array((bx, bz)) + along * 0.45
        slab(m, [(bx, bz), tuple(mid + side), (ex, ez), tuple(mid - side)], 1.1, SKIN)
        rod(m, (bx, -1.3, bz), (ex, -1.3, ez), 0.9, 0.2, GLOW, 5, 1)


def root(m, r):
    rod(m, (0, 0, 40), (2, 0, 56), 9, 7, SKIN, 11)
    blob(m, (2, 0, 57), (7.4, 7.4, 2.6), IVORY)
    for end, mid, thick in (((-22, -2, 0), (-18, 0, 30), 6.5), ((20, -3, 3), (19, 0, 28), 6.0),
                            ((-7, -6, 0), (2, -4, 18), 5.5), ((8, 4, 1), (-6, 4, 16), 4.5),
                            ((-24, 0, 33), (-16, 0, 44), 3.4)):
        taper((0, 0, 42), mid, end, thick, SKIN, m, 12, 7)
    blob(m, (1, -8.6, 45), (3.6, 2.4, 4.4), GLOW)


def seed(m, r):
    blob(m, (0, 0, 27), (14, 12, 20), SKIN, 12, 18)
    for i in range(6):
        a = i * math.tau / 6
        taper((0, 0, 8), (math.cos(a) * 24, math.sin(a) * 18, 8), (math.cos(a) * 15, math.sin(a) * 12, 32), 4.2,
              SKIN, m, 10, 6)
    taper((0, 0, 44), (-4, 0, 58), (9, 0, 62), 3.6, IVORY, m, 8, 7)
    pipe(m, curve((-3, -11, 14), (6, -14, 27), (-2, -11, 42), 10), [1.6] * 11, GLOW, 6)


def bloom(m, r):
    for count, length, q, z, y in ((7, 26, SKIN, 34, 3), (6, 17, GLOW, 35, -1)):
        for i in range(count):
            a = i * math.tau / count + (0.3 if count == 6 else 0)
            path = curve((0, y, z), (math.cos(a) * length * 0.8, y, z + math.sin(a) * length * 0.8),
                         (math.cos(a) * length, y - 7, z + math.sin(a) * length), 10)
            pipe(m, path, [0.4 + length * 0.3 * math.sin(math.pi * i2 / 10) for i2 in range(11)], q, 8, 0.25)
    blob(m, (0, -4, 34), (6.5, 6.5, 6.5), IVORY)
    pipe(m, curve((0, 2, 30), (-10, 2, 14), (-3, 2, 0), 8), [2.4] * 9, SKIN, 6)
