#!/usr/bin/env python3
"""Makes some pictures with many small parts, which have no other source than this script:

  grass   data/textures/grass2.jpg            the ground of most tiles
  pine    data/textures/pine.png              branches of pine trees, with holes
  grid    data/textures/roadgrid.png          a road made of steel, with holes
  steel   data/textures/steelgrid.png         the same grid without lines, for pipes and corkscrews
  clouds  data/environment/clouds.rgba        clouds, for the simple sky
  sphere  data/environment/spheremap.rgb      what cars reflect, when nothing better is available

Use: tools/maketextures.py [NAME...]. The sides of the first five fit together. Needs numpy and Pillow.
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
    'clouds': (clouds, 'data/environment/clouds.rgba'),
    'sphere': (sphere, 'data/environment/spheremap.rgb'),
}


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
