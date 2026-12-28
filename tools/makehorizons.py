#!/usr/bin/env python3
"""Makes the backgrounds of a desert, and of the Alps in summer and in winter: data/environment/{desert,alpine,winter}-horizon.png.

The game shows a picture eight times around the track, so its left and right sides fit together, and
it is 45 degrees wide. The middle is at the height of the eyes. Both are landscapes of random
numbers, seen from the track. Needs numpy and Pillow.
"""
import os

import numpy as np
from PIL import Image

WIDTH, HEIGHT = 2048, 512
SMOOTH = 2  # so many times larger while drawing
TOP = 0.05  # height / distance at the upper side of the picture
EYES = 18.0  # m above the ground
NEAR, FAR = 340.0, 14000.0  # m
STEPS = 4500

W, H = WIDTH * SMOOTH, HEIGHT * SMOOTH
ANGLE = np.pi / 4
U = np.linspace(0, np.log(FAR / NEAR), STEPS)[:, None]  # logarithm of the distance: far things are drawn smaller
X = (np.arange(W) + 0.5)[None, :] / W
R = NEAR * np.exp(U)


def mix(a, b, t):
    return a + (b - a) * t


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def noise(cells, seed, x=X, stretch=1.0):
    """Between about -1 and 1, with so many waves in the picture; the sides fit together"""
    v = U / ANGLE * cells * stretch
    rows = int(v.max()) + 2
    angles = np.random.default_rng(seed).uniform(0, 2 * np.pi, (rows, cells))
    gx, gy = np.cos(angles), np.sin(angles)
    h = x * cells
    i, j = np.floor(h).astype(int), np.floor(v).astype(int)
    fx, fy = h - i, v - j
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
    return np.array([r, g, b], dtype=float)[None, None, :] / 255


def draw(name, height, paint, sun, haze, hazeDistance):
    # The slopes, and how much light they get
    step = U[1, 0] - U[0, 0]
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) / (2 * ANGLE / W * R)
    dz = np.gradient(height, step, axis=0) / R
    length = np.sqrt(dx**2 + dz**2 + 1)
    sun = np.array(sun) / np.linalg.norm(sun)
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
    filename = f'data/environment/{name}-horizon.png'
    Image.fromarray((np.clip(out, 0, 1) * 255 + 0.5).astype(np.uint8), 'RGBA').save(filename)
    print(filename, os.path.getsize(filename) // 1024, 'kB, highest point', round(float(seen.max() / TOP), 2))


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


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    alps()
    alps(winter=True)
    desert()
