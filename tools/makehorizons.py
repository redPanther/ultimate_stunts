#!/usr/bin/env python3
"""Makes the backgrounds data/environment/*-horizon.png, except for the one of Kyoto, which is a photo.

usage: tools/makehorizons.py [NAME]...    for example: tools/makehorizons.py desert london

The game shows a picture eight times around the track, so its left and right sides fit together, and
it is 45 degrees wide. The middle is at the height of the eyes. All are landscapes of random
numbers, seen from the track. Some have the names of older pictures, because tracks use them. Needs
numpy and Pillow.
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

WIDTH, HEIGHT = 2048, 512
SMOOTH = 2  # so many times larger while drawing
TOP = 0.05  # height / distance at the upper side of the picture
EYES = 18.0  # m above the ground
NEAR, FAR = 340.0, 14000.0  # m
STEPS = 4500

W, H = WIDTH * SMOOTH, HEIGHT * SMOOTH
ANGLE = np.pi / 4
U = np.linspace(0, np.log(FAR / NEAR), STEPS, dtype=np.float32)[:, None]  # logarithm of the distance: far things are drawn smaller
X = ((np.arange(W) + 0.5)[None, :] / W).astype(np.float32)
R = NEAR * np.exp(U)


def mix(a, b, t):
    return a + (b - a) * (t.astype(np.float32) if isinstance(t, np.ndarray) else t)


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def noise(cells, seed, x=X, stretch=1.0):
    """Between about -1 and 1, with so many waves in the picture; the sides fit together"""
    v = U / ANGLE * cells * stretch
    rows = int(v.max()) + 2
    angles = np.random.default_rng(seed).uniform(0, 2 * np.pi, (rows, cells))
    gx, gy = np.cos(angles).astype(np.float32), np.sin(angles).astype(np.float32)
    h = x * cells
    i, j = np.floor(h).astype(int), np.floor(v).astype(int)
    fx, fy = (h - i).astype(np.float32), (v - j).astype(np.float32)
    sx, sy = fx**3 * (fx * (6 * fx - 15) + 10), fy**3 * (fy * (6 * fy - 15) + 10)

    def corner(a, b):
        c = (i + a) % cells
        return gx[j + b, c] * (fx - a) + gy[j + b, c] * (fy - b)

    return 1.5 * mix(mix(corner(0, 0), corner(1, 0), sx), mix(corner(0, 1), corner(1, 1), sx), sy)


def layers(cells, number, seed, ridges=False, gain=0.5):
    total, size, weight = 0.0, 1.0, 1.0
    for k in range(number):
        n = noise(cells * 2**k, seed + k)
        if ridges:
            n = (1 - np.abs(n) * 1.6)
            n = np.clip(n, 0, 1)**2 * weight
            weight = np.clip(1.4 * n, 0, 1)
        total = total + n * size
        size *= gain
    return total


def color(r, g, b):
    return np.array([r, g, b], dtype=np.float32)[None, None, :] / 255


def draw(name, height, paint, sun, haze, hazeDistance):
    # The slopes, and how much light they get
    step = U[1, 0] - U[0, 0]
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) / (2 * ANGLE / W * R)
    dz = np.gradient(height, step, axis=0) / R
    length = np.sqrt(dx**2 + dz**2 + 1)
    sun = [float(v) for v in np.array(sun) / np.linalg.norm(sun)]
    light = np.clip((-dx * sun[0] + sun[1] - dz * sun[2]) / length, 0, 1)
    picture = paint(height, 1 / length, light)
    fog = (1 - np.exp(-R / hazeDistance))[..., None]
    picture = mix(picture, haze, fog)

    # The first thing that is as high as a pixel hides everything behind it
    level = (height - EYES) / R
    seen = np.maximum.accumulate(level, axis=0)
    rows = TOP * (1 - 2 * (np.arange(H) + 0.5) / H)
    out = np.zeros((H, W, 4))
    for x in range(W):
        k = np.searchsorted(seen[:, x], rows)
        visible = k < STEPS
        k = np.minimum(k, STEPS - 1)
        # Between two steps, but not between a mountain and what is behind it
        before = np.maximum(k - 1, 0)
        t = np.clip((rows - level[before, x]) / np.maximum(level[k, x] - level[before, x], 1e-9), 0, 1)
        t = np.where(level[before, x] >= seen[before, x] - 1e-9, t, 1.0)
        out[:, x, :3] = mix(picture[before, x], picture[k, x], t[:, None])
        out[:, x, 3] = visible
        # The color goes on in the sky, or else the edge would be bright or dark
        first = int(np.argmax(visible))
        out[:first, x, :3] = out[first, x, :3]

    out = out.reshape(HEIGHT, SMOOTH, WIDTH, SMOOTH, 4).mean(axis=(1, 3))
    print('highest point', round(float(seen.max() / TOP), 2))
    save(name, (np.clip(out, 0, 1) * 255 + 0.5).astype(np.uint8))


def save(name, picture):
    filename = f'data/environment/{name}-horizon.png'
    Image.fromarray(picture, 'RGBA').save(filename)
    print(filename, os.path.getsize(filename) // 1024, 'kB')


def alps(winter=False):
    mountains = layers(3, 9, 40, ridges=True, gain=0.52)
    hills = layers(4, 6, 60)
    near, far = smooth(1400, 3200, R), smooth(3500, 9000, R)
    height = 3 * layers(6, 5, 70) * smooth(400, 900, R)
    height = height + near * R * 0.010 * (0.55 + 0.5 * hills) + far * R * 0.0225 * np.clip(mountains - 0.28, 0, None)

    grain, trees = layers(64, 4, 80), layers(150, 3, 90)

    def paint(h, up, light):
        meadow = mix(color(86, 122, 48), color(118, 142, 66), smooth(-0.6, 0.6, layers(10, 5, 100))[..., None])
        forest = mix(color(24, 44, 28), color(52, 78, 42), smooth(-0.7, 0.7, trees)[..., None])
        rock = mix(color(92, 90, 92), color(146, 140, 134), smooth(-0.7, 0.7, grain)[..., None])
        snow = color(244, 247, 252)
        level = h / R
        wood = smooth(-0.1, 0.12, layers(12, 5, 110) + 0.9 * smooth(1000, 2400, R) - 0.35)
        ground = mix(meadow, forest, wood[..., None])
        ground = mix(ground, rock, smooth(0.0145, 0.0205, level + 0.006 * grain)[..., None])
        cover = smooth(0.0205, 0.0285, level + 0.007 * grain) * smooth(0.62, 0.80, up + 0.14 * grain)
        ground = mix(ground, snow, cover[..., None])
        if winter:
            # Snow on the meadows, between the trees and on everything that isn't too steep
            lying = np.clip(1.0 - 0.62 * wood * smooth(-0.5, 0.5, trees), 0, 1) * smooth(0.45, 0.66, up + 0.14 * grain)
            field = mix(color(222, 230, 242), color(243, 247, 252), smooth(-0.6, 0.6, layers(10, 5, 100))[..., None])
            ground = mix(ground, field, lying[..., None])
        shadow = mix(color(105, 125, 165), color(255, 250, 240), smooth(0.0, 0.85, light)[..., None])
        return ground * shadow * 1.06

    draw('winter' if winter else 'alpine', height, paint, (-0.65, 0.55, -0.50), color(172, 194, 222), 26000.0)


def desert():
    # Table mountains: steep sides with steps, and a flat top
    shape = layers(5, 5, 215, gain=0.38)
    side = layers(40, 4, 220)
    m = shape + 0.035 * side
    far = smooth(3800, 5200, R)
    tables = 0.50 * smooth(0.30, 0.36, m) + 0.12 * smooth(0.38, 0.41, m) + 0.38 * smooth(0.43, 0.48, m)
    rubble = 0.24 * smooth(0.05, 0.34, m)
    waves = 1 - np.abs(noise(5, 230, stretch=2.2) + 0.35 * noise(11, 231, stretch=1.6))
    dunes = np.clip(waves, 0, 1)**1.5
    height = 5 * dunes * smooth(380, 900, R) + 13 * dunes * smooth(1200, 2600, R)
    height = height + far * R * 0.030 * (tables + rubble) * (0.8 + 0.35 * noise(2, 240))

    def paint(h, up, light):
        sand = mix(color(206, 164, 104), color(230, 194, 134), smooth(-0.6, 0.6, layers(9, 5, 250))[..., None])
        bands = 0.5 + 0.5 * np.sin(h / R * 1500 + 1.2 * noise(6, 260) + 0.6 * side)
        rock = mix(color(142, 70, 44), color(202, 122, 78), (0.75 * bands + 0.25 * smooth(-0.6, 0.6, side))[..., None])
        stones = smooth(0.10, 0.27, m) * far
        ground = mix(sand, rock, stones[..., None])
        bushes = smooth(0.42, 0.55, layers(90, 3, 270)) * smooth(-0.2, 0.3, noise(7, 280)) * (1 - stones)
        ground = mix(ground, color(112, 108, 62), 0.7 * bushes[..., None])
        shadow = mix(color(128, 106, 122), color(255, 246, 228), smooth(0.05, 0.85, light)[..., None])
        return ground * shadow * 1.06

    draw('desert', height, paint, (-0.70, 0.55, -0.42), color(222, 200, 180), 24000.0)


def water(shallow, deep, sky, shore):
    """Reflects more of the sky when it is far away; shore: 1 = shallow"""
    waves = noise(24, 300, stretch=9.0) + 0.6 * noise(60, 301, stretch=9.0)
    sheen = np.clip(0.25 + 0.55 * smooth(400, 3500, R) + 0.16 * waves, 0, 1)[..., None]
    return mix(mix(deep, shallow, shore[..., None]), sky, sheen)


def lake():
    """Meadows, a lake, and low hills with villages behind it"""
    coast = 620 * (1 + 0.16 * noise(5, 310) + 0.05 * noise(17, 311))
    other = 3000 * (1 + 0.10 * noise(4, 312) + 0.03 * noise(19, 313))
    near, land = 1 - smooth(-6, 6, R - coast), smooth(-20, 60, R - other)
    ridge = 0.62 + 0.42 * noise(3, 314) + 0.16 * noise(9, 315) + 0.05 * layers(30, 3, 316)
    height = 0.6 * near + land * (2 + R * 0.0235 * smooth(3000, 8200, R) * np.clip(ridge, 0.15, None))
    trees, fields = layers(150, 3, 320), layers(26, 3, 330)
    houses = (noise(210, 340, stretch=1.0) > 0.52) & (noise(12, 341) > 0.12) & (R < 5200) & (land > 0.9)

    def paint(h, up, light):
        meadow = mix(color(88, 122, 50), color(124, 146, 70), smooth(-0.6, 0.6, layers(10, 5, 350))[..., None])
        meadow = mix(meadow, color(176, 164, 92), (0.8 * smooth(0.30, 0.42, fields))[..., None])  # corn
        forest = mix(color(30, 52, 32), color(64, 92, 46), smooth(-0.7, 0.7, trees)[..., None])
        ground = mix(meadow, forest, smooth(-0.12, 0.06, layers(14, 5, 360) + 0.35 * land - 0.18)[..., None])
        ground = np.where(houses[..., None], mix(color(226, 218, 204), color(176, 92, 66), (noise(300, 370) > 0)[..., None]), ground)
        shadow = mix(color(112, 128, 160), color(255, 248, 232), smooth(0.05, 0.85, light)[..., None])
        shore = 1 - smooth(0, 160, np.minimum(R - coast, other - R))
        lakeColor = water(color(92, 134, 128), color(52, 96, 122), color(150, 180, 208), 0.7 * shore)
        return mix(lakeColor, ground * shadow * 1.05, np.clip(near + land, 0, 1)[..., None])

    draw('balaton', height, paint, (-0.60, 0.60, -0.45), color(168, 192, 220), 15000.0)


def bay():
    """A beach, shallow water, and green mountains"""
    coast = 640 * (1 + 0.20 * noise(3, 410) + 0.05 * noise(11, 411))
    other = 2700 * (1 + 0.22 * noise(3, 412) + 0.05 * noise(15, 413))
    near, land = 1 - smooth(-14, 10, R - coast), smooth(-10, 90, R - other)
    peaks = layers(3, 7, 420, ridges=True, gain=0.46)
    height = near * (0.5 + 0.8 * noise(9, 421)) + \
        land * (3 + R * 0.0265 * smooth(2600, 6200, R) * np.clip(peaks - 0.18, 0.02, None))
    leaves, rocks = layers(150, 4, 430), layers(40, 4, 440)

    def paint(h, up, light):
        sand = mix(color(220, 202, 164), color(240, 226, 194), smooth(-0.6, 0.6, layers(12, 5, 450))[..., None])
        sand = mix(sand, color(170, 150, 116), (0.7 * smooth(-70, -5, R - coast))[..., None])  # wet
        forest = mix(color(22, 58, 28), color(78, 122, 50), smooth(-0.8, 0.8, leaves)[..., None])
        rock = mix(color(98, 88, 80), color(150, 138, 124), smooth(-0.6, 0.6, rocks)[..., None])
        ground = mix(forest, rock, (1 - smooth(0.46, 0.66, up + 0.18 * rocks))[..., None])
        beach = (1 - smooth(20, 110, R - other - 40 * noise(30, 460)))[..., None]
        ground = mix(ground, color(228, 212, 176), beach)
        shadow = mix(color(98, 120, 150), color(255, 248, 230), smooth(0.05, 0.85, light)[..., None])
        shore = 1 - smooth(0, 700, np.minimum(R - coast, 1.5 * (other - R)))
        sea = water(color(104, 206, 196), color(24, 108, 142), color(140, 186, 214), shore)
        foam = smooth(0.35, 0.75, noise(40, 470, stretch=4.0)) * (1 - smooth(0, 45, R - coast))
        sea = mix(sea, color(244, 248, 248), foam[..., None])
        ground = np.where((near > 0.5)[..., None], sand, ground)
        return mix(sea, ground * shadow * 1.05, np.clip(near + land, 0, 1)[..., None])

    draw('tropical', height, paint, (-0.55, 0.62, -0.45), color(170, 200, 224), 17000.0)


def city():
    """Rows of houses, and office towers in groups. Drawn from far to near."""
    rng = np.random.default_rng(512)
    haze = np.array([168, 182, 204])
    picture = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    pen = ImageDraw.Draw(picture)

    def row(height, r):
        return H / 2 - (height - EYES) / r / TOP * H / 2

    def foggy(c, r, light=1.0):
        f = 1 - np.exp(-r / 5200.0)
        return tuple(int(v) for v in np.clip(np.array(c) * light * (1 - f) + haze * f, 0, 255)) + (255,)

    # Streets, squares and parks between the houses
    for y in range(H // 2 + 1, H):
        r = min(EYES / (TOP * (y + 0.5 - H / 2) / (H / 2)), FAR)
        pen.line([(0, y), (W, y)], fill=foggy((96, 100, 98), r))

    def building(center, r, width, height, style):
        size = W / ANGLE / r  # pixels of a meter
        for shift in (-W, 0, W):
            left, right = center + shift - width * size / 2, center + shift + width * size / 2
            if right < 0 or left > W: continue
            top, bottom = row(height, r), row(0, r)
            corner = left + style['corner'] * (right - left)
            for a, b, light in ((left, corner, 1.05), (corner, right, 0.70)):
                pen.rectangle([a, top, b, bottom], fill=foggy(style['wall'], r, light))
                floors, columns = int(height / style['floor']), int((b - a) / size / style['column'])
                stepY, stepX = (bottom - top) / max(floors, 1), (b - a) / max(columns, 1)
                if stepY < 1.5 or columns < 1: continue
                glass = foggy(style['glass'], r, light)
                for k in range(floors):
                    y = top + (k + 0.28) * stepY
                    if y > H: break
                    if style['bands']:
                        pen.rectangle([a + 0.3 * stepX, y, b - 0.3 * stepX, y + 0.5 * stepY], fill=glass)
                        continue
                    if stepX < 1.6: continue
                    for n in range(columns):
                        x = a + (n + 0.25) * stepX
                        pen.rectangle([x, y, x + 0.45 * stepX, y + 0.5 * stepY], fill=glass)
            if height < EYES + 6:  # the roof: flat from above, or a gable
                back = row(height, r + style['depth'])
                if style['gable']:
                    peak = row(height + 4.5, r + 4)
                    pen.polygon([(left, top), (corner, peak), (right, top)], fill=foggy(style['roof'], r, 0.95))
                    pen.polygon([(corner, peak), (right, top), (corner, top)], fill=foggy(style['roof'], r, 0.68))
                elif back < top:
                    pen.polygon([(left, top), (left + 0.12 * (right - left), back), (right - 0.05 * (right - left), back), (right, top)], fill=foggy(style['roof'], r))
            elif style['mast']:
                x = 0.5 * (left + right)
                pen.rectangle([x - 0.35 * size - 0.5, row(height * 1.18, r), x + 0.35 * size + 0.5, top], fill=foggy((120, 124, 130), r))

    walls = [(172, 146, 116), (150, 96, 74), (196, 186, 168), (128, 118, 110), (206, 200, 190), (164, 128, 98), (140, 82, 66)]
    towers = [(96, 124, 138), (72, 98, 112), (150, 156, 160), (110, 132, 128), (58, 78, 96), (178, 172, 160)]
    roofs = [(104, 108, 112), (126, 78, 62), (88, 92, 98), (132, 126, 118), (112, 70, 58)]
    centers = [0.16, 0.47, 0.80]  # of the groups of towers
    distance = 7000.0
    while distance > 420:
        density = W / ANGLE / distance
        x = rng.uniform(0, 30)
        while x < W:
            width = rng.uniform(14, 38)
            middle = min(abs((x / W - c + 0.5) % 1 - 0.5) for c in centers)
            tall = distance > 1500 and rng.random() < 0.55 * np.exp(-(middle / 0.055)**2)
            height = rng.uniform(60, 135) * min(distance / 3000, 1.15) if tall else rng.uniform(9, 26)
            if distance < 1100: height = min(height, rng.uniform(8, 16))
            pick = lambda options: options[rng.integers(len(options))]
            style = {'wall': pick(towers if tall else walls), 'roof': pick(roofs), 'corner': rng.uniform(0.3, 0.75),
                     'glass': (150, 178, 196) if tall and rng.random() < 0.5 else (52, 60, 70), 'floor': 3.4, 'column': rng.uniform(2.6, 4.2),
                     'bands': tall and rng.random() < 0.6, 'depth': rng.uniform(12, 30), 'gable': not tall and height < 15 and rng.random() < 0.5,
                     'mast': tall and rng.random() < 0.3}
            if rng.random() < (0.10 if distance > 900 else 0.2):  # a tree or two instead of a house
                for k in range(rng.integers(2, 5)):
                    size, cx = rng.uniform(3.5, 6), x + rng.uniform(0.2, 0.8) * width * density
                    middleY = row(rng.uniform(4.5, 7), distance)
                    for part in range(14):  # leaves in balls, the upper ones brighter
                        px, py, r = cx + rng.normal(0, 0.45) * size * density, middleY + rng.normal(0, 0.40) * size * density, rng.uniform(0.3, 0.55) * size * density
                        shade = 1.0 - 0.35 * (py - middleY) / (size * density)
                        for shift in (-W, 0, W):
                            pen.ellipse([px + shift - r, py - r, px + shift + r, py + r], fill=foggy((62, 88, 46), distance, shade))
            else:
                building(x + 0.5 * width * density, distance, width, height, style)
            x += (width + rng.uniform(-2, 7)) * density
        distance *= 0.955 if distance > 1500 else 0.93

    # The sky has the color of what is below it, or else the edge would be bright or dark
    pixels = np.asarray(picture).astype(float)
    color4, alpha = pixels[..., :3], pixels[..., 3] / 255
    first = np.argmax(alpha > 0.5, axis=0)
    for x in range(W): color4[:first[x], x] = color4[first[x], x]
    out = np.dstack([color4, alpha * 255]).reshape(HEIGHT, SMOOTH, WIDTH, SMOOTH, 4).mean(axis=(1, 3))
    grain = rng.normal(0, 3.0, out.shape[:2])[..., None]
    out[..., :3] += grain
    save('london', np.clip(out + 0.5, 0, 255).astype(np.uint8))


BACKGROUNDS = {'alpine': alps, 'winter': lambda: alps(winter=True), 'desert': desert, 'balaton': lake, 'tropical': bay, 'london': city}

if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    for background in sys.argv[1:] or BACKGROUNDS: BACKGROUNDS[background]()
