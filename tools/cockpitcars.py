"""The cockpits of the older sports cars and classic cars; see makecockpits.py"""
import math

import numpy as np

from cockpitparts import (CHROME, Parts, gear_pattern, mark_on_top, metal, pixel_text, rim, smooth, spokes, wheel_layer, wheel_shadow, with_mark)

CHROME3 = ((52, 54, 60, 255), (176, 182, 192, 255), (244, 247, 252, 255))
BLACK3 = ((4, 4, 5, 255), (38, 39, 42, 255), (74, 76, 80, 255))
CREAM = (238, 230, 200, 255)
WHITE = (240, 240, 235, 255)


def bump(x, center, width): return np.exp(-((x - center) / width) ** 2)


def front(c, top, mask=1.0, width=0.012, base=0.55, extra=0.0):
    """What is seen of the body in front of the windscreen, with a light along its upper edge"""
    t = top - c.y
    m = c.below(top) * mask
    c.paint_body(base + (1.0 - base) * np.exp(-((t - 0.006) / width) ** 2) + extra, m)
    if not c.retro:
        c.paint(255.0, 0.42 * np.exp(-((t - 0.006) / 0.0035) ** 2) * m)


def pad(c, edge, tone, lower=None, fold=0.045, shine=0.45, mask=1.0, low=0.50):
    """A board with a soft upper edge, and a fold below it"""
    t = edge - c.y
    light = 0.62 + shine * np.exp(-((t - 0.007) / 0.008) ** 2) - 2.2 * np.clip(t - 0.012, 0.0, 0.2)
    under = low - 1.6 * np.clip(t - fold, 0.0, 0.2)
    c.paint(5.0, c.below(edge + 0.0026) * mask)
    c.paint(c.steps(np.clip(light, 0.1, 1.2), 9)[..., None] * np.array(tone, float) + c.grain[..., None], c.below(edge) * mask)
    c.paint(c.steps(np.clip(under, 0.12, 1.1), 9)[..., None] * np.array(lower or tone, float) + c.grain[..., None], c.below(edge - fold) * mask)
    c.paint(7.0, c.near(t - fold, max(0.0011, 0.5 * c.pixel)) * mask)


def wood(c, mask, tone=(150.0, 82.0, 38.0), seed=4):
    rng = np.random.default_rng(seed)
    x, y = c.x, c.y
    bend = sum(s * np.sin(x * f + y * f * 2.1 + rng.uniform(0.0, 6.0)) for f, s in ((5.3, 1.0), (13.1, 0.45), (31.0, 0.2)))
    light = 0.80 + 0.13 * np.sin(260.0 * y + 5.0 * bend + 2.5 * np.sin(3.1 * x)) + 0.02 * np.sin(260.0 * x + 9.0 * bend)
    c.paint(np.clip(np.round(6.0 * light) / 6.0 if c.retro else light, 0.0, 1.1)[..., None] * np.array(tone), mask)


def arch(c, half, height, low=0.06, power=2.8):
    """The distance from a hood over the meters, in parts of its size"""
    return (np.abs(c.x / half) ** power + (np.maximum(c.y - low, 0.0) / (height - low)) ** power) ** (1.0 / power)


def within(c, shape, size): return np.clip((1.0 - shape) * size / c.pixel + 0.5, 0.0, 1.0)


def hood(c, half, height, tone, inside=(13, 13, 14), rim_size=0.016, low=0.06, power=2.8, stitch=None):
    a = arch(c, half, height, low, power)
    size = height - low
    c.paint(4.0, within(c, arch(c, half + 0.003, height + 0.003, low, power), size))
    light = np.clip(1.25 - 5.5 * np.abs((1.0 - a) * size - 0.005) / rim_size * 0.18, 0.45, 1.3)
    c.paint(c.steps(light, 8)[..., None] * np.array(tone, float) + c.grain[..., None], within(c, a, size))
    b = arch(c, half - rim_size, height - rim_size, low, power)
    if stitch and not c.retro:
        m = arch(c, half - 0.5 * rim_size, height - 0.5 * rim_size, low, power)
        c.paint(stitch, (np.abs(m - 1.0) * size < 0.0008) * (np.arctan2(c.y - low, c.x) * 75.0 % 1.0 < 0.6))
    c.paint(inside, within(c, b, size))
    return b


def dial(b, x, y, r, maximum, step, minor, label='', numbers=(), face=(12, 12, 13, 255), ink=WHITE, digits=None, ring=BLACK3, red=None, an=130, needle=None, center=None, scale=1.0, clock=False):
    """A meter. needle: where it always stands, from 0 to 1, for the ones that the game doesn't move"""
    digits = digits or ink

    def point(part, v):
        a = math.radians(30.0 * v if clock else -an + 2.0 * an * v / maximum)
        return x + part * r * math.sin(a), y + part * r * math.cos(a)
    thick = max(0.07 * r, 0.0024)
    b.disc(x + 0.001, y - 0.0016, r + 1.5 * thick, (3, 3, 4, 255))
    b.disc(x, y, r + 1.2 * thick, ring[0])
    b.disc(x, y, r + 0.9 * thick, ring[1])
    if not b.retro:
        b.disc(x - 0.0007, y + 0.0009, r + 0.45 * thick, ring[2])
    b.disc(x, y, r, tuple(int(0.45 * v) for v in face[:3]) + (255,))
    b.disc(x, y, 0.97 * r, face)
    if center:
        b.disc(x, y, 0.50 * r, center)
    if red is not None:
        b.line([point(0.90, red + (maximum - red) * i / 30) for i in range(31)], 0.10 * r, (228, 34, 24, 255))
    for i in range(round(maximum / minor) + 1):
        v = i * minor
        major = abs(v / step - round(v / step)) < 0.001
        b.line([point(0.94, v), point(0.77 if major else 0.85, v)], (0.046 if major else 0.02) * r, ink)
    for v in numbers:
        if b.retro:
            pixel_text(b.draw, *b.at(*point(0.55, v)), str(v), digits)
        else:
            b.text(*point(0.60, v), (0.21 if maximum < 50 else 0.17) * r * scale, str(v), digits)
    if label and not b.retro:
        b.text(x, y - 0.42 * r, (0.17 if numbers else 0.30) * r, label, ink)
    if needle is not None:
        b.line([(x, y), point(0.76, needle * maximum)], max(0.0016, 0.05 * r), b.hand)
        b.disc(x, y, 0.13 * r, (36, 36, 38, 255))


def pair(b, large, x, y, r, top, rpm, top_numbers, rpm_numbers, steps, red=None, **style):
    """Speed on the left, engine speed on the right. The numbers: modern, and the ones for 1990"""
    retro = b.retro
    dial(b, -x, y, r, top, steps[0], steps[0] if retro else steps[0] / 2, 'km/h',
         () if large else top_numbers[1] if retro else top_numbers[0], **style)
    dial(b, x, y, r, rpm, 1, 1 if retro else 0.5, 'x1000', rpm_numbers if large else range(0, rpm + 1), red=red, **style)


def knob_row(b, points, r, color):
    dark, light = tuple(int(0.45 * v) for v in color) + (255,), tuple(min(255, int(0.4 * v + 150)) for v in color) + (255,)
    for x, y in points:
        b.disc(x, y, 1.2 * r, (10, 10, 10, 255))
        b.disc(x, y, r, dark)
        b.disc(x - 0.08 * r, y + 0.1 * r, 0.86 * r, color + (255,))
        b.disc(x - 0.3 * r, y + 0.35 * r, 0.28 * r, light)


def open_gate(b, x, y, gears=5, top=0.097, light=(168, 172, 180, 255)):
    """A plate of metal with slots, as in sports cars from Italy"""
    b = b.gate()
    points = [(x - 0.066, 0.0), (x - 0.056, top), (x + 0.056, top), (x + 0.066, 0.0)]
    b.draw.polygon([b.at(*q) for q in points], fill=light)
    b.line(points, 0.0024, (232, 236, 242, 255))
    for i in (-1, 0, 1):
        b.line([(x + 0.034 * i, y - (0.026 if i < 1 or gears > 4 else 0.0)), (x + 0.034 * i, y + 0.026)], 0.0085, (16, 16, 18, 255))
    b.line([(x - 0.034, y), (x + 0.034, y)], 0.0085, (16, 16, 18, 255))


def gate3(b, x, y, plate, line, ring=(20, 20, 22, 255)):
    """Three gears and reverse. Its middle column is the left one in cockpit.conf"""
    b = b.gate()
    b.rect(x - 0.041, y - 0.053, x + 0.041, y + 0.053, 0.007, ring)
    b.rect(x - 0.038, y - 0.050, x + 0.038, y + 0.050, 0.006, plate)
    for i in (-1, 1):
        b.line([(x + 0.017 * i, y - 0.027), (x + 0.017 * i, y + 0.027)], 0.0045, line)
    b.line([(x - 0.017, y), (x + 0.017, y)], 0.0045, line)


def vent(b, x, y, w, h, bars=4):
    b.rect(x - w, y - h, x + w, y + h, 0.006, (9, 9, 10, 255))
    for i in range(bars):
        v = y - h + 2.0 * h * (i + 0.8) / (bars + 0.6)
        b.line([(x - w + 0.006, v), (x + w - 0.006, v)], 0.0030, (66, 67, 71, 255))


def radio(b, x, y, w=0.050, text='99.0', color=(255, 150, 50, 255)):
    b.rect(x - w, y - 0.017, x + w, y + 0.017, 0.003, (70, 72, 76, 255))
    b.rect(x - w + 0.002, y - 0.015, x + w - 0.002, y + 0.015, 0.002, (18, 18, 20, 255))
    knob_row(b, ((x - w + 0.012, y), (x + w - 0.012, y)), 0.0075, (150, 153, 160))
    b.rect(x - w + 0.024, y - 0.003, x + w - 0.024, y + 0.011, 0.001, (30, 14, 6, 255) if color[0] > 200 else (6, 26, 14, 255))
    if not b.retro:
        b.text(x, y + 0.004, 0.011, text, color)
    else:
        b.rect(x - w + 0.030, y + 0.002, x + w - 0.034, y + 0.006, 0, color)
    for i in range(4):
        b.rect(x - 0.022 + 0.0115 * i, y - 0.012, x - 0.013 + 0.0115 * i, y - 0.007, 0, (120, 123, 130, 255))


def toggles(b, xs, y, color=(208, 212, 220, 255)):
    for i, x in enumerate(xs):
        b.disc(x, y, 0.0075, (30, 30, 32, 255))
        b.disc(x, y, 0.0058, (150, 154, 162, 255))
        b.line([(x, y), (x, y + (0.015 if i % 3 != 1 else -0.015))], 0.0055, color)


def leather_rim(l, r, p, inner=0.214, **k): return rim(l, r, p, inner, **k)


def wood_rim(l, r, p, inner=0.229, rivets=True, tone=(190.0, 108.0, 50.0)):
    ring = (1.0 - smooth(0.252, r, p)) * smooth(inner, r, p)
    t = np.sin(np.pi * np.clip((r - inner) / (0.252 - inner), 0.0, 1.0)) ** 1.2
    l.paint(np.clip(0.34 + 0.70 * t + 0.04 * np.sin(1500.0 * r + 4.0 * \
            np.sin(3.0 * np.arctan2(l.y, l.x))), 0.0, 1.05)[..., None] * np.array(tone), ring)
    if rivets:
        a = np.arctan2(l.y, l.x)
        n = 2.0 * np.pi / 24
        d = np.abs((a + 0.5 * n) % n - 0.5 * n) * r
        l.paint((236, 232, 220), (np.hypot(d, r - 0.5 * (inner + 0.252)) < max(0.0026, 0.6 * p)) * 1.0)
    return ring


def alfa_board(width, retro, large):
    """A long dark car: two fenders with lamps, a board with its paint, and a grille of chrome with the radio behind it"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    # two fenders with lamps, a long bonnet with an edge in the middle
    front(c, 0.208 - 1.5 * np.maximum(np.abs(x - 0.40), 0.0) ** 2, smooth(0.25, x, c.pixel))
    lamp = c.disc(0.40, 0.212, 0.020)
    c.paint(8.0, c.disc(0.40, 0.212, 0.0215))
    c.paint(metal(0.35 + 0.65 * np.exp(-(((x - 0.394) / 0.010) ** 2 + ((y - 0.219) / 0.008) ** 2)), CHROME), lamp)
    bonnet = 0.222 - 0.13 * x - 0.9 * np.maximum(x - 0.13, 0.0) ** 1.4
    m = 1.0 - smooth(0.23, x, c.pixel)
    c.cut(c.below(bonnet) * m)
    front(c, bonnet, m, extra=-0.15 * (x < 0.004))
    c.paint(metal(0.5 + 0.5 * bump(y, 0.224, 0.004), CHROME), c.panel(0, 0.215, 0.0045, 0.014, 0.004))
    # the board has the paint of the car
    edge = 0.186 - 0.022 * (x / 0.5) ** 2
    m = c.below(edge)
    c.paint(6.0, c.below(edge + 0.003))
    c.cut(m)
    c.paint_body(0.70 + 0.5 * bump(edge - y, 0.010, 0.010) - 1.2 * np.clip(edge - 0.05 - y, 0, 0.2), m, 8)
    if not retro:
        c.paint(255.0, 0.30 * bump(edge - y, 0.009, 0.004) * m)
    c.paint(metal(0.62 + 0.38 * bump(y, 0.0265, 0.003), CHROME), c.near(y - 0.025, 0.004))
    c.paint((64, 14, 12), c.below(0.020))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = CREAM
        olive = (74, 70, 46, 255)
        pair(b, large, 0.070, 0.085, 0.055, 200, 6, (range(0, 201, 40), (0, 100, 200)),
             (2, 4), (20,), 5.3, face=(44, 42, 34, 255), ink=CREAM, ring=CHROME3, center=olive)
        gx = 0.275  # a grille of chrome, with the radio behind it
        b.rect(gx - 0.056, 0.048, gx + 0.056, 0.152, 0.006, (40, 12, 12, 255))
        b.rect(gx - 0.053, 0.051, gx + 0.053, 0.149, 0.005, (170, 176, 186, 255))
        for i in range(6):
            b.line([(gx - 0.046, 0.0615 + 0.0153 * i), (gx + 0.046, 0.0615 + 0.0153 * i)], 0.0075, (48, 50, 58, 255))
            b.line([(gx - 0.046, 0.0655 + 0.0153 * i), (gx + 0.046, 0.0655 + 0.0153 * i)], 0.0028, (246, 249, 255, 255))
        knob_row(b, [(gx - 0.045 + 0.03 * i, 0.036) for i in range(4)], 0.0085, (238, 96, 20))
        dial(b, -0.315, 0.100, 0.038, 12, 3, 1, '', () if retro else (3, 6, 9, 12),
             face=(44, 42, 34, 255), ink=CREAM, ring=CHROME3, clock=True, needle=0.84)
        knob_row(b, ((-0.40, 0.125), (-0.40, 0.075), (-0.235, 0.145)), 0.0095, (238, 96, 20))
        gear_pattern(b, 0.425, 0.05, (30, 30, 32, 255), CREAM, 4)
    return c.board(drawing, large, width)


def alfa_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-14, 194), 0.020, 0.012, 0.232, lambda d: metal(0.80 - 12 * d, (0.76, 0.72, 0.64)))
    l.paint(metal(0.9 - 4 * r, (0.76, 0.72, 0.64)), 1 - smooth(0.058, r, p))
    l.paint((170, 24, 20), 1 - smooth(0.036, r, p))
    ring = (1 - smooth(0.252, r, p)) * smooth(0.229, r, p)
    l.paint(metal(0.42 + 0.58 * np.sin(np.pi * np.clip((r - 0.229) / 0.023, 0, 1)), (0.80, 0.75, 0.66)), ring)
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.008), (190, 26, 22, 255), retro)


def allard_board(width, retro, large):
    """A roadster with a board of wood, silver meters, and a wheel with spokes of wire"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    f = 0.212 - 3.2 * (x - 0.44) ** 2
    front(c, f, smooth(0.30, x, c.pixel) * (1 - smooth(0.60, x, c.pixel)))
    c.paint(8.0, c.disc(0.285, 0.204, 0.0265))
    c.paint(metal(0.30 + 0.7 * np.exp(-(((x - 0.277) / 0.011) ** 2 + ((y - 0.212) / 0.009) ** 2)), CHROME), c.disc(0.285, 0.204, 0.025))
    bonnet = 0.222 - 0.035 * (x / 0.18) ** 2
    m = 1 - smooth(0.185, x, c.pixel)
    c.cut(c.below(bonnet) * m)
    front(c, bonnet, m)
    c.paint(metal(1 - 60 * x, CHROME), c.near(x, 0.0035) * c.below(0.225))
    for s in (0.10, 0.115, 0.13, 0.145, 0.16):
        c.paint(0.0, 0.55 * c.near(x - s, 0.0022) * c.near(y - bonnet + 0.014, 0.006))
    edge = 0.180 - 0.020 * (x / 0.5) ** 2.4
    pad(c, edge + 0.006, (52, 52, 54), fold=0.022)
    m = c.below(edge - 0.014)
    c.paint(8.0, m)
    wood(c, c.below(edge - 0.018), (138, 84, 46))
    c.paint(metal(0.35 + 0.65 * bump(y - edge, -0.0145, 0.002), CHROME), c.near(y - edge + 0.0155, 0.0032))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = (24, 24, 26, 255)
        ink = (28, 28, 30, 255)
        face = (222, 224, 222, 255)
        pair(b, large, 0.066, 0.083, 0.053, 160, 5, (range(0, 161, 20), (0, 80, 160)), (1, 4),
             (20,), 4.0, face=face, ink=ink, ring=CHROME3, center=(188, 192, 196, 255))
        for i, (t, n) in enumerate((('FUEL', 0.7), ('OIL', 0.45), ('AMP', 0.55), ('H2O', 0.5))):
            dial(b, (-0.375, -0.305, 0.245, 0.315)[i], 0.105, 0.027, 10, 5, 5 if retro else 2.5, t, face=face, ink=ink, ring=CHROME3, needle=n)
        knob_row(b, ((-0.34, 0.050), (-0.30, 0.050), (-0.26, 0.050), (0.28, 0.050)), 0.0085, (52, 52, 56))
        b.rect(-0.400, 0.040, -0.375, 0.062, 0.002, (190, 194, 200, 255))
        gate3(b, 0.415, 0.068, (36, 36, 38, 255), (226, 226, 220, 255), CHROME3[1])
    return c.board(drawing, large, width)


def allard_wheel(width, retro):
    l, r, p = wheel_layer(width)
    for a in (-22, 202, -68, 248):  # four spokes of wires, and grips around their ends
        q = math.radians(a)
        al, ac = l.x * math.cos(q) + l.y * math.sin(q), l.y * math.cos(q) - l.x * math.sin(q)
        for s in (-0.0105, -0.0035, 0.0035, 0.0105):
            d = np.abs(ac - s)
            l.paint(metal(1.0 - 190 * d, CHROME), (1 - smooth(0.0026, d, p)) * smooth(0, al, p) * (1 - smooth(0.235, al, p)))
        l.paint(34.0, (1 - smooth(0.0165, np.abs(ac), p)) * smooth(0.185, al, p) * (1 - smooth(0.235, al, p)))
    l.paint(metal(0.9 - 3 * r, CHROME), 1 - smooth(0.075, r, p))
    l.paint(28.0, 1 - smooth(0.064, r, p))
    ring = rim(l, r, p, 0.224)
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.008), (228, 230, 226, 255), retro)


MAROON = (126.0, 30.0, 34.0)


def chrysler_board(width, retro, large):
    """A large car with a wide scale, a radio like a jukebox, and wood"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    front(c, 0.206 + 0.016 * bump(x, 0.50, 0.11), smooth(0.28, x, c.pixel))
    b0 = 0.224 - 0.05 * (x / 0.32) ** 2.6
    m = 1 - smooth(0.325, x, c.pixel)
    c.cut(c.below(b0) * m)
    front(c, b0, m, 0.016)
    # a figure with wings on the bonnet
    wing = 0.229 - 0.42 * x
    c.paint(8.0, c.below(wing + 0.0015) * smooth(0.212, y, c.pixel) * (x < 0.046))
    c.paint(metal(0.55 + 0.45 * np.sin(900 * (y + 0.4 * x)) * (not retro) + 0.3 * \
            bump(x, 0, 0.005), CHROME), c.below(wing) * smooth(0.2135, y, c.pixel) * (x < 0.044))
    edge = 0.190 - 0.020 * (x / 0.5) ** 2.4
    m = c.below(edge)
    c.paint(5.0, c.below(edge + 0.003))
    c.cut(m)
    c.paint_body(0.62 + 0.38 * bump(edge - y, 0.010, 0.010), m, 8)
    if not retro:
        c.paint(255.0, 0.3 * bump(edge - y, 0.009, 0.004) * m)
    l2 = edge - 0.034
    c.paint(metal(0.4 + 0.6 * bump(y - l2, 0.0015, 0.0025), CHROME), c.near(y - l2, 0.0045))
    pad(c, l2 - 0.004, MAROON, fold=0.075)
    wd = c.below(0.046)
    c.paint(20.0, c.below(0.049))
    wood(c, wd, (206, 142, 74), 6)
    for s in np.arange(0.20, 1.0, 0.13):
        c.paint((120, 70, 32), c.near(x - s, 0.0016) * wd)
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = (60, 24, 22, 255)
        # a wide scale
        for g, col in ((0.0, CHROME3[0]), (0.002, CHROME3[2]), (0.006, CHROME3[1]), (0.008, (22, 22, 26, 255))):
            b.rect(-0.152 + g, 0.030 + g, 0.152 - g, 0.146 - g, 0.014 - g, col)
        P = lambda q, v: (q * 0.086 * math.sin(math.radians(-78 + 156 * v / 140)) * 1.28,
                          0.046 + q * 0.086 * math.cos(math.radians(-78 + 156 * v / 140)))
        for v in range(0, 141, 20 if retro else 10):
            b.line([P(1.0, v), P(0.88 if v % 20 == 0 else 0.93, v)], 0.0028 if v % 20 == 0 else 0.0014, CREAM)
        for v in (() if large else (0, 40, 80, 100, 140) if retro else range(0, 141, 20)):
            if retro:
                pixel_text(b.draw, *b.at(*P(0.74, v)), str(v), CREAM)
            else:
                b.text(*P(0.77, v), 0.0125, str(v), CREAM)
        if not retro:
            b.text(-0.045, 0.060, 0.010, 'km/h', CREAM)
        # the radio, as large as a jukebox
        gx = 0.285
        b.rect(gx - 0.085, 0.022, gx + 0.085, 0.172, 0.010, (30, 10, 12, 255))
        b.rect(gx - 0.082, 0.025, gx + 0.082, 0.169, 0.009, CHROME3[1])
        b.rect(gx - 0.077, 0.138, gx + 0.077, 0.163, 0.004, (140, 28, 32, 255))
        b.rect(gx - 0.060, 0.056, gx + 0.060, 0.132, 0.004, (54, 12, 14, 255))
        for i in range(6):
            b.rect(gx - 0.058 + 0.0198 * i, 0.058, gx - 0.0455 + 0.0198 * i, 0.130, 0.002, CHROME3[2] if i % 2 == 0 else CHROME3[1])
            b.rect(gx - 0.0545 + 0.0198 * i, 0.062, gx - 0.049 + 0.0198 * i, 0.126, 0.001, (150, 30, 34, 255))
        if not retro:
            b.text(gx, 0.150, 0.016, 'HIGHLANDER', (250, 240, 214, 255))
        for s in (-1, 1):
            [b.rect(gx + s * 0.071 - 0.006, 0.062 + 0.014 * i, gx + s * 0.071 + 0.006,
                    0.072 + 0.014 * i, 0.002, (246, 240, 222, 255)) for i in range(5)]
        knob_row(b, [(gx - 0.054 + 0.036 * i, 0.040) for i in range(4)], 0.0095, (226, 206, 160))
        dial(b, -0.290, 0.095, 0.036, 12, 3, 1, '', () if retro else (3, 6, 9, 12),
             face=(236, 226, 196, 255), ink=(60, 24, 22, 255), ring=CHROME3, clock=True, needle=0.84)
        knob_row(b, ((-0.38, 0.115), (-0.38, 0.078), (-0.215, 0.115)), 0.0095, (226, 206, 160))
        gate3(b, 0.432, 0.088, (126, 30, 34, 255), CREAM, CHROME3[1])
    return c.board(drawing, large, width)


def chrysler_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-12, 192, -90), 0.012, 0.009, 0.232, lambda d: metal(1.0 - 45 * d, CHROME))
    l.paint(metal(1 - 5 * r, CHROME), 1 - smooth(0.055, r, p))
    ring = (1 - smooth(0.252, r, p)) * smooth(0.230, r, p)
    t = np.sin(np.pi * np.clip((r - 0.230) / 0.022, 0, 1))
    l.paint((0.45 + 0.75 * t)[..., None] * np.array([150., 34., 38.]), ring)
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.008), (246, 226, 170, 255), retro)


def countach_board(width, retro, large):
    """A wedge: an angular hood with a light panel, and leather like mustard"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    # a wedge: two sharp edges, and nothing between them but the road
    t = np.where(x < 0.30, 0.196, np.minimum(0.196 + 0.34 * (x - 0.30), 0.222 - 0.06 * (x - 0.38)))
    front(c, t, 1.0, 0.007, 0.62, -0.28 * (x < 0.30) * (x > 0.02) * bump(y, 0.17, 0.05))
    tan = (214, 176, 70)
    pad(c, 0.172 - 0.05 * np.maximum(x - 0.26, 0), (50, 50, 54), tan, 0.050, low=0.95)
    # an angular hood with a light panel
    def trap(a0, a1, y0, y1): return c.below(y1) * smooth(y0, y, c.pixel) * (1 - smooth(0, x - (a0 + (a1 - a0) * (y - y0) / (y1 - y0)), c.pixel))
    c.paint(4.0, trap(0.293, 0.253, -0.01, 0.2145))
    c.paint(c.steps(np.clip(0.30 + 0.35 * bump(y, 0.206, 0.008), 0, 1), 9)[..., None] * 230 + c.grain[..., None], trap(0.290, 0.250, -0.01, 0.212))
    c.paint(10.0, trap(0.272, 0.238, 0.018, 0.190))
    c.paint(metal(c.steps(0.74 + 0.9 * (y - 0.09), 9), CHROME), trap(0.262, 0.230, 0.030, 0.158))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = (245, 245, 240, 255)
        style = dict(face=(16, 17, 15, 255), ink=(238, 226, 70, 255))
        pair(b, large, 0.088, 0.087, 0.043, 320, 10, (range(0, 321, 80), (0, 160, 320)), (3, 7), (40,), 8.0, **style)
        for i, (sx, sy, t, n) in enumerate(((-0.0195, 0.124, 'OIL', 0.5), (0.0195, 0.124, 'H2O', 0.45), (-0.0195, 0.083, 'AMP', 0.55), (0.0195, 0.083, 'FUEL', 0.7), (-0.226, 0.095, '', 0.6), (0.226, 0.095, '', 0.4))):
            dial(b, sx, sy, 0.0160, 10, 5, 5, t if not retro else '', needle=n, **style)
        open_gate(b, 0.400, 0.050)
        radio(b, -0.395, 0.092, 0.060)
        knob_row(b, ((-0.43, 0.05), (-0.395, 0.05), (-0.36, 0.05)), 0.009, (60, 60, 64))
        vent(b, 0.55, 0.095, 0.05, 0.018)
    return c.board(drawing, large, width, colors=34)


def countach_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-16, 196, -90), 0.022, 0.016, 0.218, lambda d: 44.0 + 0 * d)
    l.paint(38.0, 1 - smooth(0.072, r, p))
    l.paint((240, 196, 30), (1 - smooth(0.041, r, p)))
    l.paint(20.0, 1 - smooth(0.037, r, p))
    ring = rim(l, r, p, 0.216)
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.008), (250, 214, 40, 255), retro)


def db4_board(width, retro, large):
    """Meters in the shape of the grille of these cars, and a wooden wheel"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    front(c, 0.206 + 0.014 * bump(x, 0.42, 0.10) - 0.05 * np.maximum(x - 0.45, 0))
    s = 0.228 - 0.5 * np.maximum(x - 0.062, 0)
    m = c.below(s) * (1 - smooth(0.095, x, c.pixel))
    c.cut(m)
    front(c, s, 1 - smooth(0.095, x, c.pixel), 0.008, 0.5)
    pad(c, 0.186 - 0.022 * (x / 0.5) ** 2, (58, 54, 52), (40, 38, 38))
    # the shape of the grille of these cars
    a = 0.212 - 0.030 * smooth(0.10, x, 0.09) - 0.10 * np.maximum(x - 0.205, 0)
    m = lambda e, h: c.below(a - e) * (1 - smooth(h, x, c.pixel))
    c.paint(4.0, m(-0.003, 0.304))
    c.paint(metal(0.45 + 0.55 * bump(y - a, -0.0025, 0.0025), CHROME), m(0, 0.301))
    c.paint(24.0 + 26 * bump(a - y, 0.012, 0.008) + c.grain, m(0.006, 0.295))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = WHITE
        style = dict(ring=CHROME3, face=(14, 14, 16, 255))
        pair(b, large, 0.068, 0.082, 0.050, 280, 8, (range(0, 281, 40), (0, 140, 280)), (2, 6), (40,) if retro else (20,), 6.5, **style)
        dial(b, 0, 0.142, 0.021, 10, 5, 5, 'AMP', needle=0.55, **style)
        for i, (sx, sy, t, n) in enumerate(((-0.258, 0.115, 'FUEL', 0.7), (-0.258, 0.055, 'H2O', 0.45), (0.258, 0.115, 'OIL', 0.6), (0.258, 0.055, 'OIL T', 0.4))):
            dial(b, sx, sy, 0.024, 10, 5, 5 if retro else 2.5, t, needle=n, **style)
        gear_pattern(b, 0.410, 0.05, (44, 40, 40, 255), WHITE, 4)
        dial(b, -0.360, 0.095, 0.034, 12, 3, 1, '', () if retro else (3, 6, 9, 12), clock=True, needle=0.84, **style)
        toggles(b, (-0.40, -0.36, -0.32), 0.038)
    return c.board(drawing, large, width)


def db4_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-20, 200, -90), 0.016, 0.013, 0.236, lambda d: 54.0 - 900 * d, (0.12, 0.155, 0.19), 0.006)
    l.paint(40.0, 1 - smooth(0.06, r, p))
    l.paint((40, 90, 170), 1 - smooth(0.036, r, p))
    ring = wood_rim(l, r, p)
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.007), (246, 240, 224, 255), retro)


def diablo_board(width, retro, large):
    """A large round hood with a seam, and light leather"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    front(c, 0.192 + 0.020 * smooth(0.33, x, 0.14) - 0.05 * np.maximum(x - 0.5, 0), 1.0, 0.008)
    pad(c, 0.182 - 0.020 * (x / 0.5) ** 2, (196, 168, 120), (190, 160, 112), 0.060, low=0.90)
    hood(c, 0.232, 0.236, (54, 54, 58), (20, 20, 22), 0.022, 0.02, 2.5, (190, 190, 194))
    m = c.panel(0, 0.085, 0.033, 0.110, 0.012)
    c.paint(metal(c.steps(0.55 + 1.2 * (y - 0.05), 9), (0.80, 0.82, 0.86)), m * c.below(0.200))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = (255, 200, 40, 255)
        style = dict(ring=CHROME3, face=(16, 16, 18, 255))
        pair(b, large, 0.081, 0.090, 0.050, 360, 10, (range(0, 361, 60), (0, 180, 360)), (3, 7), (60,) if retro else (20,), 8.0, **style)
        dial(b, 0, 0.123, 0.0225, 10, 5, 5 if retro else 2.5, 'H2O', needle=0.45, **style)
        dial(b, 0, 0.069, 0.0225, 10, 5, 5 if retro else 2.5, 'OIL', needle=0.55, **style)
        for i, col in enumerate(((60, 220, 90, 255), (240, 50, 40, 255), (70, 130, 250, 255))):
            b.disc(-0.016 + 0.016 * i, 0.034, 0.0048, col)
        open_gate(b, 0.395, 0.050)
        vent(b, 0.320, 0.140, 0.040, 0.016, 3)
        vent(b, 0.42, 0.140, 0.040, 0.016, 3)
        vent(b, -0.32, 0.140, 0.040, 0.016, 3)
        radio(b, -0.385, 0.075, 0.060, '102.5', (90, 240, 140, 255))
    return c.board(drawing, large, width, colors=34)


def diablo_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-8, 188, -60, 240), 0.030, 0.018, 0.212, lambda d: 46.0 - 600 * d)
    l.paint(36.0, 1 - smooth(0.085, r, p))
    l.paint((240, 190, 30), 1 - smooth(0.034, r, p))
    l.paint(18.0, 1 - smooth(0.030, r, p))
    ring = rim(l, r, p, 0.208)
    if not retro:
        l.paint(150.0, ring * (1 - smooth(0.0008, np.abs(r - 0.214), p)) * (np.arctan2(l.y, l.x) * 55 % 1 < 0.55))
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.008), (255, 206, 40, 255), retro)


def bb_board(width, retro, large):
    """All meters in a square box, orange as at night"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    front(c, 0.196 + 0.022 * bump(x, 0.42, 0.13))
    c.paint(12.0, c.near(x - 0.245, 0.0012) * c.below(0.198))
    for i in range(4):
        c.paint(14.0, c.panel(0.42, 0.214 - 0.0075 * i, 0.045, 0.0018, 0.001))
    pad(c, 0.182 - 0.022 * (x / 0.5) ** 2, (46, 46, 50), (34, 34, 37))
    c.paint(4.0, c.panel(0, 0.10, 0.1985, 0.1165, 0.020))
    c.paint(c.steps(np.clip(0.26 + 0.35 * bump(y, 0.208, 0.007), 0, 1), 9) * 230 + c.grain, c.panel(0, 0.10, 0.1960, 0.1140, 0.018))
    c.paint(12.0, c.panel(0, 0.09, 0.180, 0.107, 0.010))
    c.paint(34.0 + c.grain, c.panel(0, 0.088, 0.172, 0.098, 0.006))
    c.paint(10.0, c.near(x - 0.030, 0.001) * (y < 0.186) * (y > 0.02))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        o = (255, 104, 36, 255)
        b.hand = o
        style = dict(face=(14, 11, 11, 255), ink=o)
        pair(b, large, 0.084, 0.090, 0.050, 320, 10, (range(0, 321, 40), (0, 160, 320)), (3, 7), (40,) if retro else (20,), 7.0, **style)
        dial(b, 0, 0.133, 0.022, 10, 5, 5 if retro else 2.5, 'H2O', needle=0.45, **style)
        dial(b, 0, 0.079, 0.022, 10, 5, 5 if retro else 2.5, 'OIL', needle=0.6, **style)
        open_gate(b, 0.395, 0.050)
        radio(b, 0.285, 0.110, 0.048, '88.8', (90, 240, 140, 255))
        knob_row(b, ((0.255, 0.068), (0.285, 0.068), (0.315, 0.068)), 0.008, (60, 60, 64))
        dial(b, -0.285, 0.105, 0.030, 10, 5, 5 if retro else 2.5, 'FUEL', needle=0.7, **style)
        vent(b, -0.395, 0.110, 0.045, 0.020)
        toggles(b, (-0.42, -0.385, -0.35, -0.315), 0.052)
    return c.board(drawing, large, width)


def bb_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-12, 192, -90), 0.020, 0.017, 0.218, lambda d: metal(1.0 - 14 * d, CHROME))
    l.paint(metal(0.95 - 2 * r, CHROME), 1 - smooth(0.062, r, p))
    l.paint((250, 210, 30), 1 - smooth(0.036, r, p))
    ring = rim(l, r, p, 0.216)
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.008), (250, 210, 30, 255), retro)


def spider_board(width, retro, large):
    """A hump of leather, a yellow meter, wood, and the sound system of the oldest cockpit of this game"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    front(c, 0.190 + 0.030 * bump(x, 0.43, 0.12), 1.0, 0.014)
    edge = 0.170 + 0.062 * np.exp(-(np.abs(x) / 0.185) ** 3.2) - 0.016 * (x / 0.5) ** 2
    pad(c, edge, (48, 48, 50), (36, 36, 38), 0.016, 0.5)
    wd = c.below(0.052)
    c.paint(4.0, c.below(0.055))
    wood(c, wd, (190, 118, 40), 9)
    c.paint(metal(0.5 + 0.5 * bump(y, 0.0545, 0.0015), CHROME), c.near(y - 0.0535, 0.0018))
    c.paint(6.0, c.panel(0, 0.085, 0.158, 0.098, 0.060))
    c.paint((20, 20, 22), c.panel(0, 0.085, 0.154, 0.094, 0.058))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = (235, 40, 30, 255)
        yl = dict(face=(246, 206, 36, 255), ink=(20, 18, 14, 255))
        style = dict(face=(14, 14, 16, 255))
        dial(b, -0.108, 0.075, 0.042, 300, 50, 50 if retro else 25, 'km/h', () if large else (0, 150, 300) if retro else range(0, 301, 50), **style)
        dial(b, 0.108, 0.075, 0.042, 10, 5, 5 if retro else 2.5, 'OIL', needle=0.5, **style)
        dial(b, 0, 0.093, 0.057, 10, 1, 1 if retro else 0.5, 'x1000', (2, 5, 8) if large else range(0, 11), red=8.5, ring=CHROME3, **yl)
        for sx in (-0.30, 0.262, 0.46, -0.47):
            b.disc(sx, 0.112, 0.030, (8, 8, 9, 255))
            b.disc(sx, 0.112, 0.027, (52, 53, 57, 255))
            b.disc(sx, 0.112, 0.024, (10, 10, 11, 255))
            [b.line([(sx - math.sqrt(max(0, 0.022 ** 2 - v * v)), 0.112 + v), (sx + math.sqrt(max(0, 0.022 ** 2 - v * v)), 0.112 + v)],
                    0.0026, (66, 67, 71, 255)) for v in (-0.014, -0.005, 0.004, 0.013)]
        # the sound system of the old cockpit
        b.rect(-0.455, 0.008, -0.275, 0.088, 0.004, (60, 62, 64, 255))
        b.rect(-0.452, 0.011, -0.278, 0.085, 0.003, (150, 153, 150, 255))
        b.rect(-0.435, 0.020, -0.345, 0.048, 0.002, (8, 22, 12, 255))
        for i, h in enumerate((2, 4, 3, 5, 4, 2, 3)):
            b.rect(-0.429 + 0.0115 * i, 0.023, (-0.426 if large else -0.421) + 0.0115 * i, 0.023 + 0.0042 * h, 0, (90, 250, 130, 255))
        if not retro:
            b.text(-0.365, 0.069, 0.0125, 'ULTIMATE STUNTS', (26, 28, 28, 255))
            b.text(-0.365, 0.057, 0.0085, 'SOUND SYSTEM', (26, 28, 28, 255))
        knob_row(b, ((-0.325, 0.034), (-0.298, 0.034)), 0.0095, (40, 40, 42))
        open_gate(b, 0.365, 0.050)
    return c.board(drawing, large, width)


def spider_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-14, 194, -90), 0.034, 0.016, 0.214, lambda d: 42.0 - 300 * d)
    l.paint(40.0, 1 - smooth(0.080, r, p))
    l.paint((246, 206, 36), 1 - smooth(0.030, r, p))
    ring = rim(l, r, p, 0.210)
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.009), (246, 206, 36, 255), retro)


def nash_board(width, retro, large):
    """An open racing car: fenders like the ones of a bicycle, a strap around the bonnet, and metal with a pattern of circles"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    # fenders like the ones of a bicycle, and lamps
    for a, e in (((0.20, 0.190), (0.345, 0.205)), ((0.20, 0.176), (0.345, 0.186))):
        m, v = c.tube(a, e, 0.0045)
        c.paint(8., c.tube(a, e, 0.0058)[0])
        c.paint(metal(c.steps(v, 5), (0.6, 0.62, 0.65)), m)
    c.paint(7.0, c.panel(0.385, 0.175, 0.037, 0.050, 0.012))
    tr = (y * 55) % 1 < 0.5
    c.paint(np.where(tr, 54., 28.), c.panel(0.385, 0.172, 0.035, 0.050, 0.010))
    f = 0.236 - 7.5 * (x - 0.385) ** 2
    front(c, f, smooth(0.208, y, c.pixel) * c.near(x - 0.385, 0.048))
    c.paint(8.0, c.disc(0.268, 0.210, 0.0235))
    c.paint(metal(0.3 + 0.7 * np.exp(-(((x - 0.261) / 0.010) ** 2 + ((y - 0.217) / 0.008) ** 2)), CHROME), c.disc(0.268, 0.210, 0.022))
    bo = 0.220 - 0.030 * (x / 0.17) ** 2
    m = 1 - smooth(0.175, x, c.pixel)
    c.cut(c.below(bo) * m)
    front(c, bo, m, 0.010, 0.6)
    c.paint((96, 56, 28), c.below(bo + 0.001) * m * c.near(y - bo + 0.011, 0.0045))
    c.paint(metal(0.9, CHROME), c.panel(0.055, 0.203, 0.008, 0.006, 0.002))
    # a round cowl with a padded edge, and metal with a pattern of circles
    edge = 0.190 - 0.100 * (x / 0.5) ** 2.3
    pad(c, edge, (58, 44, 36), fold=0.016, shine=0.6)
    al = c.below(edge - 0.020)
    c.paint(6.0, c.below(edge - 0.0165))
    n = 0.0235
    u, v = (x + n * 0.5 * (np.floor(y / n) % 2)) % n - n / 2, y % n - n / 2
    q = np.hypot(u, v)
    tw = 0.66 + 0.16 * np.sin(1500 * q) * (not retro) + 0.13 * np.cos(2 * np.arctan2(v, u))
    c.paint(metal(c.steps(tw, 7), CHROME), al)
    for s in (0.17, 0.44):
        yy = 0.190 - 0.100 * (s / 0.5) ** 2.3 - 0.030
        c.paint(70., c.disc(s, yy, 0.0042))
        c.paint(235., c.disc(s - 0.0006, yy + 0.0008, 0.0026))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = WHITE
        style = dict(ring=CHROME3, face=(18, 18, 20, 255), ink=CREAM)
        pair(b, large, 0.068, 0.083, 0.053, 200, 7, (range(0, 201, 40), (0, 100, 200)), (2, 5), (20,), 6.0, **style)
        for sx, sy, t, n in ((-0.268, 0.108, 'OIL', 0.6), (-0.268, 0.048, 'FUEL', 0.7), (0.262, 0.108, 'H2O', 0.45)):
            dial(b, sx, sy, 0.0255, 10, 5, 5 if retro else 2.5, t, needle=n, **style)
        b.rect(-0.385, 0.045, -0.325, 0.108, 0.004, (40, 40, 42, 255))
        toggles(b, (-0.368, -0.342), 0.078)
        knob_row(b, ((0.262, 0.048),), 0.012, (190, 30, 24))
        gear_pattern(b, 0.365, 0.05, (52, 52, 55, 255), WHITE, 4)
        knob_row(b, ((0, 0.146),), 0.007, (220, 40, 30))
    return c.board(drawing, large, width)


def nash_wheel(width, retro):
    l, r, p = wheel_layer(width)
    for a in (-18, 198, -90):
        q = math.radians(a)
        al, ac = l.x * math.cos(q) + l.y * math.sin(q), l.y * math.cos(q) - l.x * math.sin(q)
        for s in (-0.009, 0., 0.009):
            d = np.abs(ac - s)
            l.paint(metal(1 - 130 * d, CHROME), (1 - smooth(0.0033, d, p)) * smooth(0, al, p) * (1 - smooth(0.236, al, p)))
    l.paint(70.0, 1 - smooth(0.062, r, p))
    ring = rim(l, r, p, 0.226, 26, 60)
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.008), (226, 40, 30, 255), retro)


def m5000_board(width, retro, large):
    """A band of metal on the whole width, and a small square clock"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    front(c, 0.206 + 0.018 * bump(x, 0.44, 0.11) - 0.04 * np.maximum(x - 0.5, 0))
    s = 0.221 - 0.25 * np.maximum(x - 0.075, 0) ** 1.1
    m = 1 - smooth(0.135, x, c.pixel)
    c.cut(c.below(s) * m)
    front(c, s, m, 0.009)
    e = 0.184 - 0.020 * (x / 0.5) ** 2
    pad(c, e, (52, 40, 36), (30, 26, 26), 0.060)
    al = c.near(y - 0.052, 0.024)
    c.paint(5.0, c.near(y - 0.052, 0.027))
    c.paint(metal(c.steps(0.62 + 0.35 * bump(y, 0.066, 0.006) + 0.05 * np.sin(1500 * y) * (not retro), 8), CHROME), al)
    hood(c, 0.205, 0.222, (60, 46, 40), (16, 17, 22), 0.014, 0.03, 3.2)
    b2 = arch(c, 0.188, 0.205, 0.03, 3.2)
    c.paint(metal(0.8, CHROME), within(c, b2, 0.175) * (1 - within(c, arch(c, 0.1855, 0.2025, 0.03, 3.2), 0.175)))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = CREAM
        style = dict(ring=CHROME3, face=(26, 34, 30, 255), ink=CREAM)
        pair(b, large, 0.084, 0.095, 0.055, 280, 8, (range(0, 281, 40), (0, 140, 280)), (2, 6), (40,) if retro else (20,), 6.0, **style)
        b.rect(-0.021, 0.103, 0.021, 0.145, 0.003, CHROME3[2])
        b.rect(-0.018, 0.106, 0.018, 0.142, 0.002, (24, 26, 34, 255))
        b.line([(0, 0.124), (0, 0.137)], 0.002, CREAM)
        b.line([(0, 0.124), (0.010, 0.119)], 0.002, CREAM)
        knob_row(b, ((0.245, 0.052), (0.285, 0.052), (-0.245, 0.052), (-0.285, 0.052), (-0.325, 0.052)), 0.0105, (36, 34, 34))
        radio(b, -0.395, 0.100, 0.050, 'AUTO')
        dial(b, 0.265, 0.112, 0.025, 10, 5, 5 if retro else 2.5, 'FUEL', needle=0.7, **style)
        gear_pattern(b, 0.395, 0.05, (32, 28, 28, 255), CREAM, 4)
    return c.board(drawing, large, width)


def m5000_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-16, 196, -90), 0.022, 0.013, 0.236, lambda d: metal(0.98 - 14 * d, CHROME))
    for a in (-16, 196, -90):
        q = math.radians(a)
        al, ac = l.x * math.cos(q) + l.y * math.sin(q), l.y * math.cos(q) - l.x * math.sin(q)
        m = (np.abs(ac) < 0.0045) * (al > 0.095) * (al < 0.195)
        l.alpha *= 1 - m
    l.paint(metal(0.9 - 4 * r, CHROME), 1 - smooth(0.058, r, p))
    l.paint((30, 50, 110), 1 - smooth(0.034, r, p))
    ring = wood_rim(l, r, p, rivets=False, tone=(160., 84., 40.))
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.007), (246, 240, 224, 255), retro)


def bora_board(width, retro, large):
    """Leather in blue and grey, a row of switches, and an open gate"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    front(c, 0.200 + 0.016 * bump(x, 0.43, 0.09))
    c.paint(20.0, 0.8 * c.panel(0.0, 0.1985, 0.085, 0.0022, 0.001))
    c.paint(20.0, 0.8 * c.panel(0.0, 0.1925, 0.09, 0.0022, 0.001))
    pad(c, 0.190 - 0.022 * (x / 0.5) ** 2, (116, 142, 152), (70, 92, 102), 0.040, 0.35)
    hood(c, 0.178, 0.214, (128, 156, 166), (34, 50, 56), 0.015, 0.02, 3.4)
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        b.hand = WHITE
        style = dict(ring=CHROME3, face=(20, 26, 22, 255), ink=(226, 240, 170, 255))
        pair(b, large, 0.076, 0.090, 0.052, 300, 8, (range(0, 301, 50), (0, 150, 300)), (2, 6), (50,) if retro else (25,), 5.9, **style)
        dial(b, 0, 0.146, 0.019, 10, 5, 5, 'OIL', needle=0.55, **style)
        for i, t in enumerate(('FUEL', 'H2O', 'VOLT')):
            dial(b, 0.245 + 0.068 * i, 0.118, 0.0265, 10, 5, 5 if retro else 2.5, t, needle=(0.7, 0.45, 0.55)[i], **style)
        for i in range(4):
            sx = -0.405 + 0.042 * i
            b.rect(sx - 0.015, 0.048, sx + 0.015, 0.092, 0.003, CHROME3[1])
            b.rect(sx - 0.012, 0.051, sx + 0.012, 0.089, 0.002, (20, 20, 22, 255))
            b.rect(sx - 0.009, 0.070, sx + 0.009, 0.086, 0.002, (70, 72, 76, 255))
        for i, col in enumerate(((220, 40, 30, 255), (220, 40, 30, 255), (250, 180, 40, 255), (70, 210, 90, 255))):
            b.disc(-0.405 + 0.042 * i, 0.122, 0.0105, CHROME3[1])
            b.disc(-0.405 + 0.042 * i, 0.122, 0.0082, col)
        for i in range(3):
            b.disc(-0.016 + 0.016 * i, 0.050, 0.0052, (220, 40, 30, 255))
        open_gate(b, 0.345, 0.045, top=0.085)
    return c.board(drawing, large, width)


def bora_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-10, 190, -90), 0.020, 0.018, 0.218, lambda d: metal(0.95 - 14 * d, CHROME))
    l.paint(metal(0.97 - 3.5 * r, CHROME), 1 - smooth(0.072, r, p))
    ring = rim(l, r, p, 0.218, 40, 76)
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.008), (255, 130, 20, 255), retro)


def p911_board(width, retro, large):
    """Five meters, one in front of the other, and the two large lamps of the car"""
    c = Parts(width, retro, 0.9)
    x, y = c.x, c.y
    # the two large lamps, and the low bonnet between them
    front(c, 0.188 + 0.046 * np.exp(-(np.abs(x - 0.375) / 0.092) ** 3), 1.0, 0.012,
          0.58, -0.30 * bump(x, 0.255 + 0.8 * np.maximum(0.20 - y, 0), 0.006))
    e = 0.184 - 0.026 * (x / 0.5) ** 2
    pad(c, e, (70, 72, 80), (44, 45, 51), 0.040)

    def dials(k): return np.minimum.reduce([(np.hypot(x - a, y - b) - r - k)
              for a, b, r in ((0, 0.092, 0.060), (0.086, 0.080, 0.046), (0.158, 0.068, 0.030))])
    c.paint(4.0, 1 - smooth(0.022, dials(0), c.pixel))
    c.paint(c.steps(np.clip(0.30 + 0.25 * (dials(0) > 0.010) + 0.22 * bump(y, 0.19, 0.02), 0, 1), 8) * 200 + c.grain, 1 - smooth(0.019, dials(0), c.pixel))
    c.paint(9.0, 1 - smooth(0.0085, dials(0), c.pixel))
    if not retro:
        wheel_shadow(c)

    def drawing(b, large):
        o = (255, 90, 50, 255)
        b.hand = o
        style = dict(face=(15, 15, 17, 255))
        dial(b, -0.158, 0.068, 0.030, 10, 5, 5 if retro else 2.5, '', needle=0.55, **style)
        dial(b, 0.158, 0.068, 0.030, 10, 5, 5 if retro else 2.5, '', needle=0.5, **style)
        dial(b, -0.086, 0.080, 0.045, 300, 50, 50 if retro else 25, 'km/h', () if large else (0, 150, 300) if retro else range(0, 301, 50), **style)
        dial(b, 0.086, 0.080, 0.045, 10, 5, 5 if retro else 2.5, 'H2O', () , needle=0.42, **style)
        dial(b, 0, 0.092, 0.059, 10, 1, 1 if retro else 0.5, '' , (2, 5, 8) if large else range(0, 11), red=8.4, **style)
        b.rect(-0.023, 0.046, 0.023, 0.068, 0.003, (34, 12, 8, 255))
        vent(b, 0.285, 0.130, 0.040, 0.020)
        vent(b, 0.385, 0.130, 0.040, 0.020)
        vent(b, -0.335, 0.125, 0.045, 0.020)
        b.disc(0.335, 0.130, 0.0085, (120, 20, 16, 255))
        b.disc(0.335, 0.130, 0.006, (230, 40, 30, 255))
        gear_pattern(b, 0.395, 0.05, (52, 53, 59, 255), WHITE, 5)
        radio(b, -0.345, 0.065, 0.058, 'RADIO')
    return c.board(drawing, large, width)


def p911_wheel(width, retro):
    l, r, p = wheel_layer(width)
    spokes(l, r, p, (-10, 190, -90), 0.032, 0.018, 0.216, lambda d: 56.0 - 300 * d)
    l.paint(52.0, 1 - smooth(0.078, r, p))
    ring = rim(l, r, p, 0.212, 30, 56)
    if not retro:
        l.paint((210, 50, 40), ring * (1 - smooth(0.0009, np.abs(r - 0.218), p)) * (np.arctan2(l.y, l.x) * 55 % 1 < 0.55))
    return with_mark(l.image(), mark_on_top(l, ring, p, 0.009), (226, 44, 34, 255), retro)
