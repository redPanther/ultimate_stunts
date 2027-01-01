#!/usr/bin/env python3
"""Makes the models of the tiles that the original Stunts has, but the old Ultimate Stunts didn't:
ramps of bridges, wide corners with a split, cactuses, the gas station and parked cars. Also completes the old tunnels, and
makes the old spirals, banked corners and loopings smooth, and gives the old pipes and corkscrews the steel grid.
The roads of some old tiles are moved a little, so that they meet at the joints.

usage: python3 tools/maketiles.py
The road of the ramps is exactly the one of jump1, and the corners are made of the pieces of
corner2x2, so everything fits together."""
import math
import os
import struct

TILES = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'tiles')
HALF, ROAD, LEVEL = 30.0, 7.5, 18.0
WALL, WALL_HEIGHT = 8.0, 1.5  # as on the bridges
# Who sees a part, and what it is for the cars
SURFACE, SOLID, VISIBLE, NEAR, DETAIL = 47, 31, 15, 7, 3


def number(value, unit):
    return struct.pack('>I', max(0, min(0xFFFFFFFF, int(value / unit + 0x7FFFFFFF))))


class Part:
    """Polygons with corners (x, y, z, u, v), counterclockwise when seen from outside"""

    def __init__(self, name, texture, lods, color=(255, 255, 255), untextured=(128, 128, 128), alpha=255):
        self.name, self.texture, self.lods, self.color, self.polygons = name, texture, lods, color, []
        self.untextured = untextured  # the color without textures
        self.alpha = alpha

    def add(self, *corners):
        self.polygons.append([tuple(c) + (0.0,) * (5 - len(c)) for c in corners])

    def box(self, x0, x1, y0, y1, z0, z1, scale=4.0, faces='xXyYzZ'):
        s = 1.0 / scale
        if 'X' in faces: self.add(*[(x1, y, z, -z * s, -y * s) for y, z in ((y0, z1), (y0, z0), (y1, z0), (y1, z1))])
        if 'x' in faces: self.add(*[(x0, y, z, z * s, -y * s) for y, z in ((y0, z0), (y0, z1), (y1, z1), (y1, z0))])
        if 'Y' in faces: self.add(*[(x, y1, z, x * s, z * s) for x, z in ((x0, z1), (x1, z1), (x1, z0), (x0, z0))])
        if 'y' in faces: self.add(*[(x, y0, z, x * s, z * s) for x, z in ((x0, z0), (x1, z0), (x1, z1), (x0, z1))])
        if 'Z' in faces: self.add(*[(x, y, z1, x * s, -y * s) for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))])
        if 'z' in faces: self.add(*[(x, y, z0, -x * s, -y * s) for x, y in ((x1, y0), (x0, y0), (x0, y1), (x1, y1))])

    def tube(self, points, radii, sides=8):
        """Around a line of points; the last one gets closed"""
        rings = []
        for i, p in enumerate(points):
            a, b = points[max(i - 1, 0)], points[min(i + 1, len(points) - 1)]
            d = [b[k] - a[k] for k in range(3)]
            length = math.sqrt(sum(x * x for x in d))
            d = [x / length for x in d]
            # Two directions at a right angle to the line; z is never along it
            u = [d[1], -d[0], 0.0]
            length = math.hypot(u[0], u[1])
            u = [x / length for x in u]
            w = [u[1] * d[2] - u[2] * d[1], u[2] * d[0] - u[0] * d[2], u[0] * d[1] - u[1] * d[0]]
            rings.append([[p[k] + radii[i] * (math.cos(t) * u[k] + math.sin(t) * w[k]) for k in range(3)]
                          for t in (2 * math.pi * j / sides for j in range(sides))])
        for r, s in zip(rings, rings[1:]):
            for j in range(sides):
                k = (j + 1) % sides
                self.add(r[k], r[j], s[j], s[k])
        self.add(*reversed(rings[-1]))

    def clip(self, axis, limit, greater):
        """Only what is at one side of a plane"""
        polygons = []
        for p in self.polygons:
            out = []
            for a, b in zip(p, p[1:] + p[:1]):
                da, db = [(c[axis] - limit) * (1 if greater else -1) for c in (a, b)]
                if da >= 0: out.append(a)
                if da * db < 0:
                    t = da / (da - db)
                    out.append(tuple(x + t * (y - x) for x, y in zip(a, b)))
            if len(out) >= 3: polygons.append(out)
        self.polygons = polygons
        return self

    def copy(self, change=None, reverse=False):
        ret = Part(self.name, self.texture, self.lods, self.color, self.untextured, self.alpha)
        for p in self.polygons:
            q = [change(*c) if change else c for c in p]
            ret.polygons.append(q[::-1] if reverse else q)
        return ret

    def data(self):
        vertices, indices, count = b'', b'', 0
        for p in self.polygons:
            def cross(a, b, c):
                r, s = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
                return [r[1] * s[2] - r[2] * s[1], r[2] * s[0] - r[0] * s[2], r[0] * s[1] - r[1] * s[0]]
            triangles = [(0, i, i + 1) for i in range(1, len(p) - 1)]
            triangles = [t for t in triangles if math.sqrt(sum(x * x for x in cross(*[p[i] for i in t]))) > 1e-4]
            if not triangles: continue
            n = [sum(cross(*[p[i] for i in t])[k] for t in triangles) for k in range(3)]
            length = math.sqrt(sum(x * x for x in n))
            for corner in p:
                for x in corner[:3]: vertices += number(x, 0.001)
                for x in n: vertices += number(x / length, 1 / 128 / 65536)
                for x in corner[3:]: vertices += number(x, 1 / 65536)
            for t in triangles: indices += struct.pack('>3I', *[count + i for i in t])
            count += len(p)
        material = bytes([*self.color, self.alpha, *self.untextured, 255, self.lods, 0, 0, 0, 0, 0, 0, 0])
        material += str(self.texture).encode().ljust(4, b'\0')
        data = struct.pack('>3I', len(material), count, len(indices) // 4) + material + vertices + indices
        name = self.name.encode() + b'\0' * (4 - len(self.name) % 4)
        return struct.pack('>2I', 0, len(name)) + name + struct.pack('>I', len(data)) + data


def save(name, text, textures, parts, routes=''):
    with open(os.path.join(TILES, name + '.glb'), 'wb') as f:
        f.write(b'\0GLB' + b''.join(p.data() for p in parts if p.polygons))
    with open(os.path.join(TILES, name + '.conf'), 'w') as f:
        f.write('# Tile meta-data file; the model is made by tools/maketiles.py\n\n[description]\n\ntext = %s\n\n'
                '[model]\n\nglbfile = tiles/%s.glb\ntextures = %s\n%s' % (text, name, ';'.join(textures), routes))


GRASS = 'textures/grass2.jpg mu=0.9 roll=20'
GRID = 'textures/roadgrid.png mu=1 roll=1'  # drives like a road
SLOPE = '''
[routes]

number = 1

[route0]

in_number = 1
in_0 = 0,0,1

out_number = 3
out_0 = 0,1,-1
out_1 = 0,1,-2
out_2 = 0,0,-2
'''


# ---------------------------------------- Ramps of bridges

def ramp_height(z):
    return LEVEL * (HALF - z) / (2 * HALF)


def ramp_parts(wall_texture):
    road = Part('Road', 1, SURFACE)
    road.add((ROAD, 0, HALF, 1, 4), (ROAD, LEVEL, -HALF, 1, 0), (-ROAD, LEVEL, -HALF, 0, 0), (-ROAD, 0, HALF, 0, 4))
    # The walls get higher at the beginning, so nobody drives against their end
    walls = Part('Walls', wall_texture, SOLID)
    low = HALF - 12.0
    for side in (-1, 1):
        for z0, z1, h0, h1 in ((-HALF, low, WALL_HEIGHT, WALL_HEIGHT), (low, HALF, WALL_HEIGHT, 0.0)):
            y0, y1 = ramp_height(z0), ramp_height(z1)
            inside, outside = side * ROAD, side * WALL
            quads = [[(inside, y0, z0), (inside, y1, z1), (inside, y1 + h1, z1), (inside, y0 + h0, z0)],
                     [(outside, y1, z1), (outside, y0, z0), (outside, y0 + h0, z0), (outside, y1 + h1, z1)],
                     [(inside, y0 + h0, z0), (inside, y1 + h1, z1), (outside, y1 + h1, z1), (outside, y0 + h0, z0)]]
            for q in quads:
                q = [(x, y, z, z / 4, (x if q is quads[2] else -y) / 4) for x, y, z in q]
                walls.add(*(q if side > 0 else q[::-1]))
    walls.add(*[(x, y, -HALF, x / 4, -y / 4) for x, y in ((-ROAD, LEVEL), (-WALL, LEVEL), (-WALL, LEVEL + WALL_HEIGHT), (-ROAD, LEVEL + WALL_HEIGHT))])
    walls.add(*[(x, y, -HALF, x / 4, -y / 4) for x, y in ((WALL, LEVEL), (ROAD, LEVEL), (ROAD, LEVEL + WALL_HEIGHT), (WALL, LEVEL + WALL_HEIGHT))])
    return road, walls


def cable_parts():
    """At both sides, a mast at the upper end, and a cable from its top to the beginning of the grid, as in the
    original. They are only visible, so nobody gets caught in them, and the tile drives as before."""
    color = (255, 105, 255), (252, 84, 252)
    masts, cables = Part('Masts', 4, VISIBLE, *color), Part('Cables', 4, VISIBLE, *color)
    end = -HALF + 0.3
    top = LEVEL + WALL_HEIGHT + 14.5
    for side in (-1, 1):
        x = side * (ROAD + WALL) / 2  # on the wall
        masts.tube([(x, ramp_height(end) + WALL_HEIGHT - 0.1, end), (x, top, end)], [0.30, 0.30], 6)
        cables.tube([(x, ramp_height(0.0) + WALL_HEIGHT - 0.1, 0.0), (x, top - 0.1, end)], [0.24, 0.24], 6)
    return masts, cables


def make_ramps():
    # On pillars. The upper half of the road is a grid, as in the original
    road, walls = ramp_parts(2)
    grid = road.copy().clip(2, 0.0, False)
    grid.name, grid.texture = 'Grid', 5
    road.clip(2, 0.0, True)
    grass = Part('Grass', 0, SURFACE)
    grass.box(-HALF, HALF, 0, 0, -HALF, HALF, 60, 'Y')
    slab = Part('Slab', 3, SOLID)
    thick = 0.8
    foot = HALF - 2 * HALF * thick / LEVEL  # where the lower side comes out of the ground
    slab.add(*[(x, ramp_height(z) - thick, z, x / 8, z / 8) for x, z in ((-WALL, -HALF), (WALL, -HALF), (WALL, foot), (-WALL, foot))])
    grid_below = Part('Grid below', 5, SOLID)
    grid_below.polygons = [[(x, y, z, 0.5 + 0.5 * x / ROAD, (z + HALF) / 15) for x, y, z, _, _ in p] for p in slab.copy().clip(2, 0.0, False).polygons]
    slab.clip(2, 0.0, True)
    slab.add(*[(x, y, -HALF, x / 8, -y / 8) for x, y in ((WALL, LEVEL - thick), (-WALL, LEVEL - thick), (-WALL, LEVEL), (WALL, LEVEL))])
    slab.add(*[(WALL, y, z, z / 8, -y / 8) for y, z in ((0, HALF), (0, foot), (LEVEL - thick, -HALF), (LEVEL, -HALF))])
    slab.add(*[(-WALL, y, z, z / 8, -y / 8) for y, z in ((LEVEL, -HALF), (LEVEL - thick, -HALF), (0, foot), (0, HALF))])
    # Closed where it is too low for a car, or the slab would press it through the ground. Only the lower
    # half is solid, because a car that lands on the ramp comes a bit below the road for a moment.
    front = HALF - 2 * HALF * (3.0 + thick) / LEVEL
    foot_solid, foot_visible = Part('Foot', 3, SOLID), Part('Foot top', 3, NEAR)
    for part, y0, y1 in ((foot_solid, 0, 1.4), (foot_visible, 1.4, 3.0)):
        part.add(*[(x, y, front, x / 8, -y / 8) for x, y in ((WALL, y0), (-WALL, y0), (-WALL, y1), (WALL, y1))])
    foot_visible.add(*[(WALL, y, z, z / 8, -y / 8) for y, z in ((0, foot), (0, front), (3.0, front))])
    foot_visible.add(*[(-WALL, y, z, z / 8, -y / 8) for y, z in ((3.0, front), (0, front), (0, foot))])
    pillars = Part('Pillars', 3, SOLID)
    for z in (-26.0, -9.0, 8.0):
        for x in (-6.0, 4.8):
            pillars.box(x, x + 1.2, 0, ramp_height(z + 0.6) - thick + 0.05, z - 0.6, z + 0.6, 4, 'xXzZ')
        beam = ramp_height(z + 0.6) - thick
        pillars.box(-6.9, 6.9, beam - 0.9, beam + 0.05, z - 0.7, z + 0.7, 4, 'xXyzZ')
    save('jump1-bridge', 'Ramp of a bridge', [GRASS, 'textures/road1.jpg mu=1 roll=1', 'textures/bricks1.jpg scale=4', 'textures/concrete1.jpg', 'textures/whitetexture.jpg', GRID],
         [grass, road, walls, slab, foot_solid, foot_visible, pillars, *cable_parts(), grid_below, grid], SLOPE)

    # Solid, like the bridge with walls to the ground
    road, walls = ramp_parts(2)
    grass = Part('Grass', 0, SURFACE)
    for x0, x1 in ((-HALF, -WALL), (WALL, HALF)): grass.box(x0, x1, 0, 0, -HALF, HALF, 60, 'Y')
    sides = Part('Sides', 2, SOLID)
    sides.add(*[(WALL, y, z, z / 4, -y / 4) for y, z in ((0, HALF), (0, -HALF), (LEVEL, -HALF))])
    sides.add(*[(-WALL, y, z, z / 4, -y / 4) for y, z in ((LEVEL, -HALF), (0, -HALF), (0, HALF))])
    sides.add(*[(x, y, -HALF, x / 4, -y / 4) for x, y in ((WALL, 0), (-WALL, 0), (-WALL, LEVEL), (WALL, LEVEL))])
    save('jump1-solid', 'Ramp of a solid bridge', [GRASS, 'textures/road1.jpg mu=1 roll=1', 'textures/bricks1.jpg scale=4'],
         [grass, road, walls, sides], SLOPE)


# ---------------------------------------- Wide corners with a split

def make_splits():
    """The left ones; the right ones are their mirror images"""
    # The outside and the inside of the corner, as in corner2x2_inleft
    outside = [(-7.5, -30, 0), (-7.5, -15, .76), (-5.92, 0, 1.54), (.14, 15, 2.36), (9.38, 30, 3.26)]
    inside = [(7.5, -30, 0), (7.5, -15, .9), (8.4, -4.48, 1.54), (13.55, 8.28, 2.36), (21.41, 21.04, 3.26), (30, 30, 3.96)]
    curve = Part('Side road', 1, SURFACE)
    for i in range(4):
        (ax, az, av), (bx, bz, bv) = outside[i:i + 2]
        (cx, cz, cv), (dx, dz, dv) = inside[i:i + 2]
        curve.add((ax, 0, az, 0, av), (bx, 0, bz, 0, bv), (dx, 0, dz, 1, dv), (cx, 0, cz, 1, cv))
    curve.add((21.41, 0, 21.04, 1, 3.26), (9.38, 0, 30, 0, 3.26), (30, 0, 30, 1, 3.96))
    curve.clip(0, ROAD, True)

    # The picture begins where the corner begins, with its top (v = 1). Its lines leave it at the places where those of the
    # side road are: v = 0.73 and 0.06. At its tip, grass comes between the roads.
    end = 15 + 15 * (ROAD - .14) / (9.38 - .14)
    open_road = Part('Road at the split', 2, SURFACE)
    lengths = ((-15, 1), (-2.3, .73), (23.8, .06), (HALF, 0))
    for (a, va), (b, vb) in zip(lengths, lengths[1:]):
        open_road.add(*[(x, 0, z, 0.5 + x / 15, v) for x, z, v in ((ROAD, b, vb), (ROAD, a, va), (-ROAD, a, va), (-ROAD, b, vb))])
    before = Part('Road', 1, SURFACE)
    before.add(*[(x, 0, z, 0.5 + x / 15, (z + 30) / 15) for x, z in ((ROAD, -15), (ROAD, -HALF), (-ROAD, -HALF), (-ROAD, -15))])
    grass = Part('Grass', 0, SURFACE)

    def lawn(*corners):
        grass.add(*[(x, 0, z, 0.5 + x / 60, 0.5 + z / 60) for x, z in corners])
    lawn((-ROAD, HALF), (-ROAD, -HALF), (-HALF, -HALF), (-HALF, HALF))
    lawn((ROAD, HALF), (9.38, HALF), (ROAD, end))
    points = [(x, z) for x, z, v in inside]
    for a, b in zip(points[1:], points[2:]): lawn(b, (HALF, -HALF), a)
    lawn(points[1], (HALF, -HALF), points[0])
    blocks = Part('Corner blocks', 3, NEAR)
    rim = [(5.5, -15), (6.4, -4.48), (11.55, 9.3), (19.75, 22), (27, 30)]
    for i in range(4):
        a, b, c, d = rim[i], rim[i + 1], points[i + 2], points[i + 1]
        blocks.add((*a[:1], .1, a[1], i, 0), (b[0], .1, b[1], i + 1, 0), (c[0], .1, c[1], i + 1, 1), (d[0], .1, d[1], i, 1))
    blocks.clip(0, ROAD, True)
    entrance = [grass, before, open_road, curve, blocks]

    # The middle: the corner only touches this tile
    corner = Part('Side road', 1, SURFACE)
    corner.add((30, 0, -30, 1, 4), (9.38, 0, -30, 0, 3.26), (18.93, 0, -18.94, 0, 4), (30, 0, -9.38, 0, 4.74))
    straight = Part('Road', 1, SURFACE)
    straight.add(*[(x, 0, z, 0.5 + x / 15, (z + 30) / 15) for x, z in ((ROAD, HALF), (ROAD, -HALF), (-ROAD, -HALF), (-ROAD, HALF))])
    grass = Part('Grass', 0, SURFACE)
    lawn((-ROAD, HALF), (-ROAD, -HALF), (-HALF, -HALF), (-HALF, HALF))
    lawn((18.93, -18.94), (9.38, -30), (ROAD, -30))
    lawn((18.93, -18.94), (ROAD, -30), (ROAD, 30))
    lawn((18.93, -18.94), (ROAD, 30), (30, 30))
    lawn((18.93, -18.94), (30, 30), (30, -9.38))
    block = Part('Corner blocks', 3, NEAR)
    block.add((30, .1, -30, .25, 1), (27, .1, -30, 0, 0), (30, .1, -27, .5, 0))
    middle = [grass, straight, corner, block]

    textures = [GRASS, 'textures/road2.jpg mu=1 roll=1', 'textures/splits1.jpg mu=1 roll=1', 'textures/cornerblocks.jpg mu=0.9 roll=1']
    split = '''
[routes]

number = 2
type=split

[route0]

in_number = 1
in_0 = 0,0,-1

out_number = 1
out_0 = 0,0,1

[route1]

in_number = 1
in_0 = 0,0,-1

out_number = 1
out_0 = %d,0,1
'''
    through = '''
[routes]

number = 1

[route0]

in_number = 1
in_0 = %s

out_number = 1
out_0 = %s
'''
    for side, sign in (('left', 1), ('right', -1)):
        if sign < 0:
            entrance = [p.copy(lambda x, y, z, u, v: (-x, y, z, u, v), True) for p in entrance]
            middle = [p.copy(lambda x, y, z, u, v: (-z, y, -x, u, v), True) for p in middle]
            for p in middle: p.polygons = [q[-1:] + q[:-1] for q in p.polygons]  # the same first corner, so also the same triangles
        save('corner2x2_insplit' + side, 'Wide corner split to the ' + side, textures, entrance, split % sign)
        save('corner2x2_midsplit' + side, 'Wide corner split to the %s, mid section' % side, textures, middle,
             through % (('0,0,-1', '0,0,1') if sign > 0 else ('1,0,0', '-1,0,0')))


def make_sharp_splits():
    """The side road of the old sharp corners with a split. Its lines jumped by some metres where it leaves the picture of
    the split, because one triangle was stretched along the whole joint. The outline stays the same."""
    edge = 7.499
    inside = [(edge, -30), (9.211, -21.453), (14.085, -14.085), (21.452, -9.212), (30, -7.501)]
    outside = [(-7.5, -30), (-4.64, -15.65), (3.441, -3.441), (15.646, 4.649), (30, 7.498)]  # half of it is on the other road
    road = Part('Bochtweg quads', 1, SURFACE)
    for i in range(4):
        corners = ((outside[i], 0, i), (outside[i + 1], 0, i + 1), (inside[i + 1], 1, i + 1), (inside[i], 1, i))
        road.add(*[(x, .001, z, u, v) for (x, z), u, v in corners])
    road.clip(0, edge, True)
    for side in ('left', 'right'):
        if side == 'right': road = road.copy(lambda x, y, z, u, v: (-x, y, z, u, v), True)
        for ending in ('', '-reflect'):
            path = os.path.join(TILES, 'splits%s1%s.glb' % (side, ending))
            with open(path, 'rb') as f: old = f.read()
            data, pos = old[:4], 4
            while pos < len(old):
                begin = pos + 8 + struct.unpack('>I', old[pos + 4:pos + 8])[0]
                end = begin + 4 + struct.unpack('>I', old[begin:begin + 4])[0]
                name = old[pos + 8:begin].rstrip(b'\0')
                if name == b'Bochtweg quads':
                    new = road.data()
                    material = begin + 16 - pos  # the old one, which can be a mirror
                    data += new[:material] + old[begin + 16:begin + 36] + new[material + 20:]
                elif name != b'bochtweg Trianglestrip': data += old[pos:end]  # that was the rest of the side road
                pos = end
            with open(path, 'wb') as f: f.write(data)


# ---------------------------------------- Scenery

def make_cactuses():
    grass = Part('Grass', 0, SURFACE)
    grass.box(-HALF, HALF, 0, 0, -HALF, HALF, 60, 'Y')
    plants = Part('Cactus', -1, SOLID, (62, 122, 58))
    # Place, height, and the arms: height on the trunk, length to the side, length upwards
    for x, z, h, arms in ((2, -3, 6.2, ((2.2, -1.5, 2.3), (3.0, 1.3, 1.7))), (-17, 12, 4.4, ((1.9, 1.1, 1.4),)),
                          (18, 15, 5.2, ((2.0, 1.4, 1.6), (2.6, -1.2, 1.2))), (13, -19, 3.4, ()), (-14, -17, 5.6, ((2.4, -1.4, 1.9),))):
        r = 0.075 * h
        plants.tube([(x, -0.2, z), (x, 0.5 * h, z), (x, h - 0.6 * r, z), (x, h, z)], [0.85 * r, r, 0.85 * r, 0.4 * r], 9)
        for y, side, up in arms:
            s = 0.62 * r
            plants.tube([(x, y, z), (x + 0.75 * side, y + 0.05, z), (x + side, y + 0.5, z), (x + side, y + up - 0.5 * s, z), (x + side, y + up, z)],
                        [s, s, s, 0.85 * s, 0.4 * s], 7)
    save('cactus', 'Cactuses', [GRASS], [grass, plants])


def make_gas_station():
    yard = Part('Yard', 1, SURFACE)
    yard.box(-18, 18, 0, 0, -16, 20, 8, 'Y')
    grass = Part('Grass', 0, SURFACE)
    for x0, x1, z0, z1 in ((-30, -18, -30, 30), (18, 30, -30, 30), (-18, 18, -30, -16), (-18, 18, 20, 30)):
        grass.box(x0, x1, 0, 0, z0, z1, 60, 'Y')
    shop = Part('Shop', 2, SOLID)
    shop.box(-11, 11, 0, 4.2, -15, -6, 4, 'xXzZ')
    roof = Part('Roofs', -1, SOLID, (232, 232, 226))
    roof.box(-11.6, 11.6, 4.2, 4.8, -15.6, -5.2)
    roof.box(-12, 12, 5.2, 6.1, 0, 14)
    red = Part('Red stripes', -1, 15, (205, 40, 32))
    red.box(-12.06, 12.06, 5.45, 5.85, -0.06, 14.06, faces='xXzZ')
    red.box(-11.66, 11.66, 4.35, 4.65, -15.66, -5.14, faces='xXzZ')
    posts = Part('Posts', -1, SOLID, (170, 174, 180))
    for x in (-8, 8):
        for z in (3, 11): posts.box(x - 0.2, x + 0.2, 0, 5.2, z - 0.2, z + 0.2, faces='xXzZ')
    islands = Part('Islands', 1, SOLID)
    pumps = Part('Pumps', -1, SOLID, (205, 40, 32))
    screens = Part('Screens', -1, DETAIL, (225, 232, 240))
    hoses = Part('Hoses', -1, DETAIL, (25, 25, 28))
    for x in (-8, 8):
        islands.box(x - 0.9, x + 0.9, 0, 0.18, 1.5, 12.5, 4, 'xXYzZ')
        for z in (5.5, 8.5):
            pumps.box(x - 0.35, x + 0.35, 0.18, 1.75, z - 0.5, z + 0.5, faces='xXYzZ')
            screens.box(x - 0.37, x + 0.37, 1.15, 1.6, z - 0.38, z + 0.38, faces='xX')
            for side in (-1, 1): hoses.box(*sorted((x + 0.36 * side, x + 0.46 * side)), 0.5, 1.1, z + 0.36, z + 0.44)
    sign = Part('Sign', -1, SOLID, (205, 40, 32))
    sign.box(14.2, 17.0, 5.2, 7.6, 17.7, 18.1)
    posts.box(15.4, 15.8, 0, 5.2, 17.75, 18.05, faces='xXzZ')
    white = Part('White signs', -1, 15, (240, 240, 236))
    white.box(14.6, 16.6, 5.6, 6.3, 17.64, 18.16, faces='zZ')
    windows, door = Part('Windows', 3, 15), Part('Door', 4, 15)

    def front(part, x0, x1, y0, y1):
        z = -5.95
        part.add((x0, y0, z, 0, 1), (x1, y0, z, 1, 1), (x1, y1, z, 1, 0), (x0, y1, z, 0, 0))
    for x in (-9.5, -5.7, 3.0, 6.8): front(windows, x, x + 3.0, 0.9, 3.2)
    front(door, -1.2, 1.2, 0, 2.9)
    save('gasstation', 'Gas station', [GRASS, 'textures/concrete2.jpg mu=1 roll=1', 'textures/bricks2.jpg scale=2', 'textures/window1.jpg', 'textures/door1.jpg'],
         [grass, yard, shop, roof, red, posts, islands, pumps, screens, hoses, sign, white, windows, door])


# ---------------------------------------- Tunnels

def read_car(name):
    """The parts of a car, standing on the ground: name, detail, color, reflection, corners and indices. None is the paint."""
    folder = os.path.join(TILES, '..', 'cars')
    with open(os.path.join(folder, name + '.conf'), encoding='utf-8') as f: conf = f.read()
    places = [[float(x) for x in line.split('=')[1].split(',')] for line in conf.split('\n') if line.startswith('position')]
    parts, ground = [], 0.0

    def read(file, move, wheel):
        nonlocal ground
        with open(os.path.join(folder, name, file), 'rb') as f: data = f.read()
        pos = 4
        while pos < len(data):
            kind, length = struct.unpack('>2I', data[pos:pos + 8])
            part = data[pos + 8:pos + 8 + length].rstrip(b'\0').decode()
            start = pos + 8 + length
            pos = start + 4 + struct.unpack('>I', data[start:start + 4])[0]
            animation = struct.unpack('>I', data[start + 4:start + 8])[0] if kind == 1 else 0
            start += 8 if kind == 1 else 4
            size, count, number_of_indices = struct.unpack('>3I', data[start:start + 12])
            material = data[start + 12 + animation:][:size]
            if 'ollision' in part: continue
            start += 12 + animation + size
            corners = []
            for i in range(start, start + 32 * count, 32):
                values = [k - 0x7FFFFFFF for k in struct.unpack('>6I', data[i:i + 24])]
                corners.append(move([0.001 * k for k in values[:3]], [k / 128 / 65536 for k in values[3:]]))
            if wheel: ground = min(ground, min(c[0][1] for c in corners))
            indices = struct.unpack('>%dI' % number_of_indices, data[start + 32 * count:][:4 * number_of_indices])
            paint = material[3] == 0  # the color that the player selects
            lods = NEAR if wheel else DETAIL if number_of_indices < 150 and not paint else VISIBLE
            parts.append((part, lods, None if paint else tuple(material[:3]), material[9], corners, indices))

    read('body.glb', lambda p, n: (p, n), False)
    for x, y, z in places:
        read('wheel.glb', lambda p, n: ([p[0] - x, p[1] + y, p[2] + z], n), True)
        read('wheel.glb', lambda p, n: ([x - p[0], p[1] + y, z - p[2]], [-n[0], n[1], -n[2]]), True)
    return [(part, lods, color, mirror, [([p[0], p[1] - ground, p[2]], n) for p, n in corners], indices)
            for part, lods, color, mirror, corners, indices in parts]


class Car:
    """A copy of a car at a place, for the same list as the other parts"""
    polygons = True  # not empty

    def __init__(self, metal, parts, paint, x=0.0, z=0.0, angle=0.0):
        self.metal, self.parts, self.paint, self.x, self.z = metal, parts, paint, x, z  # metal: the texture for the sound
        self.cos, self.sin = math.cos(math.radians(angle)), math.sin(math.radians(angle))

    def turn(self, p): return p[0] * self.cos + p[2] * self.sin, p[1], p[2] * self.cos - p[0] * self.sin

    def data(self):
        ret, groups = b'', {}
        # Parts of the same kind together: many cars can stand beside each other
        for part, lods, color, mirror, corners, indices in self.parts:
            vertices, triangles = groups.setdefault((lods, color or self.paint, mirror), ([], []))
            triangles += [len(vertices) + i for i in indices]
            for p, n in corners:
                p, n = self.turn(p), self.turn(n)
                vertices.append(b''.join([number(p[0] + self.x, 0.001), number(p[1], 0.001), number(p[2] + self.z, 0.001)] +
                                         [number(k, 1 / 128 / 65536) for k in n] + [number(0.0, 1 / 65536)] * 2))
        for (lods, color, mirror), (vertices, triangles) in groups.items():
            material = bytes([*color, 255, *color, 255, lods, mirror]) + bytes(10)
            data = struct.pack('>3I', len(material), len(vertices), len(triangles)) + material + b''.join(vertices)
            data += struct.pack('>%dI' % len(triangles), *triangles)
            ret += struct.pack('>2I', 0, 4) + b'Car\0' + struct.pack('>I', len(data)) + data
        # Other cars hit a box
        points = [c[0] for part in self.parts for c in part[4]]
        x0, x1, z0, z1 = [f(p[k] for p in points) for k in (0, 2) for f in (min, max)]
        box = Part('Solid car', self.metal, 16)
        box.box(x0, x1, 0, max(p[1] for p in points), z0, z1, faces='xXYzZ')
        for i, polygon in enumerate(box.polygons):
            turned = [self.turn(c) for c in polygon]
            box.polygons[i] = [(x + self.x, y, z + self.z, 0.0, 0.0) for x, y, z in turned]
        return ret + box.data()


def make_parked_cars():
    """In the original, other track editors can put the cars of the player and of the opponent beside the road"""
    metal = 'textures/metal.jpg'
    countach, porsche = read_car('countach'), read_car('porsche911')
    grass = Part('Grass', 0, SURFACE)
    grass.box(-HALF, HALF, 0, 0, -HALF, HALF, 60, 'Y')
    red, yellow, blue, white, green, silver = (200, 20, 20), (250, 205, 20), (30, 70, 170), (235, 235, 235), (20, 95, 45), (150, 155, 160)
    save('parkedcar1', 'Parked car, Countach', [GRASS, metal], [grass, Car(1, countach, red)])
    save('parkedcar2', 'Parked car, Porsche 911', [GRASS, metal], [grass, Car(1, porsche, silver)])

    width, depth, space = 15.0, 6.0, 5.0
    grass = Part('Grass', 0, SURFACE)
    for x0, x1, z0, z1 in ((-HALF, -width, -HALF, HALF), (width, HALF, -HALF, HALF), (-width, width, -HALF, -12), (-width, width, 12, HALF)):
        grass.box(x0, x1, 0, 0, z0, z1, 60, 'Y')
    ground = Part('Car park', 1, SURFACE)
    ground.box(-width, width, 0, 0, -12, 12, 8, 'Y')
    lines = Part('Lines', -1, NEAR, (235, 235, 235))
    for side in (-1, 1):
        for i in range(7):
            x = -width + .1 + i * (2 * width - .2) / 6
            lines.box(x - .07, x + .07, 0, .02, min(side * 12, side * (12 - depth)), max(side * 12, side * (12 - depth)), faces='Y')
    cars = [Car(2, car, paint, (place - 2.5) * space, side * 8.9 + shift, 0 if (side < 0) != backwards else 180) for car, paint, place, side, shift, backwards in
            ((countach, yellow, 0, -1, .1, False), (porsche, blue, 1, -1, -.1, False), (porsche, white, 4, -1, 0, True),
             (porsche, green, 0, 1, .1, False), (countach, white, 3, 1, -.1, False), (porsche, red, 5, 1, 0, True))]
    save('carpark', 'Car park', [GRASS, 'textures/concrete1.jpg mu=1 roll=1', metal], [grass, ground, lines] + cars)


def add_parts(name, parts, textures):
    """To a tile that wasn't made by this script. The names of our parts begin with '+', so they are replaced the next time."""
    path = os.path.join(TILES, name)
    with open(path + '.glb', 'rb') as f: old = f.read()
    data, pos = old[:4], 4
    while pos < len(old):
        length = struct.unpack('>I', old[pos + 4:pos + 8])[0]
        end = pos + 12 + length + struct.unpack('>I', old[pos + 8 + length:pos + 12 + length])[0]
        if old[pos + 8:pos + 9] != b'+': data += old[pos:end]
        pos = end
    with open(path + '.glb', 'wb') as f: f.write(data + b''.join(p.data() for p in parts))
    with open(path + '.conf', encoding='utf-8') as f: lines = f.read().split('\n')
    lines = ['textures = ' + ';'.join(textures) if line.startswith('textures') else line for line in lines]
    with open(path + '.conf', 'w', encoding='utf-8') as f: f.write('\n'.join(lines))


def textures_of(name):
    with open(os.path.join(TILES, name + '.conf'), encoding='utf-8') as f: return f.read().split('textures = ')[1].split('\n')[0].split(';')


def make_tunnels():
    """The old tunnels were only made for the inside of a hill. On flat land they need more: the ground beside
    the tunnel, its outside, and the walls below the slopes of the entrance. In a hill, all this is hidden."""
    road, bricks, concrete = 'textures/road1.jpg mu=1 roll=1', 'textures/bricks2.jpg scale=2', 'textures/concrete1.jpg'
    wall, top = 8.3, 9.8

    grass = Part('+Grass', 3, SURFACE)
    for x0, x1 in ((-HALF, -ROAD), (ROAD, HALF)): grass.box(x0, x1, 0, 0, -HALF, HALF, 60, 'Y')
    outside = Part('+Outside', 1, SOLID)
    outside.box(-wall, wall, 0, top, -HALF, HALF, 8, 'xX')
    roof = Part('+Roof', 2, SURFACE)
    roof.box(-wall, wall, 0, top, -HALF, HALF, 8, 'Y')
    ends = Part('+Ends', 1, NEAR)  # without an entrance
    for x0, x1, y0 in ((-wall, -ROAD, 0), (ROAD, wall, 0), (-ROAD, ROAD, 9)): ends.box(x0, x1, y0, top, -HALF, HALF, 8, 'zZ')
    add_parts('tunnelhoriz', [grass, outside, roof, ends], [road, bricks, concrete, GRASS])

    # The solid walls are lower than the visible ones, so a car that drives over the edge of a hill doesn't hit them
    parts = []
    for name, lods, lower in (('+Walls', 15, 0.0), ('+Solid walls', 16, 1.5)):
        walls = Part(name, 2, lods)
        front, high = HALF - 2 * HALF * lower / LEVEL, LEVEL - lower
        walls.add(*[(HALF, y, z, z / 8, -y / 8) for y, z in ((0, front), (0, -HALF), (high, -HALF))])
        walls.add(*[(-HALF, y, z, z / 8, -y / 8) for y, z in ((high, -HALF), (0, -HALF), (0, front))])
        for x0, x1, y0 in ((-HALF, -ROAD, 0), (ROAD, HALF, 0), (-ROAD, ROAD, 9)): walls.box(x0, x1, y0, high, -HALF, HALF, 8, 'z')
        parts.append(walls)
    add_parts('tunnelin1', parts, [GRASS, road, bricks, concrete])

    # One can land on the old tunnel on flat land, so the wheels need a surface there, not only the body of the car
    path = os.path.join(TILES, 'tunnels.glb')
    with open(path, 'rb') as f: data = bytearray(f.read())
    pos = 4
    while pos < len(data):
        kind, length = struct.unpack('>2I', data[pos:pos + 8])
        start = pos + 8 + length
        if data[pos + 8:start].rstrip(b'\0') == b'Top Box-R': data[start + (16 if kind == 0 else 20) + 8] = SURFACE
        pos = start + 4 + struct.unpack('>I', data[start:start + 4])[0]
    with open(path, 'wb') as f: f.write(data)


def make_bridge_insides():
    """The bodies of bridges are hollow. They had no ground inside, so a car that drove in there fell out of the world, and
    walls only for the outside, so one could look and drive through them from the inside."""
    wall, end = 8.0, 15.0  # half the width of the body, and where the passage of the viaduct begins
    for name, places, slope in (('bridgehoriz1', ((-HALF, HALF),), 0.0), ('bridgediag1', ((-HALF, HALF),), LEVEL),
                                ('viaduct1', ((-HALF, -end), (end, HALF)), 0.0)):
        across = name == 'viaduct1'  # this one goes from west to east
        floor, walls = Part('+Floor', 0, SURFACE), Part('+Inside', 1, SOLID, untextured=(140, 86, 65))

        def ground(z): return slope * (HALF - z) / (2 * HALF)
        for a, b in places:
            corners = ((a, wall), (b, wall), (b, -wall), (a, -wall)) if across else ((-wall, b), (wall, b), (wall, a), (-wall, a))
            floor.add(*[(x, ground(z), z, 0.5 + x / 60, 0.5 + z / 60) for x, z in corners])
            # Bricks as large as at the outside
            sides = [((a, -wall), (b, -wall)), ((b, wall), (a, wall))] if across else [((-wall, b), (-wall, a)), ((wall, a), (wall, b))]
            if across: sides.append(((-end, -wall), (-end, wall)) if b < 0 else ((end, wall), (end, -wall)))
            for p, q in sides:
                walls.add(*[(x, y, z, (x + z) / 5, (LEVEL - y) / 4.5) for (x, z), y in ((p, ground(p[1])), (q, ground(q[1])), (q, LEVEL), (p, LEVEL))])
        add_parts(name, [floor, walls], textures_of(name))

    # The road on top of them had no lower side
    ceiling = Part('+Bottom', 2, SOLID, untextured=(146, 146, 146))
    ceiling.add(*[(x, 0.0, z, x / 16, z / 16) for x, z in ((-wall, -HALF), (wall, -HALF), (wall, HALF), (-wall, HALF))])
    add_parts('bridgeroad1', [ceiling], textures_of('bridgeroad1')[:2] + ['textures/concrete1.jpg'])


# ---------------------------------------- Dividers

class Lamp:
    """A round lamp that blinks: two textures, and it is bright at night"""
    polygons = True

    def __init__(self, x, y, z, radius, on, off, seconds):
        self.place, self.radius, self.pictures, self.seconds = (x, y, z), radius, (on, off), seconds

    def data(self):
        disc = Part('+Lamp', self.pictures[0], VISIBLE)
        x, y, z = self.place
        angles = [math.radians(22.5 + 45 * i) for i in range(8)]  # as in the original
        disc.add(*[(x + self.radius * math.cos(a), y + self.radius * math.sin(a), z, 0.5 + 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a)) for a in angles])
        old = disc.data()
        start = 8 + struct.unpack('>I', old[4:8])[0]
        size, count, number_of_indices = struct.unpack('>3I', old[start + 4:start + 16])
        material, rest = old[start + 16:start + 16 + size], old[start + 16 + size:]
        material = material[:8] + bytes([VISIBLE, 0, 150, 0]) + str(self.pictures[0]).encode().ljust(4, b'\0')
        animation = struct.pack('>7I', 2, *[0x7FFFFFFF] * 6) + struct.pack('>2I', int(1000 * self.seconds), len(self.pictures))
        for picture in self.pictures: animation += ('%d' % picture).encode().ljust(4, b'\0')
        data = struct.pack('>4I', len(animation), len(material), count, number_of_indices) + animation + material + rest
        return struct.pack('>I', 1) + old[4:start] + struct.pack('>I', len(data)) + data


def make_dividers():
    """Where the divider of a highway ends, there is a red warning light, as in the original"""
    grass, road2, road1, bricks = GRASS, 'textures/road2.jpg mu=1 roll=1', 'textures/road1.jpg mu=1 roll=1', 'textures/bricks1.jpg'
    concrete, on, off = 'textures/concrete1.jpg', 'textures/lamp_on.png', 'textures/lamp_off.png'
    for name, textures in (('hroade', [grass, road2, bricks + ' scale=4']), ('heroade', [road1, bricks])):
        number = len(textures)
        post = Part('+Post', number, SOLID)
        post.box(-1.15, 1.15, 0, 5.4, -4.4, -3.4, faces='xXYzZ')
        add_parts(name, [post, Lamp(0, 4.25, -3.37, 0.85, number + 1, number + 2, 0.5)], textures + [concrete, on, off])


# ---------------------------------------- Spirals

def make_spirals():
    """The road goes up in a circle, so it is twisted. The old models had 16 large triangles for each quarter, and every
    second one was much steeper, so the cars rocked. Small ones are almost as smooth as a real road."""
    steps, strips = 16, 4  # along and across the road
    inner, outer, rise, wall = HALF - ROAD, HALF + ROAD, LEVEL / 4, 3.0
    # The upper end of a quarter is in the north. The last one belongs to the next level
    for quarter, bottom in enumerate((0, rise, 2 * rise, -rise), 1):
        def point(i, radius, high=0.0):
            a = 0.5 * math.pi * i / steps
            return HALF - radius * math.cos(a), bottom + rise * (1 - i / steps) + high, -HALF + radius * math.sin(a)

        gray, brown = (75, 75, 75), (140, 86, 65)
        road = Part('Road', 0, SURFACE, untextured=gray)
        walls = [Part('Wall %s %s' % (w, side), 1, NEAR + 16, untextured=brown) for w in ('in', 'out') for side in ('inside', 'outside')]
        for i in range(steps):
            v0, v1 = [4.0 * k / steps - 3.0 for k in (i, i + 1)]
            for j in range(strips):
                r0, r1 = [outer + (inner - outer) * k / strips for k in (j, j + 1)]
                u0, u1 = j / strips, (j + 1) / strips
                road.add((*point(i, r0), u0, v0), (*point(i + 1, r0), u0, v1), (*point(i + 1, r1), u1, v1))
                road.add((*point(i, r0), u0, v0), (*point(i + 1, r1), u1, v1), (*point(i, r1), u1, v0))
            u0, u1 = 16.0 * i / steps, 16.0 * (i + 1) / steps
            for radius, parts in ((inner, walls[:2][::-1]), (outer, walls[2:])):
                corners = [(*point(i, radius), u0, 2.0), (*point(i + 1, radius), u1, 2.0),
                           (*point(i + 1, radius, wall), u1, 0.0), (*point(i, radius, wall), u0, 0.0)]
                parts[0].add(*corners[::-1])
                parts[1].add(*corners)
        below = road.copy(reverse=True)
        below.name, below.texture, below.lods, below.untextured = 'Bottom', 2, SOLID, (146, 146, 146)
        parts = [road, *walls, below]
        for side in ('right', 'left'):
            # The same corner, but going up in the other direction
            if side == 'left': parts = [p.copy(lambda x, y, z, *uv: (-z, y, -x, *uv), reverse=True) for p in parts]
            with open(os.path.join(TILES, 'crkbridge%s%d.glb' % (side, quarter)), 'wb') as f:
                f.write(b'\0GLB' + b''.join(p.data() for p in parts))


def make_banked():
    """The old corners had 16 large plates for a quarter of a circle, with a sharp bend in the middle, and the road
    before them is twisted, but only had 8 triangles. Fast cars were shaken there."""
    steps, strips, high = 32, 8, 5.25  # steps for each half of the corner; with fewer strips, the wheels rattle
    gray, brown, green = (75, 75, 75), (140, 86, 65), (94, 129, 69)

    def write(name, parts):
        """Also the mirrored one, if there are two names"""
        for i, n in enumerate(name):
            if i == 1: parts = [p.copy(lambda x, y, z, *uv: (-x, y, z, *uv), reverse=True) for p in parts]
            with open(os.path.join(TILES, n + '.glb'), 'wb') as f:
                f.write(b'\0GLB' + b''.join(p.data() for p in parts))

    def make_parts():
        return [Part('Grass', 0, SURFACE, untextured=green), Part('Road', 1, SURFACE, untextured=gray),
                Part('Wall', 2, SOLID, untextured=brown)]

    # From a flat road in the south to a banked one in the north
    grass, road, wall = parts = make_parts()
    for side in (-1, 1):
        x = sorted((side * ROAD, side * HALF))
        grass.add(*[(a, 0.0, z, a / HALF, z / HALF) for a, z in ((x[0], HALF), (x[1], HALF), (x[1], -HALF), (x[0], -HALF))])

    def rise(i):
        # Round at both ends, so that fast cars don't take off
        t, low, top = i / steps, 0.1, 0.2
        slope = 1 / (1 - 0.5 * (low + top))
        if t < low: return high * slope * t * t / (2 * low)
        if t > 1 - top: return high * (1 - slope * (1 - t) ** 2 / (2 * top))
        return high * slope * (t - 0.5 * low)

    def point(i, j):
        x, z = ROAD - 2 * ROAD * j / strips, HALF - 2 * HALF * i / steps
        return x, rise(i) * j / strips, z, 1.0 - j / strips, 4.0 * (1 - i / steps)
    for i in range(steps):
        for j in range(strips):
            road.add(point(i, j), point(i + 1, j), point(i + 1, j + 1))
            road.add(point(i, j), point(i + 1, j + 1), point(i, j + 1))
        z0, z1 = [HALF - 2 * HALF * k / steps for k in (i, i + 1)]
        wall.add(*[(-ROAD, y, z, 13.2 * (HALF - z) / (2 * HALF), y / 4.5) for y, z in
                   ((0.0, z1), (0.0, z0), (rise(i), z0), (rise(i + 1), z1))])
    write(('bankedroad_in1', 'bankedroad_in2'), parts)

    # The corner starts in the north of the first tile, and ends in the east of the last one. Its middle is a bit
    # further away than on a circle, so that the inner edge goes through the corner of the tile there
    bulge = HALF * math.sqrt(8) - (3 * HALF - ROAD)

    def edge(i, outer, y=0.0):
        a = 0.25 * math.pi * i / steps
        r = 3 * HALF + (ROAD if outer else -ROAD) + bulge * math.sin(2 * a) ** 2
        return 3 * HALF - r * math.cos(a), y, r * math.sin(a) - HALF

    # The second tile is south of the first one
    for name, first, last, second in ((('bankedcorner_inleft', 'bankedcorner_inright'), 0, steps, False),
                                      (('bankedcorner_mid',), steps // 2, 3 * steps // 2, True)):
        grass, road, wall = parts = make_parts()
        inside = []
        for i in range(first, last):
            v0, v1 = [25.0 - 6.0 * k / steps for k in (i, i + 1)]
            # The first edge has the same corners as the twisted road, else there would be gaps of one pixel
            n = strips if i == 0 else 1
            start, end = (*edge(i, False), 1.0, v0), (*edge(i, True, high), 0.0, v0)
            road.add((*edge(i + 1, False), 1.0, v1), *[tuple(a + (b - a) * j / n for a, b in zip(start, end)) for j in range(n + 1)],
                     (*edge(i + 1, True, high), 0.0, v1))
            u0, u1 = [100.0 - 25.0 * k / steps for k in (i, i + 1)]
            wall.add((*edge(i, True), u0, 0.0), (*edge(i + 1, True), u1, 0.0),
                     (*edge(i + 1, True, high), u1, -2.1), (*edge(i, True, high), u0, -2.1))
            inside.append([edge(i, False)[::2], edge(i + 1, False)[::2]])
        for p in (road, wall): p.clip(2, HALF, second).clip(0, HALF, False)
        north, south = (HALF, 3 * HALF) if second else (-HALF, HALF)

        # The grass has the same corners as the road, so there are no holes
        def fan(x, z, line, reverse=False):
            for a, b in line:
                triangle = [(px, 0.0, pz, px / HALF, pz / HALF) for px, pz in (a, (x, z), b)]
                grass.add(*(triangle[::-1] if reverse else triangle))
        outside = [[(c[0], c[2]) for c in p if c[1] == 0.0] for p in wall.polygons]
        outside = sorted(sorted(line) for line in outside)  # from the north
        fan(-HALF, south, [[(-HALF, north), outside[0][0]], *outside])
        if second: fan(-HALF, south, [[outside[-1][1], (HALF, south)]])
        else: fan(HALF, north, inside, True)
        if second: parts = [p.copy(lambda x, y, z, *uv: (x, y, z - 2 * HALF, *uv)) for p in parts]
        write(name, parts)


def make_loopings():
    """The old ones consisted of 32 plates, with a bend of 11 degrees between them, so fast cars were shaken. A looping
    is a cylinder around x; its road also moves to the side, so that the way in and the way out are next to each other."""
    steps, radius = 64, 27.0  # steps for a quarter of the circle
    gray, concrete, green = (75, 75, 75), (93, 94, 92), (94, 129, 69)
    side_low = math.degrees(math.acos(1 - LEVEL / radius)) / 24  # how far to the side at the lower end of the middle

    def point(angle, right, y=None):
        """angle: 0 at the bottom, 180 at the top. right: the edge"""
        height = radius * (1 - math.cos(math.radians(angle)))
        if height < LEVEL: side = side_low * height / LEVEL
        elif height < 2 * LEVEL: side = side_low + (ROAD - 2 * side_low) * (height - LEVEL) / LEVEL
        else: side = ROAD - side_low * (3 * LEVEL - height) / LEVEL
        x = side + (0.0 if right else -2 * ROAD)
        return x, height if y is None else y, -HALF + radius * math.sin(math.radians(angle))

    def angles(level):
        """All steps in a tile, and its ends"""
        first, last = [math.degrees(math.acos(1 - LEVEL * k / radius)) for k in (level, level + 1)]
        return [first] + [90 * i / steps for i in range(2 * steps + 1) if first + 0.2 < 90 * i / steps < last - 0.2] + [last]

    def ramp(z): return -ROAD + (HALF - z) * ROAD / (2 * HALF)  # the left edge of the way in

    def write(name, parts):
        with open(os.path.join(TILES, name + '.glb'), 'wb') as f:
            f.write(b'\0GLB' + b''.join(p.data() for p in parts))

    road = Part('Road', 1, SURFACE, untextured=gray)
    grass = Part('Grass', 0, SURFACE, untextured=green)
    wall = Part('Concrete', 2, SOLID, untextured=concrete)
    cover = Part('Concrete above', 2, NEAR, untextured=concrete)
    road.add((ROAD, 0.0, HALF, 1.0, 4.0), (2 * ROAD, 0.0, -HALF, 1.0, 0.0), (0.0, 0.0, -HALF, 0.0, 0.0), (-ROAD, 0.0, HALF, 0.0, 4.0))

    def ground(*corners): grass.add(*[(x, 0.0, z, 0.5 + 0.5 * x / HALF, 0.5 + 0.5 * z / HALF) for x, z in corners])
    ground((HALF, HALF), (HALF, -HALF), (2 * ROAD, -HALF), (ROAD, HALF))
    ground((-2 * ROAD, HALF), (-2 * ROAD, -HALF), (-HALF, -HALF), (-HALF, HALF))
    ground((ramp(0.0), 0.0), (-2 * ROAD, 0.0), (-2 * ROAD, HALF), (-ROAD, HALF))

    def side(x, y, z): return x, y, z, z / 7.5, y / 7.5
    low = angles(0)
    for a, b in zip(low, low[1:]):
        road.add((*point(a, True), 1.0, a / 22.5), (*point(a, False), 0.0, a / 22.5), (*point(b, False), 0.0, b / 22.5), (*point(b, True), 1.0, b / 22.5))
        za, zb = point(a, True)[2], point(b, True)[2]
        wall.add(side(-2 * ROAD, 0.0, za), side(-2 * ROAD, 0.0, zb), side(*point(b, False)), side(*point(a, False)))
        wall.add(side(ramp(zb), 0.0, zb), side(ramp(za), 0.0, za), side(*point(a, True)), side(*point(b, True)))
    left, right = point(low[-1], False), point(low[-1], True)
    z = left[2]
    wall.add(side(-2 * ROAD, 0.0, z), side(-2 * ROAD, 0.0, 0.0), side(left[0], LEVEL, 0.0), side(*left))
    wall.add(side(ramp(0.0), 0.0, 0.0), side(ramp(z), 0.0, z), side(*right), side(right[0], LEVEL, 0.0))
    wall.add(*[(x, y, 0.0, x / 7.5, y / 7.5) for x, y in ((-2 * ROAD, 0.0), (ramp(0.0), 0.0), (right[0], LEVEL), (left[0], LEVEL))])
    cover.add(*[(x, LEVEL, d, x / 7.5, d / 7.5) for x, d in ((left[0], z), (left[0], 0.0), (right[0], 0.0), (right[0], z))])
    write('looping-bottom', [road, grass, wall, cover])

    for level, name in ((1, 'looping-mid'), (2, 'looping-top')):
        inside = Part('Inside', 0, SURFACE, untextured=gray)  # a grid
        for a, b in zip(angles(level), angles(level)[1:]):
            va, vb = [min(k, 180 - k) / 22.5 for k in (a, b)]
            corners = [(*point(a, True), 0.0, va), (*point(a, False), 1.0, va), (*point(b, False), 1.0, vb), (*point(b, True), 0.0, vb)]
            inside.add(*[(x, y - level * LEVEL, z, u, v) for x, y, z, u, v in corners])
        outside = inside.copy(reverse=True)
        outside.name, outside.lods = 'Outside', SOLID
        write(name, [inside, outside])


# ---------------------------------------- Pipes and corkscrews

def make_steel():
    """The old pipes and corkscrews get the grid of the loopings, with holes of the same size. Only the places in the
    picture change, not the shape, so they drive as before."""
    radius, mesh = 7.5, 2 * ROAD / 16  # the picture has 16 holes, and is as wide as a road
    turn = round(2 * math.pi * radius / mesh) / 16  # pictures around the pipe, with complete holes

    def convert(old):
        """The data of one part. The angle jumps at one side of the pipe, so the corners there are needed twice"""
        count, number_of_indices = struct.unpack('>2I', old[8:16])
        start = len(old) - 32 * count - 4 * number_of_indices
        corners = [old[start + 32 * i:start + 32 * i + 32] for i in range(count)]
        indices = struct.unpack('>%dI' % number_of_indices, old[start + 32 * count:])
        known, vertices, new_indices = {}, [], []
        for i in range(0, len(indices), 3):
            first = None
            for index in indices[i:i + 3]:
                x, y, z = [0.001 * (k - 0x7FFFFFFF) for k in struct.unpack('>3I', corners[index][:12])]
                around = math.atan2(x, y - radius) / (2 * math.pi)
                if first is None: first = around
                around -= round(around - first)
                vertex = corners[index][:24] + number(around * turn, 1 / 65536) + number(z / (2 * ROAD), 1 / 65536)
                if vertex not in known:
                    known[vertex] = len(vertices)
                    vertices.append(vertex)
                new_indices.append(known[vertex])
        return old[:8] + struct.pack('>2I', len(vertices), len(new_indices)) + old[16:start] + b''.join(vertices) + struct.pack('>%dI' % len(new_indices), *new_indices)

    for name, parts in (('pipe1', (b'Roof inside', b'Roof outside')), ('blockedpipe1', (b'Roof inside', b'Roof outside')),
                        ('corklr', (b'Screw inside', b'Screw outside'))):
        path = os.path.join(TILES, name + '.glb')
        with open(path, 'rb') as f: old = f.read()
        data, pos = old[:4], 4
        while pos < len(old):
            begin = pos + 8 + struct.unpack('>I', old[pos + 4:pos + 8])[0]
            end = begin + 4 + struct.unpack('>I', old[begin:begin + 4])[0]
            part = old[begin + 4:end]
            if old[pos + 8:begin].rstrip(b'\0') in parts: part = convert(part)
            data += old[pos:begin] + struct.pack('>I', len(part)) + part
            pos = end
        with open(path, 'wb') as f: f.write(data)


# ---------------------------------------- Shores

def make_shores():
    """Shores for imported lakes, where the shores of the track editor don't fit: two high corners that are opposite to
    each other, and narrow water with land at both sides. The land is at LEVEL, and the water 3 m below it."""
    water = b''
    with open(os.path.join(TILES, 'wateredge3.glb'), 'rb') as f: data = f.read()
    pos = 4
    while pos < len(data):
        start = pos + 8 + struct.unpack('>I', data[pos + 4:pos + 8])[0]
        end = start + 4 + struct.unpack('>I', data[start:start + 4])[0]
        if data[pos + 8:start].startswith(b'Water'): water += data[pos:end]
        pos = end

    class Water:
        polygons = True
        def data(self): return water

    textures = [GRASS, 'textures/water1.jpg scale=2', 'textures/sand1.jpg mu=0.8 roll=40']

    def point(x, z, y): return x, y, z, 0.5 + x / 60, 0.5 + z / 60
    grass = Part('Grass', 0, SURFACE)
    a, b, c, d = point(-HALF, -HALF, LEVEL), point(HALF, -HALF, 0), point(HALF, HALF, LEVEL), point(-HALF, HALF, 0)
    grass.add(a, c, b)
    grass.add(a, d, c)
    save('wateredge4', 'Water edge 4', textures, [grass, Water()])

    # The sides that go on in the next tile: 0 = north (-z), then clockwise
    bed, places = LEVEL - 6, (-HALF, -HALF / 2, HALF / 2, HALF)
    for name, text, sides in (('pond', 'Pond', ()), ('channelend', 'End of a channel', (0,)), ('channel', 'Channel', (0, 2)),
                              ('channelcorner', 'Corner of a channel', (0, 1)), ('channelsplit', 'Split of a channel', (0, 1, 2)),
                              ('channelcross', 'Crossing of channels', (0, 1, 2, 3))):
        def height(i, j):
            inside = [i in (1, 2), j in (1, 2)]
            side = 0 if j == 0 else 2 if j == 3 else 3 if i == 0 else 1
            return bed if all(inside) or (any(inside) and side in sides) else LEVEL
        grass, sand = Part('Grass', 0, SURFACE), Part('Sand', 2, SURFACE)
        for i in range(3):
            for j in range(3):
                corners = [point(places[k], places[n], height(k, n)) for k, n in ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j))]
                if all(c[1] == bed for c in corners):
                    sand.add(*corners)
                    continue
                # Triangles from the outer corner of the tile, or from any one if it is at a side
                first = {(0, 0): 0, (0, 2): 1, (2, 2): 2, (2, 0): 3}.get((i, j), 0)
                corners = corners[first:] + corners[:first]
                grass.add(*corners[:3])
                grass.add(corners[0], *corners[2:])
        save('water' + name, text, textures, [grass, sand, Water()])


# ---------------------------------------- Causeways

def read_parts(path):
    """The names and the data of all parts of a model"""
    with open(path, 'rb') as f: data = f.read()
    pos = 4
    while pos < len(data):
        start = pos + 8 + struct.unpack('>I', data[pos + 4:pos + 8])[0]
        end = start + 4 + struct.unpack('>I', data[start:start + 4])[0]
        yield data[pos + 8:start].rstrip(b'\0').decode('latin1'), data[pos:end]
        pos = end


def make_causeways():
    """A road through a lake, on a narrow dam. The ground is one tile, as deep as the water beside it, and the road is a
    second one on top of it: the normal road without its grass."""
    water = b''.join(data for name, data in read_parts(os.path.join(TILES, 'wateredge3.glb')) if name.startswith('Water'))

    class Water:
        polygons = True
        def data(self): return water

    textures = [GRASS, 'textures/water1.jpg scale=2', 'textures/bricks1.jpg scale=4']
    top, low = 10.0, LEVEL - 0.3  # half the width, and the ground below the road

    def point(x, z, y): return x, y, z, 0.5 + x / 60, 0.5 + z / 60
    for name, text, end in (('', 'Causeway', 0.0), ('end', 'End of a causeway', LEVEL)):
        grass = Part('Grass', 0, SURFACE)
        for side in (-1, 1):
            # From the road to the edge of the tile. At z = -30, "end" is as high as the land
            a, b, c, d, e, f = [point(side * x, z, y) for x, z, y in (
                (ROAD, -HALF, LEVEL), (ROAD, HALF, LEVEL), (top, HALF, LEVEL), (top, -HALF, LEVEL), (HALF, HALF, 0.0), (HALF, -HALF, end))]
            for polygon in ((a, b, c, d), (d, c, e), (d, e, f)): grass.add(*(polygon if side > 0 else polygon[::-1]))
        grass.add(point(-ROAD, HALF, low), point(ROAD, HALF, low), point(ROAD, -HALF, low), point(-ROAD, -HALF, low))
        # What one sees below a bridge that begins here. Where the causeway goes on, it is hidden in the ground.
        walls = Part('Walls', 2, VISIBLE)
        for z in (HALF,) if end else (HALF, -HALF):
            corners = [(x, y, z, x / 4, -y / 4) for x, y in ((-HALF, 0.0), (HALF, 0.0), (top, LEVEL), (-top, LEVEL))]
            walls.add(*(corners if z > 0 else corners[::-1]))
        save('watercauseway' + name, text, textures, [grass, walls, Water()])

    for name in ('roadhoriz', 'roadhoriz-dirt', 'roadhoriz-ice', 'slalom', 'jump1', 'jump1-bridge', 'jump1-solid', 'bridgehoriz1',
                 'pipe1', 'pipein1', 'blockedpipe1', 'corklr'):
        with open(os.path.join(TILES, name + '.conf')) as f: conf = f.read()
        model = conf.split('glbfile = tiles/')[1].split('.glb')[0]
        ground = b''
        if model.startswith(('jump1', 'bridgehoriz1')):
            # The road is above the ground. Without this, one could look through the gap for the road into the water
            grass = Part('Ground', 0, SURFACE)
            grass.add(*[point(x, z, 0.0) for x, z in ((-ROAD, HALF), (ROAD, HALF), (ROAD, -HALF), (-ROAD, -HALF))])
            ground = grass.data()
        with open(os.path.join(TILES, model + '-causeway.glb'), 'wb') as f:
            f.write(b'\0GLB' + b''.join(data for part, data in read_parts(os.path.join(TILES, model + '.glb')) if not part.startswith(('Gras', '+Floor'))) + ground)
        begin, rest = conf.split('text = ', 1)
        text, rest = rest.split('\n', 1)
        with open(os.path.join(TILES, name + '-causeway.conf'), 'w') as f:
            f.write('# Tile meta-data file; made by tools/maketiles.py\n\n[description]\n\ntext = %s, for a causeway\n%s' %
                    (text, rest.replace(model + '.glb', model + '-causeway.glb')))


# ---------------------------------------- Deep water

def make_lake_bottoms():
    """The sand at the bottom of deep water gets less light, and looks green. Bright sand made the middle of a lake look
    less deep than its shore."""
    for name in ('water1', 'wateredge2'):
        path = os.path.join(TILES, name + '.glb')
        with open(path, 'rb') as f: data = bytearray(f.read())
        # The material: color, opacity, color from far away
        place = data.find(b'\xff\xc1\xa8\x87', data.find(b'Bottom\0')) - 3
        if place < 0: raise ValueError(name)
        data[place:place + 3] = bytes((90, 148, 140))
        with open(path, 'wb') as f: f.write(data)


# ---------------------------------------- Joints

def change_corners(name, change, triangles=None):
    """Moves corners of an old model, or their places in the picture. change(part, x, z, u, v) returns the new x, z, u and v.
    triangles are new corners for the triangles of some parts."""
    path = os.path.join(TILES, name + '.glb')
    with open(path, 'rb') as f: data = bytearray(f.read())
    pos = 4
    while pos < len(data):
        kind, length = struct.unpack('>2I', data[pos:pos + 8])
        part = bytes(data[pos + 8:pos + 8 + length]).rstrip(b'\0').decode()
        start = pos + 8 + length
        end = start + 4 + struct.unpack('>I', data[start:start + 4])[0]
        count, number_of_indices = struct.unpack('>2I', data[start + 8:start + 16] if kind == 0 else data[start + 12:start + 20])
        corners = end - 4 * number_of_indices - 32 * count
        for i in range(corners, corners + 32 * count, 32):
            old = [(k - 0x7FFFFFFF) * s for k, s in zip(struct.unpack('>8I', data[i:i + 32]), [0.001] * 3 + [1.0] * 3 + [1 / 65536] * 2)]
            new = change(part, old[0], old[2], old[6], old[7])
            # Only what changes, so that nothing is rounded again and again
            for k, before, after, unit in zip((0, 2, 6, 7), (old[0], old[2], old[6], old[7]), new, (0.001, 0.001, 1 / 65536, 1 / 65536)):
                if abs(after - before) > 1.5 * unit: data[i + 4 * k:i + 4 * k + 4] = number(after, unit)
        if triangles and part in triangles:
            assert len(triangles[part]) == number_of_indices
            data[end - 4 * number_of_indices:end] = struct.pack('>%dI' % number_of_indices, *triangles[part])
        pos = end
    with open(path, 'wb') as f: f.write(data)


def make_joints():
    """The edges and lines of some old roads didn't meet exactly at the edge of the tile"""
    def near(a, b, distance=0.2): return abs(a - b) < distance

    # Left-right corners: the same place for the edge of the road in all three, and the middle of the picture in the middle
    edge = 19.4  # so the road is exactly as wide as the others
    def left_right(part, x, z, u, v):
        if near(abs(x), 30, 0.01) and near(abs(z), edge): z = math.copysign(edge, z)
        elif near(abs(z), 30, 0.01) and near(abs(x), edge): x = math.copysign(edge, x)
        if part == 'Road' and near(u, 0.49, 0.015): u = 0.5
        return x, z, u, v
    for name in ('inleft', 'inright', 'mid'): change_corners('leftrightcorner_' + name, left_right)

    # Wide corners of a bridge: the lines in the middle go on in the next tile. They are as long as before.
    def bridge_in(part, x, z, u, v):
        if part.startswith('Road') and near(abs(x), 30, 0.01) and near(z, 30, 0.01): v = 5.5
        return x, z, u, v
    for name in ('inleft', 'inright'): change_corners('bridgeroadcorner2x2_' + name, bridge_in)
    places = {(10.59, -30.0): -1.0, (13.03, -26.37): -0.53, (19.04, -19.04): 0.5, (26.37, -13.02): 1.53, (30.0, -10.58): 2.0, (30.0, -30.0): 0.5}
    def bridge_mid(part, x, z, u, v):
        if part.startswith('Road'):
            for (px, pz), place in places.items():
                if near(x, px, 0.02) and near(z, pz, 0.02): v = place
        return x, z, u, v
    change_corners('bridgeroadcorner2x2_mid', bridge_mid)

    # The begin of a double road: as wide as the double road, and as the single one
    def double_road(part, x, z, u, v):
        for wrong, right in ((18.613, 18.75), (7.443, ROAD)):
            if near(abs(x), wrong, 0.02): x = math.copysign(right, x)
        return x, z, u, v
    change_corners('hroade', double_road)

    # Wide corners: one corner of the grass had a wrong place in its picture. In the middle, a triangle along the edge
    # of the road had all its corners at the edge of the picture, so there was a stripe.
    def wide(part, x, z, u, v):
        if part == 'Gras binnen' and abs(v) > 100: u, v = 0.5 + x / 60, 0.5 + z / 60
        return x, z, u, v
    for ending in ('', '-reflect'):
        for name in ('inleft', 'inright'): change_corners('corner2x2_%s%s' % (name, ending), wide)
        change_corners('corner2x2_mid' + ending, wide, {'Weg': (3, 0, 1, 3, 1, 2)})


if __name__ == '__main__':
    make_steel()
    make_tunnels()
    make_dividers()
    make_spirals()
    make_banked()
    make_loopings()
    make_ramps()
    make_splits()
    make_sharp_splits()
    make_cactuses()
    make_gas_station()
    make_parked_cars()
    make_shores()
    make_lake_bottoms()
    make_joints()
    make_bridge_insides()
    make_causeways()
