#!/usr/bin/env python3
"""Creates the models of the cars that are made for this game: blitzgt, monster and dunefox.

Run it from the main directory. The models are made of simple shapes: smooth
bodies between cross-sections, boxes, tubes and wheels. x = right, y = up,
-z = forward; all sizes are in meters.
"""
import math
import os
import struct

PAINT = (255, 255, 255, 0)  # replaced by the color that the player has chosen
BLACK = (14, 14, 16, 255)
RUBBER = (26, 26, 28, 255)
DARK = (48, 50, 54, 255)
METAL = (150, 154, 160, 255)
GLASS = (8, 12, 18, 215)
WHITE = (255, 255, 250, 255)
RED = (190, 8, 8, 255)
ORANGE = (255, 120, 20, 255)
CYAN = (90, 220, 255, 255)

def sub(a, b): return [a[i]-b[i] for i in range(3)]
def cross(a, b): return [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]]
def norm(a):
    l = math.sqrt(sum(x*x for x in a))
    return [x/l for x in a] if l > 1e-9 else [0, 1, 0]


class Model:
    def __init__(self):
        self.parts = {}  # (name, color, reflectance, emissivity, lod) -> (vertices, indices)

    def mesh(self, name, color, triangles, reflect=0, emit=0, crease=35.0, lod=15):
        """triangles: lists of three points, counter-clockwise from the outside. Edges
        that are sharper than crease (degrees) stay sharp."""
        vertices, indices = self.parts.setdefault((name, color, reflect, emit, lod), ([], []))
        faces = []
        around = {}
        key = lambda p: tuple(round(x*2000) for x in p)
        for t in triangles:
            n = cross(sub(t[1], t[0]), sub(t[2], t[0]))
            if sum(x*x for x in n) < 1e-12: continue
            faces.append((t, n, norm(n)))
            for p in t: around.setdefault(key(p), []).append((n, norm(n)))
        limit = math.cos(math.radians(crease))
        known = {}
        for t, n, unit in faces:
            for p in t:
                total = [0, 0, 0]
                for other, otherunit in around[key(p)]:  # larger faces count more
                    if sum(unit[i]*otherunit[i] for i in range(3)) > limit:
                        total = [total[i]+other[i] for i in range(3)]
                total = norm(total)
                k = key(p) + tuple(round(x*200) for x in total)
                if k not in known:
                    known[k] = len(vertices)
                    vertices.append((p, total))
                indices.append(known[k])

    def quads(self, name, color, quads, **options):
        self.mesh(name, color, [t for a, b, c, d in quads for t in ((a, b, c), (a, c, d))], **options)

    def box(self, name, color, x, y, z, **options):
        """x, y, z: (from, to)"""
        p = [[x[i & 1], y[i >> 1 & 1], z[i >> 2 & 1]] for i in range(8)]
        self.quads(name, color, [[p[i] for i in q] for q in (
            (0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5))], **options)

    def loft(self, name, color, sections, caps=True, **options):
        """sections: from the front to the back, each a list of points around it"""
        quads = []
        for a, b in zip(sections, sections[1:]):
            for i in range(len(a)):
                j = (i+1) % len(a)
                quads.append((a[i], b[i], b[j], a[j]))
        triangles = [t for a, b, c, d in quads for t in ((a, b, c), (a, c, d))]
        if caps:
            for s, flip in ((sections[0], False), (sections[-1], True)):
                center = [sum(p[k] for p in s)/len(s) for k in range(3)]
                for i in range(len(s)):
                    a, b = s[i], s[(i+1) % len(s)]
                    triangles.append((center, b, a) if flip else (center, a, b))
        volume = sum(sum(a*b for a, b in zip(t[0], cross(t[1], t[2]))) for t in triangles)
        if volume < 0: triangles = [t[::-1] for t in triangles]  # the front can be at both ends
        self.mesh(name, color, triangles, **options)

    def tube(self, name, color, a, b, radius, sides=8, **options):
        d = norm(sub(b, a))
        u = norm(cross(d, [0, 1, 0] if abs(d[1]) < 0.9 else [1, 0, 0]))
        v = cross(d, u)
        ring = lambda p: [[p[k] + radius*(math.cos(w)*u[k] + math.sin(w)*v[k]) for k in range(3)]
                          for w in (2*math.pi*i/sides for i in range(sides))]
        r1, r2 = ring(a), ring(b)
        triangles = []
        for i in range(sides):
            j = (i+1) % sides
            triangles += [(r1[i], r1[j], r2[j]), (r1[i], r2[j], r2[i]), (a, r1[j], r1[i]), (b, r2[i], r2[j])]
        self.mesh(name, color, triangles, **options)

    def disc(self, name, color, center, radius, side, sides=24, start=0.0, end=2*math.pi, **options):
        """A part of a circle that faces to the side (1 = right, -1 = left)"""
        points = [[center[0], center[1] + radius*math.sin(w), center[2] - side*radius*math.cos(w)]
                  for w in (start + (end-start)*i/sides for i in range(sides+1))]
        self.mesh(name, color, [(center, points[i], points[i+1]) for i in range(sides)], **options)

    def planes(self, triangles, inside):
        """Together, the planes through these triangles are the shape for collisions"""
        for i, t in enumerate(triangles):
            n = cross(sub(t[1], t[0]), sub(t[2], t[0]))
            if sum(a*b for a, b in zip(n, sub(inside, t[0]))) > 0: t = t[::-1]
            self.mesh('Collision plane %d' % i, (0, 0, 255, 126), [t], lod=16)

    def hull(self, x, y, front, back, slope):
        """Collision planes: a box with a sloping front"""
        self.planes([
            ([x, y[0], front], [x, y[1], back], [x, y[0], back])[::-1],
            ([-x, y[0], front], [-x, y[0], back], [-x, y[1], back])[::1],
            ([-x, y[1], front+slope], [-x, y[1], back], [x, y[1], back]),
            ([-x, y[0], front], [x, y[0], back], [-x, y[0], back])[::1],
            ([-x, y[0], back], [x, y[0], back], [x, y[1], back]),
            ([-x, y[0], front], [-x, 0.5*(y[0]+y[1]), front], [x, y[0], front]),
            ([-x, 0.5*(y[0]+y[1]), front], [-x, y[1], front+slope], [x, 0.5*(y[0]+y[1]), front])],
            [0, 0.5*(y[0]+y[1]), 0.5*(front+back)])

    def save(self, filename):
        os.makedirs(os.path.dirname(filename), exist_ok=True)
        with open(filename, 'wb') as f:
            f.write(b'\0GLB')
            # transparent parts are drawn after everything else
            order = sorted(self.parts.items(), key=lambda p: 0 < p[0][1][3] < 255 and p[0][4] == 15)
            for (name, color, reflect, emit, lod), (vertices, indices) in order:
                if not indices: continue
                n = name.encode() + b'\0'
                n += b'\0' * (-len(n) % 4)
                material = bytes(color) + bytes(color[:3]) + b'\xff' + bytes((lod, reflect, emit, 0)) + b'\0'*4
                data = struct.pack('>4I', 28, len(material), len(vertices), len(indices))
                offset = 0x7fffffff
                data += struct.pack('>7I', 0, *[offset]*6) + material
                for p, normal in vertices:
                    data += struct.pack('>8I', *[round(x*1000) + offset for x in p],
                        *[round(x*128*65536) + offset for x in normal], offset, offset)
                data += struct.pack('>%dI' % len(indices), *indices)
                f.write(struct.pack('>2I', 1, len(n)) + n + struct.pack('>I', len(data)) + data)


def wheel(filename, radius, width, rim, spokes, tread=0, rimcolor=METAL):
    """The outside is at the left (-x), like in the other cars"""
    m = Model()
    w, n = 0.5*width, 32
    ring = lambda x, r: [[x, r*math.sin(a), r*math.cos(a)] for a in (2*math.pi*i/n for i in range(n))]
    def turned(color, name, profile, **options):
        rings = [ring(x, r) for x, r in profile]
        quads = []
        for a, b in zip(rings, rings[1:]):
            for i in range(n):
                j = (i+1) % n
                quads.append((a[i], b[i], b[j], a[j]))
        m.quads(name, color, quads, **options)
    turned(RUBBER, 'Tire', [(-w, rim), (-w, 0.86*radius), (-0.8*w, radius), (0.8*w, radius), (w, 0.86*radius), (w, rim)])
    turned(rimcolor, 'Rim', [(-0.62*w, 0.86*rim), (-1.02*w, rim), (-0.98*w, 1.04*rim)], reflect=120)
    m.disc('Hub', BLACK, [-0.55*w, 0, 0], 0.98*rim, -1)
    m.disc('Hub', BLACK, [0.55*w, 0, 0], 1.0*rim, 1)
    for i in range(spokes):
        a = 2*math.pi*i/spokes
        d, side = [0, math.sin(a), math.cos(a)], [0, math.cos(a), -math.sin(a)]
        p = lambda r, s, x: [x, d[1]*r + side[1]*s, d[2]*r + side[2]*s]
        r0, r1, s0, s1 = 0.08*rim, 0.97*rim, 0.13*rim, 0.075*rim
        x0, x1 = -0.98*w, -0.90*w
        top = (p(r0, -s0, x0), p(r1, -s1, x1), p(r1, s1, x1), p(r0, s0, x0))
        low = [[-0.5*w, q[1], q[2]] for q in top]
        quads = [top[::-1]] + [(low[k], top[k], top[(k+1) % 4], low[(k+1) % 4])[::-1] for k in range(4)]
        m.quads('Spokes', rimcolor, quads, reflect=120)
    m.tube('Cap', DARK, [-0.5*w, 0, 0], [-1.04*w, 0, 0], 0.17*rim, 12)
    for i in range(tread):  # blocks of an off-road tire
        a = 2*math.pi*i/tread
        for x in (-0.95*w, 0.05*w):
            r = lambda angle, radial: [0, radial*math.sin(angle), radial*math.cos(angle)]
            da, shift = 0.55*math.pi/tread, (0 if x < 0 else math.pi/tread)
            corners = [[(xx,) + tuple(r(a+shift+s*da, rr)[1:]) for s in (-1, 1)] for rr in (0.98*radius, 1.06*radius)
                       for xx in (x, x+0.9*w)]
            (a0, a1), (b0, b1), (c0, c1), (d0, d1) = [[list(q) for q in c] for c in corners]
            m.quads('Tread', RUBBER, [(c0, d0, d1, c1)[::-1], (a0, b0, d0, c0)[::-1], (a1, c1, d1, b1)[::-1],
                                      (a0, c0, c1, a1)[::-1], (b0, b1, d1, d0)[::-1]])
    outer = radius * (1.06 if tread else 1.0)
    m.planes([([w, -outer, 0], [w, outer, -0.3*radius], [w, outer, 0.3*radius]),
              ([-w, -outer, 0], [-w, outer, 0.3*radius], [-w, outer, -0.3*radius])], [0, 0, 0])
    m.save(filename)


def section(z, half, low, high, corner=0.5, narrow=1.0, points=5):
    """A cross-section with rounded upper corners. half: width / 2; narrow: at the top"""
    height = high - low
    r = corner * min(half, height)
    right = [[0.9*half, low, z], [half, low + 0.25*height, z]]
    top = narrow * half
    for i in range(points):
        a = 0.5*math.pi*i/(points-1)
        right.append([top - r + r*math.cos(a), high - r + r*math.sin(a), z])
    return right + [[-x, y, z] for x, y, z in reversed(right)]


def arches(m, wheels, half, radius):
    """Dark openings around the wheels, a bit outside of the body. wheels: (y, z, width at that place)"""
    for y, z, x in wheels:
        for side in (-1, 1):
            m.disc('Arch', BLACK, [side*(x+0.004), y, z], radius, side, 20, -0.25, math.pi+0.25)


def blitzgt():
    """A low electric sports car"""
    m = Model()
    body = []
    #         z     half   low   high  corner narrow
    for s in ((-2.22, 0.62, 0.10, 0.36, 0.5, 0.95), (-2.10, 0.84, 0.05, 0.42, 0.5, 0.95), (-1.75, 0.95, 0.03, 0.53, 0.45, 0.94),
              (-1.30, 0.98, 0.03, 0.62, 0.40, 0.92), (-0.75, 0.97, 0.03, 0.66, 0.35, 0.90), (0.00, 0.95, 0.03, 0.69, 0.35, 0.92),
              (0.60, 0.98, 0.03, 0.73, 0.35, 0.93), (1.20, 1.01, 0.03, 0.77, 0.35, 0.92), (1.75, 0.99, 0.06, 0.77, 0.35, 0.90),
              (2.05, 0.93, 0.14, 0.73, 0.35, 0.90), (2.14, 0.88, 0.22, 0.69, 0.35, 0.90)):
        body.append(section(*s))
    m.loft('Body', PAINT, body, reflect=70, crease=50)
    cabin = []
    for s in ((-0.98, 0.60, 0.58, 0.63, 0.5, 0.95), (-0.55, 0.74, 0.60, 0.88, 0.45, 0.78), (-0.10, 0.77, 0.60, 1.06, 0.45, 0.72),
              (0.35, 0.77, 0.62, 1.10, 0.45, 0.70), (0.85, 0.74, 0.64, 1.03, 0.45, 0.70), (1.40, 0.66, 0.68, 0.89, 0.5, 0.75),
              (1.80, 0.55, 0.70, 0.78, 0.5, 0.85)):
        cabin.append(section(*s))
    m.loft('Windows', GLASS[:3] + (255,), cabin, reflect=110, crease=60)
    # a painted line over the roof
    roof = [[[x*sx, y+0.012, z] for sx, x in ((1, 0.20), (-1, 0.20))] for z, y in
            ((-0.98, 0.63), (-0.55, 0.88), (-0.10, 1.06), (0.35, 1.10), (0.85, 1.03), (1.40, 0.89), (1.80, 0.78))]
    m.quads('Roof', PAINT, [(a[0], a[1], b[1], b[0]) for a, b in zip(roof, roof[1:])], reflect=70)
    for side in (-1, 1):
        s = lambda a, b: (min(side*a, side*b), max(side*a, side*b))
        m.box('Headlights', WHITE, s(0.45, 0.76), (0.385, 0.415), (-2.14, -1.98), emit=255)
        m.box('Sill', BLACK, s(0.90, 1.00), (0.00, 0.09), (-0.85, 0.85))
        m.box('Mirror', BLACK, s(0.86, 1.04), (0.80, 0.90), (-0.52, -0.42))
        m.box('Mirror arm', BLACK, s(0.72, 0.90), (0.78, 0.82), (-0.49, -0.45))
        m.box('Wing support', BLACK, s(0.55, 0.60), (0.72, 1.00), (1.86, 2.02))
        m.box('Air intake', BLACK, s(0.30, 0.72), (0.12, 0.26), (-2.19, -2.02))
    m.box('Rear light', RED, (-0.78, 0.78), (0.60, 0.635), (2.05, 2.155), emit=200)
    m.box('Light line', CYAN, (-0.40, 0.40), (0.30, 0.315), (-2.235, -2.10), emit=255)
    m.box('Diffuser', BLACK, (-0.78, 0.78), (0.08, 0.26), (2.00, 2.17))
    m.box('Splitter', BLACK, (-0.84, 0.84), (0.01, 0.05), (-2.28, -1.70))
    m.loft('Wing', BLACK, [[[x, y+dy, z] for x, dy in ((0.95, 0), (0.95, h), (-0.95, h), (-0.95, 0))]
                          for z, y, h in ((1.80, 1.00, 0.02), (1.90, 1.00, 0.05), (2.12, 1.04, 0.02))])
    arches(m, [(0.02, -1.36, 0.975), (0.02, 1.30, 1.005)], 1.0, 0.40)
    m.hull(1.0, (-0.05, 1.10), -2.25, 2.16, 1.6)
    m.save('data/cars/blitzgt/body.glb')
    wheel('data/cars/blitzgt/wheel.glb', 0.35, 0.29, 0.26, 7, rimcolor=(70, 74, 80, 255))


def monster():
    """A pick-up truck on huge wheels"""
    m = Model()
    y0 = 0.62  # the body is high above the frame
    hood = [section(z, h, y0+l, y0+t, c, 0.96) for z, h, l, t, c in (
        (-2.35, 0.90, 0.10, 0.60, 0.25), (-2.25, 0.98, 0.02, 0.70, 0.25), (-1.30, 1.00, 0.00, 0.80, 0.22), (-0.85, 1.00, 0.00, 0.84, 0.2))]
    m.loft('Hood', PAINT, hood, reflect=50)
    m.loft('Doors', PAINT, [section(z, 1.0, y0, y0+0.84, 0.12, 0.98) for z in (-0.85, 0.75)], reflect=50)
    cab = [section(z, h, y0+0.82, y0+t, 0.35, n) for z, h, t, n in (
        (-0.90, 0.92, 0.86, 0.95), (-0.40, 0.92, 1.42, 0.86), (0.55, 0.92, 1.44, 0.86), (0.74, 0.92, 0.95, 0.92))]
    m.loft('Windows', GLASS[:3] + (255,), cab, reflect=90)
    m.loft('Roof', PAINT, [section(z, 0.80, y0+1.38, y0+t, 0.6, 0.97) for z, t in ((-0.45, 1.43), (-0.30, 1.50), (0.45, 1.51), (0.62, 1.44))], reflect=50)
    # the bed
    for side in (-1, 1):
        s = lambda a, b: (min(side*a, side*b), max(side*a, side*b))
        m.box('Bed', PAINT, s(0.88, 1.0), (y0, y0+0.80), (0.75, 2.40), reflect=50)
        m.box('Fender', DARK, s(1.0, 1.10), (y0+0.40, y0+0.48), (-1.95, -0.95))
        m.box('Fender', DARK, s(1.0, 1.10), (y0+0.40, y0+0.48), (1.05, 2.05))
        m.box('Headlights', WHITE, s(0.55, 0.82), (y0+0.34, y0+0.54), (-2.38, -2.24), emit=255)
        m.box('Direction lights', ORANGE, s(0.84, 0.92), (y0+0.34, y0+0.54), (-2.33, -2.20), emit=120)
        m.box('Rear lights', RED, s(0.86, 1.0), (y0+0.35, y0+0.62), (2.38, 2.43), emit=160)
        m.box('Frame', DARK, s(0.36, 0.46), (0.22, 0.38), (-2.10, 2.20))
        m.tube('Roll bar', METAL, [side*0.80, y0+0.75, 0.98], [side*0.72, y0+1.62, 0.98], 0.045, reflect=130)
        m.tube('Roll bar', METAL, [side*0.72, y0+1.58, 0.98], [side*0.80, y0+0.70, 2.00], 0.04, reflect=130)
        m.tube('Exhaust', METAL, [side*0.86, y0+0.30, 0.86], [side*0.86, y0+1.75, 0.86], 0.055, reflect=160)
        for z in (-1.45, 1.55):
            m.tube('Springs', ORANGE, [side*0.62, -0.10, z-0.16], [side*0.62, y0+0.10, z-0.16], 0.06)
            m.tube('Springs', ORANGE, [side*0.62, -0.10, z+0.16], [side*0.62, y0+0.10, z+0.16], 0.06)
        for x in (0.25, 0.55):
            m.tube('Lamps', DARK, [side*x, y0+1.68, 0.92], [side*x, y0+1.68, 1.02], 0.10, 14)
            m.tube('Lamp glass', WHITE, [side*x, y0+1.68, 0.90], [side*x, y0+1.68, 0.93], 0.085, 14, emit=255)
    m.tube('Roll bar', METAL, [-0.73, y0+1.60, 0.98], [0.73, y0+1.60, 0.98], 0.045, reflect=130)
    m.box('Bed floor', DARK, (-0.9, 0.9), (y0+0.05, y0+0.12), (0.75, 2.40))
    m.box('Tailgate', PAINT, (-0.95, 0.95), (y0+0.05, y0+0.78), (2.32, 2.40), reflect=50)
    m.box('Grill', BLACK, (-0.50, 0.50), (y0+0.20, y0+0.56), (-2.39, -2.30))
    for i in range(3):
        m.box('Grill bars', METAL, (-0.50, 0.50), (y0+0.25+0.11*i, y0+0.28+0.11*i), (-2.41, -2.36), reflect=150)
    m.box('Bumper', METAL, (-1.02, 1.02), (y0+0.00, y0+0.16), (-2.52, -2.30), reflect=140)
    m.box('Bumper', METAL, (-1.02, 1.02), (y0+0.00, y0+0.14), (2.38, 2.54), reflect=140)
    for z in (-1.45, 1.55):
        m.tube('Axles', DARK, [-1.05, -0.12, z], [1.05, -0.12, z], 0.09, 10)
        m.tube('Axles', DARK, [-0.18, -0.12, z], [0.18, -0.12, z], 0.22, 12)
    m.tube('Drive shaft', METAL, [0, -0.08, -1.4], [0, 0.0, 1.5], 0.05)
    m.hull(1.10, (0.10, 2.15), -2.50, 2.54, 1.5)
    m.save('data/cars/monster/body.glb')
    wheel('data/cars/monster/wheel.glb', 0.72, 0.62, 0.36, 6, tread=18, rimcolor=(200, 200, 205, 255))


def dunefox():
    """A buggy with a frame of tubes"""
    m = Model()
    m.loft('Nose', PAINT, [section(z, h, l, t, 0.4, 0.85) for z, h, l, t in (
        (-1.70, 0.22, 0.06, 0.20), (-1.55, 0.34, 0.02, 0.30), (-1.10, 0.44, 0.00, 0.46), (-0.60, 0.52, 0.00, 0.58))], reflect=50)
    for side in (-1, 1):
        s = lambda a, b: (min(side*a, side*b), max(side*a, side*b))
        m.loft('Side', PAINT, [[[side*0.0 + p[0] + side*0.62, p[1], p[2]] for p in section(z, 0.12, 0.02, t, 0.5, 0.9)]
                              for z, t in ((-0.62, 0.30), (-0.45, 0.40), (0.55, 0.42), (0.80, 0.34))], reflect=50)
        bar = lambda a, b, r=0.030: m.tube('Frame', BLACK, [side*a[0], a[1], a[2]], [side*b[0], b[1], b[2]], r)
        bar((0.52, 0.52, -0.62), (0.46, 1.10, -0.02))
        bar((0.46, 1.10, -0.02), (0.46, 1.12, 0.62))
        bar((0.46, 1.12, 0.62), (0.58, 0.10, 0.72))
        bar((0.46, 1.12, 0.62), (0.34, 0.45, 1.62))
        bar((0.62, 0.40, 0.72), (0.34, 0.45, 1.62))
        bar((0.34, 0.45, 1.62), (0.34, 0.05, 1.50))
        bar((0.58, 0.06, 0.72), (0.34, 0.05, 1.50))
        bar((0.40, 0.10, -1.35), (0.72, 0.02, -1.30))
        bar((0.40, 0.24, -1.10), (0.70, 0.04, -1.26), 0.022)
        bar((0.36, 0.12, 1.15), (0.74, 0.02, 1.15), 0.035)
        m.tube('Springs', ORANGE, [side*0.38, 0.52, -1.15], [side*0.62, 0.06, -1.28], 0.045)
        m.tube('Springs', ORANGE, [side*0.40, 0.75, 1.15], [side*0.64, 0.06, 1.15], 0.05)
        m.tube('Headlights', WHITE, [side*0.27, 0.42, -1.30], [side*0.27, 0.42, -1.20], 0.085, 14, emit=255)
        m.tube('Lamps', DARK, [side*0.27, 0.42, -1.21], [side*0.27, 0.42, -1.10], 0.095, 14)
        m.tube('Lamps', DARK, [side*0.25, 1.20, -0.02], [side*0.25, 1.20, 0.08], 0.085, 14)
        m.tube('Headlights', WHITE, [side*0.25, 1.20, -0.05], [side*0.25, 1.20, -0.01], 0.075, 14, emit=255)
        m.box('Rear lights', RED, s(0.28, 0.40), (0.42, 0.50), (1.63, 1.67), emit=160)
        m.tube('Exhaust', METAL, [side*0.16, 0.30, 1.40], [side*0.16, 0.62, 1.80], 0.045, 10, reflect=150)
        m.box('Seats', DARK, s(0.08, 0.44), (0.06, 0.20), (-0.10, 0.42))
        m.box('Seats', DARK, s(0.08, 0.44), (0.18, 0.84), (0.36, 0.50))
    for a, b in (((-0.46, 1.10, -0.02), (0.46, 1.10, -0.02)), ((-0.46, 1.12, 0.62), (0.46, 1.12, 0.62)),
                 ((-0.46, 1.12, 0.62), (0.46, 1.10, -0.02)), ((-0.34, 0.45, 1.62), (0.34, 0.45, 1.62)),
                 ((-0.52, 0.55, -0.62), (0.52, 0.55, -0.62)), ((-0.58, 0.10, 0.72), (0.58, 0.10, 0.72))):
        m.tube('Frame', BLACK, list(a), list(b), 0.030)
    m.box('Floor', DARK, (-0.60, 0.60), (0.00, 0.05), (-0.70, 1.45))
    m.box('Engine', METAL, (-0.24, 0.24), (0.06, 0.48), (0.80, 1.42), reflect=60)
    m.box('Engine', DARK, (-0.18, 0.18), (0.48, 0.60), (0.88, 1.32))
    m.loft('Roof', PAINT, [[[x, y+dy, z] for x, dy in ((0.44, 0), (0.44, 0.03), (-0.44, 0.03), (-0.44, 0))]
                          for z, y in ((-0.02, 1.125), (0.30, 1.16), (0.62, 1.145))], reflect=50)
    m.box('Bumper', BLACK, (-0.36, 0.36), (0.08, 0.13), (-1.82, -1.74))
    m.tube('Steering', BLACK, [-0.27, 0.62, -0.28], [-0.27, 0.66, -0.24], 0.15, 14)
    m.hull(0.80, (-0.05, 1.20), -1.82, 1.80, 1.5)
    m.save('data/cars/dunefox/body.glb')
    wheel('data/cars/dunefox/frontwheel.glb', 0.34, 0.22, 0.19, 5, tread=16, rimcolor=(225, 190, 60, 255))
    wheel('data/cars/dunefox/rearwheel.glb', 0.38, 0.32, 0.20, 5, tread=16, rimcolor=(225, 190, 60, 255))


if __name__ == '__main__':
    blitzgt()
    monster()
    dunefox()
