#!/usr/bin/env python3
"""Replaces the logos of real brands on the cars by emblems of our own.

usage: tools/makeemblems.py [FONT.ttf]
Draws over the pictures in data/cars and replaces parts of the 3D models. This has been done
already: to do it again, start with the files of the commit before. Needs Pillow and numpy.
"""
import math
import os
import struct
import sys

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

FONT = sys.argv[1] if len(sys.argv) > 1 else '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-BoldOblique.ttf'

# ------------------------------------------------ the emblems: polygons between -1 and 1, y up


def ring(cx, cy, r, width, n=40):
    out = []
    for i in range(n):
        a, b = 2 * math.pi * i / n, 2 * math.pi * (i + 1) / n
        p = lambda t, q: (cx + q * math.cos(t), cy + q * math.sin(t))
        out.append([p(a, r - width / 2), p(a, r + width / 2), p(b, r + width / 2), p(b, r - width / 2)])
    return out


def looping():
    """A road with a looping"""
    return ring(-0.08, 0.16, 0.62, 0.24) + [[(-0.95, -0.62), (0.50, -0.62), (0.50, -0.36), (-0.95, -0.36)],
                                            [(0.45, -0.85), (0.98, -0.49), (0.45, -0.13)]]


def corkscrew():
    """A road that winds up"""
    points = [(0.52 * math.sin(3 * math.pi * t / 30), -0.92 + 1.30 * t / 30) for t in range(31)]
    out = []
    for (x0, y0), (x1, y1) in zip(points, points[1:]):
        dx, dy = x1 - x0, y1 - y0
        k = 0.13 / math.hypot(dx, dy)
        nx, ny, ex, ey = -k * dy, k * dx, 0.25 * k * dx, 0.25 * k * dy
        out.append([(x0 - nx - ex, y0 - ny - ey), (x1 - nx + ex, y1 - ny + ey),
                    (x1 + nx + ex, y1 + ny + ey), (x0 + nx - ex, y0 + ny - ey)])
    return out + [[(-0.42, 0.42), (0.30, 0.30), (0.12, 0.98)]]


def jump():
    """A ramp, and the way of a car above it"""
    out = [[(-0.90, -0.70), (0.05, -0.70), (0.05, 0.02)]]
    points = [(-0.15 + 0.95 * t / 12, 0.30 + 1.5 * (t / 12) * (0.72 - t / 12)) for t in range(13)]
    for (x0, y0), (x1, y1) in zip(points, points[1:]):
        out.append([(x0, y0 - 0.10), (x1, y1 - 0.10), (x1, y1 + 0.10), (x0, y0 + 0.10)])
    return out + [[(0.52, -0.02), (0.98, 0.16), (0.88, -0.45)]]


def star(points=4, inner=0.34):
    p = [(math.sin(math.pi * i / points) * (1 if i % 2 == 0 else inner),
          math.cos(math.pi * i / points) * (1 if i % 2 == 0 else inner)) for i in range(2 * points)]
    return [[(0, 0), p[i], p[(i + 1) % len(p)]] for i in range(len(p))]


def flag():
    """Chequered"""
    k = 0.72 / 2
    return [[(x * k - 0.72, y * k - 0.72), (x * k + k - 0.72, y * k - 0.72), (x * k + k - 0.72, y * k + k - 0.72),
             (x * k - 0.72, y * k + k - 0.72)] for x in range(4) for y in range(4) if (x + y) % 2 == 0]


# ------------------------------------------------ pictures

S = 8


class Picture:
    def __init__(self, name):
        self.file = f'data/cars/{name}.png'
        self.image = Image.open(self.file).convert('RGBA')

    def shape(self, draw, color, soft=0.35):
        """draw gets an ImageDraw with S times as many pixels"""
        w, h = self.image.size
        mask = Image.new('L', (w * S, h * S))
        draw(ImageDraw.Draw(mask))
        mask = mask.resize((w, h), Image.LANCZOS).filter(ImageFilter.GaussianBlur(soft))
        alpha = self.image.getchannel('A')
        self.image.paste(color, mask=ImageChops.multiply(mask, alpha))
        self.image.putalpha(alpha)

    def ellipse(self, x, y, rx, ry, color, soft=0.35):
        self.shape(lambda d: d.ellipse([(x - rx) * S, (y - ry) * S, (x + rx) * S, (y + ry) * S], fill=255), color, soft)

    def box(self, x0, y0, x1, y1, color, soft=0.8):
        self.shape(lambda d: d.rectangle([x0 * S, y0 * S, x1 * S, y1 * S], fill=255), color, soft)

    def clean(self, x0, y0, x1, y1, soft=1.0):
        """Covers something with the color of its surroundings"""
        edge = [self.image.getpixel((x, y))[:3] for x in range(int(x0) - 2, int(x1) + 3) for y in range(int(y0) - 2, int(y1) + 3)
                if not (x0 <= x <= x1 and y0 <= y <= y1)]
        self.box(x0, y0, x1, y1, tuple(sorted(c[i] for c in edge)[len(edge) // 2] for i in range(3)), soft)

    def polygons(self, polygons, color, soft=0.35):
        def draw(d):
            for p in polygons: d.polygon([(x * S, y * S) for x, y in p], fill=255)
        self.shape(draw, color, soft)

    def emblem(self, emblem, x, y, size, color, soft=0.35):
        self.polygons([[(x + size * a, y - size * b) for a, b in p] for p in emblem], color, soft)

    def text(self, x, y, size, text, color):
        font = ImageFont.truetype(FONT, int(size * S))
        self.shape(lambda d: d.text((x * S, y * S), text, font=font, fill=255, anchor='mm'), color, 0.2)

    def save(self): self.image.save(self.file, optimize=True)


def pictures():
    # Ferrari: a looping
    p = Picture('ferrarispider/steer')
    p.ellipse(257.5, 259.5, 28, 29, (143, 135, 84), 1.2)
    p.emblem(looping(), 257.5, 260, 21, (48, 40, 24))
    p.save()
    p = Picture('ferrari512bb/wheel')
    p.ellipse(129, 121.5, 13, 13, (247, 238, 62), 0.7)
    p.emblem(looping(), 129, 121.5, 10, (28, 26, 14))
    p.save()
    for name, x, y in (('rpm', 125.5, 193.5), ('tacho', 127.5, 196.5)):
        p = Picture('ferrari512bb/' + name)
        p.clean(x - 9, y - 11, x + 9, y + 9)
        p.emblem(looping(), x, y, 8, (232, 48, 14))
        p.save()

    # Lamborghini: a jump
    p = Picture('countach/steeringwheel')
    p.ellipse(254, 264, 32, 32, (34, 30, 12), 0.8)
    p.emblem(jump(), 253, 265, 24, (226, 196, 40))
    p.clean(256, 364, 277, 374)
    p.ellipse(254.5, 357.5, 20.5, 18.5, (235, 235, 235))
    p.ellipse(254.5, 357.5, 19, 17, (44, 66, 150))
    p.emblem(looping(), 254.5, 357.5, 12, (240, 240, 240))
    p.save()
    p = Picture('countach/dash')
    p.ellipse(448, 389, 41, 41, (34, 30, 12), 0.8)
    p.emblem(jump(), 447, 390, 30, (226, 196, 40))
    p.ellipse(443, 503, 27, 25, (235, 235, 235))
    p.ellipse(443, 503, 25, 23, (44, 66, 150))
    p.emblem(looping(), 443, 499, 13, (240, 240, 240))
    p.save()
    for name, x, y in (('rpm', 125.5, 209), ('vel', 133.5, 210)):
        p = Picture('diablo/' + name)
        p.clean(x - 12, y - 15, x + 12, y + 14, 1.5)
        p.emblem(jump(), x, y, 11, (190, 194, 190))
        p.save()

    p = Picture('diablo/dashboard')
    p.clean(256, 146, 271, 164)
    p.clean(761, 144, 777, 161)
    p.save()

    # Porsche: a chequered shield
    p = Picture('porsche911/steer')
    outline = [(-1, 0.93), (0, 1.0), (1, 0.93), (0.98, 0.1), (0.80, -0.42), (0.45, -0.80), (0, -1.0),
               (-0.45, -0.80), (-0.80, -0.42), (-0.98, 0.1)]
    shield = lambda k: [[(261.5 + 23 * k * x, 273.5 - 31 * k * y) for x, y in outline]]
    p.polygons(shield(1.0), (52, 46, 44))
    p.polygons(shield(0.93), (214, 190, 130))
    inside = Image.new('L', p.image.size)
    ImageDraw.Draw(inside).polygon(shield(0.84)[0], fill=255)
    checks = Image.new('RGBA', p.image.size)
    d = ImageDraw.Draw(checks)
    for i in range(8):
        for j in range(10):
            d.rectangle([240 + 5 * i, 244 + 6 * j, 244 + 5 * i, 249 + 6 * j], fill=(150, 26, 38) if (i + j) % 2 else (236, 226, 200))
    p.image.paste(checks, mask=inside)
    p.ellipse(261.5, 271, 11.5, 11.5, (214, 190, 130))
    p.emblem(looping(), 261.5, 271, 9, (40, 30, 28))
    p.save()

    # Aston Martin: a chequered flag
    for name, x, y, r in (('steer', 131, 124.5, 10), ('dash', 717, 432, 27)):
        p = Picture('db4gt/' + name)
        p.ellipse(x, y, r, r, (64, 112, 168), 0.6)
        p.emblem(flag(), x, y, 0.78 * r, (238, 232, 240))
        p.save()

    # Maserati: a corkscrew
    for name, x, y, rx, ry, face, color in (
            ('maserati5000gt/wheel', 255.5, 255, 15, 15.5, (186, 202, 214), (176, 52, 58)),
            ('maseratibora/wheel', 131.5, 116.5, 17, 19, (228, 236, 246), (206, 84, 84)),
            ('maserati5000gt/rpm', 120, 193, 11.5, 14.5, (166, 158, 124), (150, 40, 34)),
            ('maserati5000gt/tacho', 131.5, 194, 12, 14.5, (204, 196, 164), (170, 50, 40))):
        p = Picture(name)
        p.ellipse(x, y, rx, ry, face, 0.7)
        p.emblem(corkscrew(), x, y, 0.80 * ry, color)
        p.save()
    p = Picture('maseratibora/rpm')
    p.ellipse(121, 164, 9.5, 12, (24, 40, 40), 1.0)
    p.emblem(corkscrew(), 121, 164, 10, (130, 214, 180))
    p.save()
    p = Picture('maseratibora/tacho')
    p.ellipse(123.5, 189, 7.5, 8.5, (104, 110, 124), 1.0)
    p.emblem(corkscrew(), 123.5, 189, 8, (128, 196, 156))
    p.save()

    p = Picture('maserati5000gt/interior')
    for x, y in ((202.5, 302), (468, 314.5)):
        p.ellipse(x, y, 6, 8, (166, 158, 130), 0.6)
        p.emblem(corkscrew(), x, y, 7, (150, 44, 38))
    p.save()

    # Chrysler: a star
    p = Picture('chrysler_tc_46/tacho')
    p.ellipse(132, 129, 13, 11.5, (40, 34, 36), 0.7)
    p.emblem(star(), 132, 129, 9.5, (196, 60, 56))
    p.save()
    p = Picture('chrysler_tc_46/dash')
    p.ellipse(206, 148, 7, 6, (52, 46, 48), 0.8)
    p.emblem(star(), 206, 148, 5, (190, 70, 64))
    p.save()

    # The team on the steering wheel
    p = Picture('f1/steer')
    p.box(194, 376, 320, 398, (24, 22, 16), 1.5)
    p.emblem(looping(), 201, 387, 8, (222, 222, 222))
    p.text(264, 387, 10.5, 'ULTIMATE STUNTS', (222, 222, 222))
    p.save()


# ------------------------------------------------ 3D models (see shared/glbfile.cpp)

OFFSET = 2 ** 31


def load(filename):
    """A list of [type, name, animation + material, vertices, triangles]"""
    data, pos, ret = open(filename, 'rb').read(), 4, []
    while pos + 8 <= len(data):
        kind, n = struct.unpack_from('>II', data, pos)
        name = data[pos + 8:pos + 8 + n]
        size, = struct.unpack_from('>I', data, pos + 8 + n)
        d = data[pos + 12 + n:pos + 12 + n + size]
        pos += 12 + n + size
        head = struct.unpack_from('>IIII' if kind == 1 else '>III', d)
        first = 4 * len(head)
        rest = sum(head[:-2])
        v = np.frombuffer(d, '>u4', 8 * head[-2], first + rest).reshape(-1, 8).astype('i8') - OFFSET
        t = np.frombuffer(d, '>u4', head[-1], first + rest + 32 * head[-2]).reshape(-1, 3).astype('i8')
        ret.append([kind, name, (head[:-2], d[first:first + rest]), v, t])
    return ret


def save(filename, objects):
    out = b'\0GLB'
    for kind, name, (sizes, rest), v, t in objects:
        d = struct.pack('>%dI' % (len(sizes) + 2), *sizes, len(v), t.size) + rest
        d += (v + OFFSET).astype('>u4').tobytes() + t.astype('>u4').tobytes()
        out += struct.pack('>II', kind, len(name)) + name + struct.pack('>I', len(d)) + d
    open(filename, 'wb').write(out)


def components(v, t):
    """Triangles that are connected by the positions of their corners"""
    ids, parent = {}, []
    index = []
    for p in map(tuple, v[:, :3]):
        if p not in ids:
            ids[p] = len(parent)
            parent.append(ids[p])
        index.append(ids[p])

    def find(a):
        while parent[a] != a: a = parent[a]
        return a
    for a, b, c in t:
        parent[find(index[b])] = find(index[a])
        parent[find(index[c])] = find(index[a])
    ret = {}
    for i, (a, _, _) in enumerate(t): ret.setdefault(find(index[a]), []).append(i)
    return ret.values()


def replace(filename, part, places):
    """places: [middle (m), tolerance, triangles of the logo, emblem, size (m)]"""
    objects = load(filename)
    for o in objects:
        if o[1].split(b'\0')[0].decode() != part: continue
        v, t = o[3], o[4]
        remove, added = [], []
        for middle, triangles, emblem, size in places:
            for comp in components(v, t):
                p = v[np.unique(t[comp])][:, :3] * 0.001
                center = (p.max(0) + p.min(0)) / 2
                if len(comp) != triangles or np.abs(center - middle).max() > 0.01: continue
                remove += comp

                # In the same plane as the logo
                _, _, axes = np.linalg.svd(p - p.mean(0))
                normal = axes[2]
                outwards = np.array([0, 0.3, 1.0 if center[2] > 0 else -1.0])
                if normal @ outwards < 0: normal = -normal
                right = np.cross([0, 1, 0], normal)
                right /= np.linalg.norm(right)
                up = np.cross(normal, right)
                center = center + normal * (((p - center) @ normal).max())
                for polygon in emblem:
                    corners = [center + size * (x * right + y * up) for x, y in polygon]
                    if np.cross(corners[1] - corners[0], corners[2] - corners[0]) @ normal < 0: corners.reverse()
                    base = len(v)
                    row = [np.concatenate([1000 * c, normal * 128 * 65536, [0, 0]]) for c in corners]
                    v = np.concatenate([v, np.round(row).astype('i8')])
                    added += [[base, base + i, base + i + 1] for i in range(1, len(corners) - 1)]
        if remove:
            t = np.concatenate([np.delete(t, remove, 0), np.array(added, 'i8').reshape(-1, 3)])
            used, inverse = np.unique(t, return_inverse=True)
            o[3], o[4] = v[used], inverse.reshape(-1, 3)
            print(filename, part, len(remove), 'triangles replaced by', len(added))
    save(filename, objects)


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    pictures()
    replace('data/cars/ferrarispider/body.glb', 'CHROME', [
        ((-0.006, 0.606, 1.640), 313, looping(), 0.060), ((0.001, 0.154, -2.736), 311, looping(), 0.038),
        ((0.0, 0.334, -2.710), 90, looping(), 0.017)])
    replace('data/cars/ferrarispider/body.glb', 'BLACK', [((-0.001, 0.334, -2.710), 80, [], 0)])
    replace('data/cars/maserati5000gt/body.glb', 'Chrome', [((-0.002, 0.455, -2.137), 102, corkscrew(), 0.062)])
    replace('data/cars/chrysler_tc_46/body.glb', 'Chrome', [((-0.001, 0.735, -2.242), 80, star(), 0.075)])


if __name__ == '__main__':
    main()
