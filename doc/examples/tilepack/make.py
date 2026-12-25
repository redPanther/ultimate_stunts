#!/usr/bin/env python3
"""Makes the model and the picture of the example tile: a road over a hump of 2.5 m.

It shows how a model can be written without the 3D editor. See doc/packages.md."""
import math
import os
import struct
import zlib

os.chdir(os.path.dirname(os.path.abspath(__file__)))
HALF, ROAD, HEIGHT, PARTS = 30.0, 7.5, 2.5, 24


def number(value, unit):
    return struct.pack('>I', int(value / unit + 0x7FFFFFFF))


def primitive(name, texture, quads):
    """quads: lists of 4 corners (x, y, z, u, v), counterclockwise when seen from outside"""
    vertices, indices = b'', b''
    count = 0
    for quad in quads:
        def normal(a, b, c):
            p, q = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
            return [p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0]]
        # A triangle without an area (at the ends of the hump) is left out
        triangles = [t for t in ((0, 1, 2), (0, 2, 3)) if any(normal(*[quad[i] for i in t]))]
        n = normal(*[quad[i] for i in triangles[0]])
        length = math.sqrt(sum(x * x for x in n))
        for corner in quad:
            for x in corner[:3]: vertices += number(x, 0.001)
            for x in n: vertices += number(x / length, 1 / 128 / 65536)
            for x in corner[3:]: vertices += number(x, 1 / 65536)
        for t in triangles: indices += struct.pack('>3I', *[count + i for i in t])
        count += 4
    # white, no replacement color, all levels of detail and for collisions, not shiny
    material = bytes([255, 255, 255, 255, 128, 128, 128, 255, 47, 0, 0, 0, 0, 0, 0, 0]) + str(texture).encode().ljust(4, b'\0')
    data = struct.pack('>3I', len(material), count, len(indices) // 4) + material + vertices + indices
    padded = name.encode() + b'\0' * (4 - len(name) % 4)
    return struct.pack('>2I', 0, len(padded)) + padded + struct.pack('>I', len(data)) + data


def height(z):
    return 0.5 * HEIGHT * (1 + math.cos(math.pi * z / HALF))


def picture(name, size=64):
    rows = b''
    for y in range(size):
        rows += b'\0' + b''.join(b'\xe8\xc0\x20' if (x + y) % size < size // 2 else b'\x20\x20\x24' for x in range(size))

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    with open(name, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>2I5B', size, size, 8, 2, 0, 0, 0)) +
                chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))


steps = [-HALF + 2 * HALF * i / PARTS for i in range(PARTS + 1)]
road, sides, grass = [], [], []
for z0, z1 in zip(steps, steps[1:]):
    y0, y1, v0, v1 = height(z0), height(z1), z0 / 15, z1 / 15
    road.append([(ROAD, y1, z1, 1, v1), (ROAD, y0, z0, 1, v0), (-ROAD, y0, z0, 0, v0), (-ROAD, y1, z1, 0, v1)])
    if y0 + y1 < 0.01: continue
    sides.append([(ROAD, 0, z1, z1 / 2, 0), (ROAD, 0, z0, z0 / 2, 0), (ROAD, y0, z0, z0 / 2, y0 / 2), (ROAD, y1, z1, z1 / 2, y1 / 2)])
    sides.append([(-ROAD, 0, z0, z0 / 2, 0), (-ROAD, 0, z1, z1 / 2, 0), (-ROAD, y1, z1, z1 / 2, y1 / 2), (-ROAD, y0, z0, z0 / 2, y0 / 2)])
for x0, x1 in ((-HALF, -ROAD), (ROAD, HALF)):
    grass.append([(x, 0, z, x / 15, z / 15) for x, z in ((x1, HALF), (x1, -HALF), (x0, -HALF), (x0, HALF))])

with open('hump.glb', 'wb') as f:
    f.write(b'\0GLB' + primitive('Road', 1, road) + primitive('Sides', 2, sides) + primitive('Grass', 0, grass))
picture('stripes.png')
