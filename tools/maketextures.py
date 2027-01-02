#!/usr/bin/env python3
"""Makes some pictures with many small parts, which have no other source than this script:

  grass   data/textures/grass2.jpg            the ground of most tiles
  pine    data/textures/pine.png              branches of pine trees, with holes
  grid    data/textures/roadgrid.png          a road made of steel, with holes
  steel   data/textures/steelgrid.png         the same grid without lines, for pipes and corkscrews
  mesh    data/misc/mesh.png                  the fence around the track
  clouds  data/environment/clouds.rgba        clouds, for the simple sky
  veil    data/environment/veil-clouds.png    thin high clouds, stretched by the wind
  heaps   data/environment/heaped-clouds.png  single white clouds of a summer day
  sphere  data/environment/spheremap.rgb      what cars reflect, when nothing better is available
  lamp_on, lamp_off  data/textures/lamp_*.png  the red warning light of the dividers

Use: tools/maketextures.py [NAME...]. The sides fit together, except for the last one. Needs numpy and Pillow.
"""
import os
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw


def noise(rng, size, smallest, largest, power=1.0):
    """Random waves with lengths between these, in pixels; the standard deviation is 1"""
    f = np.fft.fftfreq(size)
    r = np.hypot(*np.meshgrid(f, f))
    with np.errstate(divide='ignore'):
        waves = np.where((r > 1 / largest) & (r < 1 / smallest), 1 / r ** power, 0)
    n = np.real(np.fft.ifft2(np.fft.fft2(rng.normal(size=(size, size))) * waves))
    return n / n.std()


def smoothstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    return np.asarray(a, float) * (1 - t[..., None]) + np.asarray(b, float) * t[..., None]


def pixels(picture):
    return np.clip(picture + 0.5, 0, 255).astype(np.uint8)


def write_sgi(filename, picture):
    """Writes a compressed SGI file. Its rows go from the bottom to the top, one color after the other."""
    height, width, colors = picture.shape
    header = struct.pack('>HBBHHHHii', 474, 1, 1, 3, width, height, colors, 0, 255).ljust(512, b'\0')
    rows = []
    for c in range(colors):
        for y in range(height - 1, -1, -1):
            data, x, out = picture[y, :, c].tobytes(), 0, bytearray()
            while x < width:
                same = 1
                while x + same < width and same < 127 and data[x + same] == data[x]:
                    same += 1
                if same > 2:
                    out += bytes((same, data[x]))
                    x += same
                    continue
                end = x + 1
                while end < width and end - x < 127 and data[end:end + 3] != data[end:end + 1] * 3:
                    end += 1
                out += bytes((0x80 | (end - x),)) + data[x:end]
                x = end
            rows.append(bytes(out) + b'\0')
    starts, position = [], 512 + 8 * len(rows)
    for row in rows:
        starts.append(position)
        position += len(row)
    with open(filename, 'wb') as f:
        f.write(header + struct.pack('>%di' % len(rows), *starts))
        f.write(struct.pack('>%di' % len(rows), *map(len, rows)) + b''.join(rows))


def grass(filename):
    size, scale = 512, 2
    rng = np.random.default_rng(3)
    # Large areas are a little dry or dark. Not too much: one sees the same picture on every tile.
    dry = smoothstep(0.3, 2.6, noise(rng, size, 60, 260) + 0.4 * noise(rng, size, 8, 60))
    dark = smoothstep(0.0, 2.6, noise(rng, size, 60, 260))
    ground = mix(mix((74, 104, 50), (112, 112, 68), dry), (52, 84, 42), 0.6 * dark)
    big = size * scale
    image = Image.fromarray(pixels(ground)).resize((big, big), Image.BICUBIC)
    pen = ImageDraw.Draw(image)
    count = 120000
    place, angle = rng.random((count, 2)) * big, rng.normal(-np.pi / 2, 0.9, count)
    length, light = rng.uniform(5, 15, count), rng.normal(1.0, 0.17, count)
    for i in range(count):
        x, y = place[i]
        a, b = int(y / scale) % size, int(x / scale) % size
        color = np.array((97, 141, 66)) * (1 - 0.2 * dark[a, b])
        if rng.random() < 0.10 + 0.55 * dry[a, b]:
            color = np.array((143, 143, 88))
        # Lower leaves are drawn first, and get less light
        color = tuple(int(c) for c in np.clip(color * light[i] * (0.62 + 0.45 * i / count), 0, 255))
        dx, dy = np.cos(angle[i]) * length[i], np.sin(angle[i]) * length[i]
        for sx in (-big, 0, big):
            for sy in (-big, 0, big):
                if -20 < x + sx < big + 20 and -20 < y + sy < big + 20:
                    pen.line((x + sx, y + sy, x + sx + dx, y + sy + dy), fill=color, width=2)
    image.resize((size, size), Image.BOX).save(filename, quality=88)


def pine(filename):
    size, scale = 512, 2
    big = size * scale
    rng = np.random.default_rng(8)
    image = Image.new('RGBA', (big, big), (38, 52, 26, 0))
    pen = ImageDraw.Draw(image)

    def line(x, y, u, v, color, width):
        for sx in (-big, 0, big):
            for sy in (-big, 0, big):
                if max(x, u) + sx > -9 and min(x, u) + sx < big + 9 and max(y, v) + sy > -9 and min(y, v) + sy < big + 9:
                    pen.line((x + sx, y + sy, u + sx, v + sy), fill=color + (255,), width=width)

    twigs = 800
    for i in range(twigs):
        front = i / twigs
        x, y, angle = rng.random() * big, rng.random() * big, np.pi / 2 + rng.normal(0, 0.75)
        length, bend = rng.uniform(70, 120), rng.normal(0, 0.5)
        needles = 54
        for k in range(needles):
            t = k / needles
            a = angle + bend * t
            u, v = x + np.cos(a) * length / needles, y + np.sin(a) * length / needles
            line(x, y, u, v, tuple(int(c * (0.4 + 0.6 * front)) for c in (112, 84, 48)), 4)
            for side in (-1, 1):
                b = a + side * rng.uniform(0.45, 1.05) * (1 - 0.5 * t)
                n = rng.uniform(26, 38) * (1 - 0.35 * t)
                shade = (0.36 + 0.64 * front) * rng.uniform(0.75, 1.2)
                color = np.array((112, 142, 74)) if rng.random() < 0.72 else np.array((172, 190, 138))
                line(u, v, u + np.cos(b) * n, v + np.sin(b) * n, tuple(int(c) for c in np.clip(color * shade, 0, 255)), 3)
            x, y = u, v
    # Small pictures of it have no dark borders when the color goes on in the holes
    small = np.asarray(image, float).reshape(size, scale, size, scale, 4)
    alpha = small[..., 3:]
    cover = alpha.sum(axis=(1, 3))
    color = (small[..., :3] * alpha).sum(axis=(1, 3)) / np.maximum(cover, 1)
    solid = cover[..., 0] >= 255 * scale * scale / 2
    color[~solid] = color[solid].mean(axis=0)
    Image.fromarray(np.dstack([pixels(color), np.where(solid, 255, 0).astype(np.uint8)])).save(filename, optimize=True)
    print('holes: %.0f %%' % (100 * (1 - solid.mean())))


def grid(filename, lines=True):
    """The lines are at the same places as in road1.jpg, but this picture is as high as wide"""
    size, mesh, bar = 512, 32, 11
    y, x = np.mgrid[0:size, 0:size]

    def distance(k):  # to the middle of a bar
        return np.abs((k + mesh / 2) % mesh - mesh / 2)

    across, along = distance(x + 0.5), distance(y + 0.5)
    near = np.minimum(across, along)
    solid = near < bar / 2
    # Round bars: lighter in the middle
    color = mix((38, 39, 42), (96, 98, 104), np.clip(1 - near / (bar / 2), 0, 1))
    if lines:  # they are plates without holes
        line = (np.abs(x - 56) < 6) | (np.abs(x - 451) < 6) | ((np.abs(x - 253) < 6) & (np.abs(y - 256) < 176))
        color[line] = (225, 225, 225)
        solid |= line
    # Small pictures of it have no dark borders when the color goes on in the holes
    small = np.asarray(image, float).reshape(size, scale, size, scale, 4)
    alpha = small[..., 3:]
    cover = alpha.sum(axis=(1, 3))
    color = (small[..., :3] * alpha).sum(axis=(1, 3)) / np.maximum(cover, 1)
    solid = cover[..., 0] >= 255 * scale * scale / 2
    color[~solid] = color[solid].mean(axis=0)
    Image.fromarray(np.dstack([pixels(color), np.where(solid, 255, 0).astype(np.uint8)])).save(filename, optimize=True)
    print('holes: %.0f %%' % (100 * (1 - solid.mean())))


def grid(filename, lines=True):
    """The lines are at the same places as in road1.jpg, but this picture is as high as wide"""
    size, mesh, bar = 512, 32, 11
    y, x = np.mgrid[0:size, 0:size]

    def distance(k):  # to the middle of a bar
        return np.abs((k + mesh / 2) % mesh - mesh / 2)

    across, along = distance(x + 0.5), distance(y + 0.5)
    near = np.minimum(across, along)
    solid = near < bar / 2
    # Round bars: lighter in the middle
    color = mix((38, 39, 42), (96, 98, 104), np.clip(1 - near / (bar / 2), 0, 1))
    color[(np.abs(x - 56) < 6) | (np.abs(x - 451) < 6)] = (225, 225, 225)
    color[(np.abs(x - 253) < 6) & (np.abs(y - 256) < 176)] = (225, 225, 225)
    # The lines are plates without holes
    solid |= (np.abs(x - 56) < 6) | (np.abs(x - 451) < 6) | ((np.abs(x - 253) < 6) & (np.abs(y - 256) < 176))
    # Small pictures of it have no other color at the holes
    color[~solid] = (62, 63, 67)
    Image.fromarray(np.dstack([pixels(color), np.where(solid, 255, 0).astype(np.uint8)])).save(filename, optimize=True)
    print('holes: %.0f %%' % (100 * (1 - solid.mean())))


def mesh(filename):
    """A wire mesh fence, seen from the front: two kinds of wires that cross each other"""
    size, scale, number = 256, 4, 8
    y, x = (np.mgrid[0:size * scale, 0:size * scale] + 0.5) / (size * scale) * number
    wires = []
    for k in (x + y, x - y):
        distance = np.abs((k + 0.5) % 1.0 - 0.5)
        wires.append(np.clip((0.085 - distance) / 0.02, 0, 1))
    alpha = np.maximum(*wires).reshape(size, scale, size, scale).mean(axis=(1, 3))
    shade = np.where(wires[0] > wires[1], 74.0, 58.0).reshape(size, scale, size, scale).mean(axis=(1, 3))
    color = np.dstack([shade, shade, shade + 3])
    Image.fromarray(np.dstack([pixels(color), pixels(255 * alpha)])).save(filename, optimize=True)


def cloud_height(rng, size):
    return 0.85 * noise(rng, size, 60, 260, 1.4) + 0.36 * noise(rng, size, 4, 60, 1.5)


def clouds(filename):
    size = 256
    height = cloud_height(np.random.default_rng(21), size)
    thick = smoothstep(0.25, 1.5, height)
    light = height - np.roll(height, (5, 4), (0, 1))
    light = np.clip(0.80 + 0.22 * light - 0.22 * smoothstep(0.9, 2.4, height), 0, 1)
    color = mix((150, 162, 184), (255, 253, 247), light)
    write_sgi(filename, np.dstack([pixels(color), pixels(250 * thick)]))


def veil(filename):
    size = 1024
    rng = np.random.default_rng(8)

    def streaks(length, width, power):  # waves that are long in one direction
        f = np.fft.fftfreq(size) * size
        fx, fy = np.meshgrid(f, f)
        r = np.hypot((fx + fy) * length, (fx - fy) * width)
        waves = np.where(r > 0, 1 / np.maximum(r, 1) ** power, 0) * (np.hypot(fx, fy) < size / 5)
        n = np.real(np.fft.ifft2(np.fft.fft2(rng.normal(size=(size, size))) * waves))
        return n / n.std()

    y, x = np.mgrid[0:size, 0:size]
    # The wind bends the streaks
    dx, dy = (np.rint(22 * noise(rng, size, 150, 700, 2.0)).astype(int) for _ in range(2))
    fibers = streaks(6.0, 0.7, 1.5)[(y + dy) % size, (x + dx) % size]
    areas = noise(rng, size, 180, 800, 1.6)
    thick = smoothstep(-1.1, 2.4, 1.15 * fibers + 0.45 * areas) * smoothstep(-1.7, 0.9, areas)
    color = mix((226, 233, 244), (255, 255, 253), smoothstep(0.1, 0.8, thick))
    Image.fromarray(np.dstack([pixels(color), pixels(215 * thick)])).save(filename, optimize=True)


def heaps(filename):
    size = 1024
    rng = np.random.default_rng(12)
    height = np.zeros((size, size))
    clouds = []
    for _ in range(4000):
        m, big = rng.uniform(0, size, 2), rng.choice((24, 34, 50, 78, 110), p=(0.1, 0.1, 0.2, 0.3, 0.3))
        near = [np.hypot(*((m - o[0] + size / 2) % size - size / 2)) for o in clouds]
        if all(d > 0.80 * (big + o[1]) + 8 for d, o in zip(near, clouds)):
            clouds.append((m, big))
    for m, big in clouds:
        # Some heaps side by side, and every heap consists of many balls: large ones in the middle, small ones at the edge
        turn = rng.uniform(0, np.pi)
        for _ in range(rng.integers(3, 6) if big < 60 else rng.integers(6, 10)):
            along, across = rng.uniform(-0.75, 0.75) * big, rng.normal(0, 0.24) * big
            heap = big * rng.uniform(0.22, 0.48)
            hy, hx = m + along * np.array((np.sin(turn), np.cos(turn))) + across * np.array((np.cos(turn), -np.sin(turn)))
            for _ in range(35):
                a, far = rng.uniform(0, 2 * np.pi), rng.uniform(0, 1) ** 0.6
                cy, cx = hy + np.sin(a) * far * heap, hx + np.cos(a) * far * heap
                r = heap * (0.55 - 0.32 * far) * rng.uniform(0.6, 1.2)
                k = int(r) + 1
                oy, ox = np.mgrid[-k:k + 1, -k:k + 1]
                inside = r * r - oy * oy - ox * ox
                ball = np.sqrt(np.clip(inside, 0, None)) + 0.7 * heap * (1 - far) * (inside > 0)
                place = np.ix_((oy[:, 0] + int(cy)) % size, (ox[0] + int(cx)) % size)
                height[place] = np.maximum(height[place], ball)
    f = np.fft.fftfreq(size)
    blur = [np.exp(-2 * (np.pi * s) ** 2 * (f[:, None] ** 2 + f[None, :] ** 2)) for s in (2.5, 9)]
    fine = noise(rng, size, 3, 70, 1.5)
    soft, wide = (np.real(np.fft.ifft2(np.fft.fft2(height) * b)) for b in blur)
    # Torn edges
    thick = smoothstep(3, 17, soft + 4.5 * fine * smoothstep(0, 6, wide))
    slope = sum(np.roll(h, (-3, -3), (0, 1)) - np.roll(h, (3, 3), (0, 1)) for h in (soft + 1.2 * fine, wide))
    light = np.clip(0.86 + 0.020 * slope - 0.42 * smoothstep(12, 60, wide), 0, 1)
    color = mix((140, 152, 176), (255, 254, 250), light)
    Image.fromarray(np.dstack([pixels(color), pixels(252 * thick)])).save(filename, optimize=True)


def sphere(filename):
    size, scale = 256, 2
    big = size * scale
    x, y = np.meshgrid((np.arange(big) + 0.5) / big * 2 - 1, 1 - (np.arange(big) + 0.5) / big * 2)
    rr = x * x + y * y
    z = np.sqrt(np.clip(1 - rr, 0, 1))
    # The direction in which the eye sees something in the mirror: right, up, and back to the eye
    right, up, back = 2 * z * x, 2 * z * y, 2 * z * z - 1
    around = np.arctan2(right, back)
    rng = np.random.default_rng(5)
    height = cloud_height(rng, 512)
    # The clouds are in a flat layer
    far = np.maximum(up, 0.04)
    u, v = (right / far * 70).astype(int) % 512, (back / far * 70).astype(int) % 512
    cover = smoothstep(0.1, 1.5, height[v, u]) * smoothstep(0.05, 0.3, up)
    sky = mix((176, 200, 226), (54, 98, 176), np.clip(up, 0, 1) ** 0.6)
    sky = mix(sky, (244, 244, 244), 0.85 * cover)
    hills = 0.07 + sum(h * np.sin(n * around + p) for n, h, p in ((3, 0.022, 1), (7, 0.013, 2), (16, 0.006, 4), (31, 0.004, 0)))
    land = mix((66, 92, 52), (36, 38, 36), smoothstep(0.0, 0.35, -up))
    picture = np.where((up < hills)[..., None], land, sky)
    sun = np.exp(-((right - 0.45) ** 2 + (up - 0.80) ** 2 + (back - 0.40) ** 2) / 0.012)
    picture = mix(picture, (255, 252, 236), sun)
    picture[rr > 1] = (176, 200, 226)  # not a dark border, which would be seen at the sides of cars
    picture = picture.reshape(size, scale, size, scale, 3).mean(axis=(1, 3))
    write_sgi(filename, pixels(picture))


PICTURES = {
    'grass': (grass, 'data/textures/grass2.jpg'),
    'pine': (pine, 'data/textures/pine.png'),
    'grid': (grid, 'data/textures/roadgrid.png'),
    'steel': (lambda filename: grid(filename, lines=False), 'data/textures/steelgrid.png'),
    'mesh': (mesh, 'data/misc/mesh.png'),
    'clouds': (clouds, 'data/environment/clouds.rgba'),
    'veil': (veil, 'data/environment/veil-clouds.png'),
    'heaps': (heaps, 'data/environment/heaped-clouds.png'),
    'sphere': (sphere, 'data/environment/spheremap.rgb'),
    'lamp_on': (lambda f: lamp(f, True), 'data/textures/lamp_on.png'),
    'lamp_off': (lambda f: lamp(f, False), 'data/textures/lamp_off.png'),
}


def lamp(filename, on):
    """The glass of a red warning light: rings like in a real one, and a bright middle when it is on"""
    size = 64
    y, x = (np.mgrid[0:size, 0:size] + 0.5) / size - 0.5
    r = 2 * np.hypot(x, y)
    ring = 0.5 + 0.5 * np.cos(2 * np.pi * 5 * r)
    if on:
        color = mix((255, 52, 44), (255, 196, 170), np.clip(1 - r / 0.55, 0, 1) ** 1.5) * (0.92 + 0.08 * ring)[..., None]
    else:
        color = mix((84, 16, 16), (122, 30, 28), np.clip(1 - r, 0, 1)) * (0.82 + 0.18 * ring)[..., None]
    color[r > 0.94] = (46, 46, 48)
    Image.fromarray(pixels(color)).save(filename, optimize=True)


def main():
    names = sys.argv[1:] or list(PICTURES)
    if any(name not in PICTURES for name in names):
        sys.exit(__doc__)
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    for name in names:
        make, filename = PICTURES[name]
        make(filename)
        color = np.asarray(Image.open(filename).convert('RGB'), float).mean(axis=(0, 1)).round()
        print(filename, os.path.getsize(filename) // 1024, 'kB, average', color)


if __name__ == '__main__':
    main()
