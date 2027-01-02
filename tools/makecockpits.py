#!/usr/bin/env python3
"""Draws the cockpits that fill the whole width of the screen, also of wide ones.

usage: tools/makecockpits.py [FONT.ttf]
A cockpit has these pictures:
- _paint.png: what has the paint of the car, in white and grey. Only the right half; the left one is its mirror image
- .png: everything else. Only the right half. The left half is _left.png, stored as a mirror image too, or the same
- _meter.png, _wheel.png, _knob.png: what is not in all cars
And all of them again for the style of 1990: _retro with few colors, and _retro_large with the pixels of the
original game. The needles and other moving parts are in cockpit.conf of the car, which has to fit to the pictures.
The sizes are fractions of the width of a picture with 4:3, x from the middle and y from the lower edge.
Needs Pillow and numpy.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageOps

FONT = sys.argv[1] if len(sys.argv) > 1 else '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'
W, H = 0.96, 0.24  # of the right half
MW, MH = 0.27, 0.135  # of the meter in the racing car
VARIANTS = (('', 2048), ('_retro', 512), ('_retro_large', 256))  # and the width of the right half


def smooth(edge, x, pixel):
    """0 below the edge, 1 above it, and one soft pixel between them"""
    return np.clip((x - edge) / pixel + 0.5, 0.0, 1.0)


class Layer:
    def __init__(self, width):
        self.pixel = W / width
        height = round(width * H / W)
        self.y, self.x = np.mgrid[0:height, 0:width].astype(np.float64)
        self.x = (self.x + 0.5) * self.pixel
        self.y = H - (self.y + 0.5) * self.pixel
        self.rgb = np.zeros((height, width, 3))
        self.alpha = np.zeros((height, width))

    def paint(self, color, mask):
        """color: 0..255, one number, three of them, or an array"""
        color = np.asarray(color, dtype=np.float64)
        if color.ndim == 2: color = color[..., None]
        m = mask[..., None]
        total = mask + self.alpha * (1.0 - mask)
        self.rgb = (color * m + self.rgb * (self.alpha * (1.0 - mask))[..., None]) / np.maximum(total, 1e-6)[..., None]
        self.alpha = total

    def image(self):
        a = np.dstack([self.rgb, self.alpha * 255.0])
        return Image.fromarray(np.clip(a + 0.5, 0, 255).astype(np.uint8), 'RGBA')


def few_colors(image, colors):
    """Like old graphics: no soft edges, and only some colors"""
    alpha = image.getchannel('A').point(lambda a: 255 if a >= 128 else 0)
    image = image.convert('RGB').quantize(colors, dither=Image.Dither.NONE).convert('RGB')
    image.putalpha(alpha)
    return image


def formula_body(width, retro):
    """An open racing car: the edge of the body, the dark inside, and a round wheel in front of the meter"""
    paint, inside = Layer(width), Layer(width)
    x, y, p = inside.x, inside.y, inside.pixel
    outer = 0.236 - 0.055 * (x / 0.5) ** 1.8
    thick = 0.018 + 0.055 * np.minimum(1.3, x / 0.5) ** 1.3
    inner = outer - thick

    # The body shines at its upper side
    t = np.clip((outer - y) / thick, 0.0, 1.0)
    shade = 0.38 + 0.62 * np.maximum(0.0, np.sin(np.pi * np.clip(0.95 * (1.0 - t) ** 0.8 + 0.1, 0.0, 1.0)))
    if retro: shade += 0.05 * (((x / p).astype(int) + (y / p).astype(int)) % 2)  # the original mixed its colors so
    paint.paint(255.0 * shade, (1.0 - smooth(outer, y, p)) * smooth(inner - 2.0 * p, y, p))
    shine = 0.0 if retro else 0.55 * np.exp(-((t - 0.28) / 0.08) ** 2)
    inside.paint(255.0, shine * (1.0 - smooth(outer, y, p)) * smooth(inner, y, p))

    # Carbon, darker below
    c = 0.0042
    weave = (np.floor(x / c) + np.floor(y / c)) % 4 < 2
    dark = (24.0 + 9.0 * weave + 5.0 * (x / c % 1.0)) * np.clip(1.25 - 3.2 * (0.19 - y), 0.5, 1.25)
    inside.paint(6.0, 1.0 - smooth(inner, y, p))
    inside.paint(dark, 1.0 - smooth(inner - 0.002, y, p))

    # Rivets
    for rx in (0.27, 0.34, 0.41, 0.48, 0.58, 0.70, 0.84):
        ry = 0.236 - 0.055 * (rx / 0.5) ** 1.8 - 0.018 - 0.055 * min(1.3, rx / 0.5) ** 1.3 - 0.013
        d = np.hypot(x - rx, y - ry)
        inside.paint(150.0, 1.0 - smooth(0.0032, d, p))
        inside.paint(70.0, 1.0 - smooth(0.0016, d, p))

    # The hood of the meter
    for i, grey in enumerate((16, 64, 50, 41, 35, 30)):
        edge = 0.212 - 0.0033 * i - 0.09 * (x / (0.215 - 0.002 * i)) ** 3.2
        inside.paint((grey, grey, grey + 2), (1.0 - smooth(edge, y, p)) * (1.0 - smooth(0.215 - 0.002 * i, x, p)))

    # A frame for the speed on the left and the gear on the right; see graphics/widecockpit.h
    def box(grey, w, h, radius):
        dx, dy = np.maximum(np.abs(x - 0.325) - w + radius, 0.0), np.maximum(np.abs(y - 0.072) - h + radius, 0.0)
        inside.paint(grey, 1.0 - smooth(radius, np.hypot(dx, dy), p))
    box(66.0, 0.047, 0.030, 0.006)
    box(36.0, 0.044, 0.027, 0.005)
    box((7, 15, 11), 0.042, 0.025, 0.004)

    # The wheel. What is inside of it is the board around the meter
    wy, ro, ri = -0.035, 0.239, 0.190
    r = np.hypot(x, (y - wy) / 0.97)
    t = np.clip((r - ri) / (ro - ri), 0.0, 1.0)
    light = 0.55 + 0.45 * np.clip((y - wy) / ro, 0.0, 1.0)
    grain = np.random.default_rng(3).normal(0.0, 9.0 if retro else 3.0, r.shape)
    inside.paint(5.0, (1.0 - smooth(ro + 0.002, r, p)) * smooth(ri - 0.002, r, p))
    inside.paint(36.0 + 72.0 * np.sin(np.pi * t) ** 1.4 * light + grain, (1.0 - smooth(ro, r, p)) * smooth(ri, r, p))
    return paint.image(), inside.image()


# Digits with 3x5 pixels, because a font is not readable in this size
PIXELS = {'0': (7, 5, 5, 5, 7), '1': (2, 6, 2, 2, 7), '2': (7, 1, 7, 4, 7), '3': (7, 1, 3, 1, 7), '4': (5, 5, 7, 1, 1),
          '5': (7, 4, 7, 1, 7), '6': (7, 4, 7, 5, 7), '7': (7, 1, 2, 2, 2), '8': (7, 5, 7, 5, 7), '9': (7, 5, 7, 1, 7), 'x': (0, 5, 2, 5, 0)}


def formula_meter(width, retro, large):
    """0 to 18000 rpm, from the left to the right"""
    s = 1 if retro else 2
    w, h = round(width * MW / W) * s, round(width * MH / W) * s
    u = w / MW
    image = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(image)
    d.fontmode = '1' if retro else 'L'
    yellow, red = (255, 225, 40, 255), (232, 30, 22, 255)

    def point(r, v):
        a = math.radians(174.0 - 168.0 * v / 18.0)
        return 0.5 * w + r * u * math.cos(a), h - r * u * math.sin(a)

    def half(r, color): d.ellipse((0.5 * w - r * u, h - r * u, 0.5 * w + r * u, h + r * u), fill=color)
    half(0.121, (74, 74, 77, 255))
    half(0.1165, (9, 9, 10, 255))
    line = lambda size: max(1, round(size * u))
    d.line([point(0.110, 16.0 + 0.05 * i) for i in range(41)], fill=red, width=line(0.009))
    for i in range(0, 37, 2 if large else 1):
        d.line([point(0.1145, 0.5 * i), point(0.105 if i % 4 == 0 else 0.110, 0.5 * i)], fill=red if i > 32 else yellow,
               width=line(0.0026 if i % 4 == 0 else 0.0014))
    for v in range(0, 19, 6 if large else 2):
        x, y = point(0.088 if large else 0.092, v)
        y = min(y, h - (4 if large else 0.009 * u))
        if large:
            pixel_text(d, x, y, str(v), yellow)
        else:
            d.text((x, y), str(v), font=ImageFont.truetype(FONT, int((0.0185 if retro else 0.0165) * u)), fill=yellow, anchor='mm')
    if not large:
        d.text((0.5 * w, h - 0.055 * u), 'x1000', font=ImageFont.truetype(FONT, int(0.0115 * u) + (2 if retro else 0)), fill=(190, 170, 60, 255), anchor='mm')
    return image if retro else image.resize((w // s, h // s), Image.LANCZOS)


def pixel_text(draw, x, y, text, color):
    """Centered, with digits of 3x5 pixels"""
    x = round(x - 2 * len(text) + 0.5)
    for c in text:
        for row in range(5):
            for column in range(3):
                if PIXELS[c][row] >> (2 - column) & 1: draw.point((x + column, round(y) - 2 + row), fill=color)
        x += 4


class Board:
    """Draws on the whole width, with the same units as the game"""

    def __init__(self, image, scale, retro):
        self.image, self.u, self.retro = image, scale, retro
        self.draw = ImageDraw.Draw(image)
        self.draw.fontmode = '1' if retro else 'L'

    def at(self, x, y): return self.image.width / 2 + x * self.u, self.image.height - y * self.u
    def width(self, size): return max(1, round(size * self.u))
    def box(self, x0, y0, x1, y1): return self.at(x0, y1) + self.at(x1, y0)

    def disc(self, x, y, r, color): self.draw.ellipse(self.box(x - r, y - r, x + r, y + r), fill=color)
    def line(self, points, size, color): self.draw.line([self.at(*p) for p in points], fill=color, width=self.width(size))

    def rect(self, x0, y0, x1, y1, radius, color):
        self.draw.rounded_rectangle(self.box(x0, y0, x1, y1), 0 if self.retro else radius * self.u, fill=color)

    def text(self, x, y, size, text, color):
        self.draw.text(self.at(x, y), text, font=ImageFont.truetype(FONT, max(6, int(size * self.u))), fill=color, anchor='mm')

    def gauge(self, x, y, r, an0, an1, maximum, step, minor, label, red=None, numbers=(), digits=(215, 215, 210, 255)):
        """numbers: where they are, or none"""
        white = (240, 240, 235, 255)

        def point(part, v):
            a = math.radians(an0 + (an1 - an0) * v / maximum)
            return x + part * r * math.sin(a), y + part * r * math.cos(a)
        self.disc(x, y, 1.07 * r, (5, 5, 5, 255))
        self.disc(x, y, 1.045 * r, (96, 96, 99, 255))
        self.disc(x, y, 0.985 * r, (10, 10, 11, 255))
        if red is not None: self.line([point(0.9, red + (maximum - red) * i / 30) for i in range(31)], 0.1 * r, (230, 25, 20, 255))
        for i in range(round(maximum / minor) + 1):
            v = i * minor
            major = abs(v / step - round(v / step)) < 0.001
            self.line([point(0.95, v), point(0.78 if major else 0.86, v)], (0.045 if major else 0.02) * r, white)
        for v in numbers:
            px, py = point(0.60 if not self.retro else 0.56, v)
            if self.retro: pixel_text(self.draw, *self.at(px, py), str(v), digits)
            else: self.text(px, py, (0.21 if maximum < 50 else 0.165) * r, str(v), digits)
        if label and not self.retro: self.text(x, y - (0.45 if not numbers else 0.36) * r, (0.36 if not numbers else 0.17) * r, label, (215, 215, 210, 255))


def wheel_shadow(layer):
    r = np.hypot(layer.x - 0.003, layer.y + 0.059)
    layer.paint(0.0, 0.5 * np.clip((0.258 - r) / 0.006, 0.0, 1.0) * np.clip((r - 0.212) / 0.006, 0.0, 1.0))


def both_halves(half, width, s, retro):
    """A board with the right half and its mirror image; s: drawn larger, for smooth edges"""
    image = Image.new('RGBA', (2 * width, half.height))
    image.paste(half, (width, 0))
    image.paste(ImageOps.mirror(half), (0, 0))
    return Board(image.resize((image.width * s, image.height * s), Image.BILINEAR) if s > 1 else image, width / W * s, retro)


def split(image, width, height):
    """The right half, and the left one as a mirror image"""
    image = image.resize((2 * width, height), Image.LANCZOS) if image.width > 2 * width else image
    return image.crop((width, 0, 2 * width, height)), ImageOps.mirror(image.crop((0, 0, width, height)))


def wheel_layer(width, radius=0.255):
    """An empty picture around the middle of a wheel, the distance from there, and the size of a pixel"""
    size = round(2.0 * radius * width / W)
    layer = Layer(size)
    p = 2.0 * radius / size
    y, x = np.mgrid[0:size, 0:size]
    layer.x, layer.y = (x + 0.5) * p - radius, radius - (y + 0.5) * p
    layer.rgb, layer.alpha = np.zeros((size, size, 3)), np.zeros((size, size))
    return layer, np.hypot(layer.x, layer.y), p


def with_mark(image, mask, color, retro):
    """After the reduction of the colors, so that the mark keeps its own"""
    if retro: image = few_colors(image, 6)
    mark = Image.fromarray((255.0 * mask).astype(np.uint8))
    image.paste(color, (0, 0), mark.point(lambda v: 255 if v >= 128 else 0) if retro else mark)
    return image


def f40_body(width, retro):
    """The front of the body, and a board that is covered with grey felt; the right half"""
    paint, inside = Layer(width), Layer(width)
    x, y, p = inside.x, inside.y, inside.pixel
    felt = np.random.default_rng(5).normal(0.0, 3.0, x.shape) if not retro else 3.0 * ((np.indices(x.shape).sum(0)) % 2)

    # Two fenders, and the low nose between them
    top = 0.212 + 0.034 * np.exp(-((x - 0.50) / 0.15) ** 2) - 0.03 * np.clip(x - 0.55, 0.0, 1.0)
    t = np.clip((top - y) / 0.05, 0.0, 1.0)
    shade = 0.50 + 0.50 * np.exp(-((t - 0.25) / 0.25) ** 2)
    if retro: shade = np.round(shade * 5.0) / 5.0
    board = 0.203 - 0.018 * (x / 0.5) ** 2.2
    paint.paint(255.0 * shade, (1.0 - smooth(top, y, p)) * smooth(board - 2.0 * p, y, p))
    if not retro: inside.paint(255.0, 0.45 * np.exp(-((t - 0.22) / 0.07) ** 2) * (1.0 - smooth(top, y, p)))

    edge = 0.045
    inside.paint(14.0, 1.0 - smooth(board + 0.0025, y, p))
    light = np.where(y > board - edge, 104.0 - 42.0 * (board - y) / edge, 58.0 - 90.0 * np.clip(board - edge - y, 0.0, 0.2))
    inside.paint(light + felt, 1.0 - smooth(board, y, p))
    inside.paint(26.0, 1.0 - smooth(max(0.0012, 0.5 * p), np.abs(y - board + edge), p))

    # The hood over the meters, and its dark inside
    half = 0.168
    hood = 0.226 - 0.05 * (x / half) ** 4
    inside.paint(12.0, (1.0 - smooth(hood + 0.002, y, p)) * (1.0 - smooth(half + 0.002, x, p)))
    inside.paint(np.clip(112.0 - 1900.0 * (hood - y), 62.0, 120.0) + felt, (1.0 - smooth(hood, y, p)) * (1.0 - smooth(half, x, p)))
    half -= 0.014
    inside.paint((13, 13, 14), (1.0 - smooth(0.199 - 0.05 * (x / half) ** 4, y, p)) * (1.0 - smooth(half, x, p)))

    if not retro: wheel_shadow(inside)
    return paint.image(), inside.image()


def f40_board(width, retro, large):
    """Both halves with all that is not felt"""
    s = 1 if retro else 2
    paint, half = f40_body(width, retro)
    if retro: paint, half = few_colors(paint, 6), few_colors(half, 14)
    b = both_halves(half, width, s, retro)
    orange = (255, 140, 40, 255)
    b.gauge(-0.064, 0.09, 0.057, -130, 130, 360, 60, 60 if large else 20, 'km/h', None, () if large else (0, 120, 240, 360) if retro else range(0, 361, 60), orange)
    b.gauge(0.064, 0.09, 0.057, -130, 130, 9, 1, 1 if retro else 0.5, 'x1000', 7.75, (2, 5, 8) if large else range(0, 10), orange)
    for i, label in enumerate(('TURBO', 'H2O', 'OIL')):
        gx, gy, r = 0.30 + 0.072 * i, 0.13, 0.026
        b.gauge(gx, gy, r, -130, 130, 10, 5, 5 if retro else 2.5, label, 8.5 if i == 0 else None)
        if i > 0:  # these two always show the same
            a = math.radians((-8, 14)[i - 1])
            b.line([(gx, gy), (gx + 0.8 * r * math.sin(a), gy + 0.8 * r * math.cos(a))], 0.0015, (255, 95, 25, 255))

    # Outlets for air
    for x in (-0.43, -0.30, 0.60, -0.60, 0.74):
        b.rect(x - 0.05, 0.104, x + 0.05, 0.146, 0.006, (12, 12, 13, 255))
        for i in range(4):
            y = 0.1385 - 0.009 * i
            b.line([(x - 0.044, y), (x + 0.044, y)], 0.0035, (58, 58, 60, 255))

    # The gate of the gears; its places are in cockpit.conf
    gx, gy = 0.372, 0.054
    plate = [(gx - 0.066, 0.0), (gx - 0.056, 0.097), (gx + 0.056, 0.097), (gx + 0.066, 0.0)]
    b.draw.polygon([b.at(*q) for q in plate], fill=(150, 152, 156, 255))
    b.line(plate, 0.0022, (215, 217, 220, 255))
    for i in (-1, 0, 1): b.line([(gx + 0.034 * i, gy - 0.026), (gx + 0.034 * i, gy + 0.026)], 0.0085, (18, 18, 19, 255))
    b.line([(gx - 0.034, gy), (gx + 0.034, gy)], 0.0085, (18, 18, 19, 255))

    return (paint,) + split(b.image, width, half.height)


def f40_wheel(width, retro):
    """Three spokes with holes. The game turns it"""
    ro, ri = 0.252, 0.217
    layer, r, p = wheel_layer(width)
    x, y = layer.x, layer.y
    grain = np.random.default_rng(7).normal(0.0, 0.0 if retro else 1.5, x.shape)
    for angle in (0.0, math.pi, -0.5 * math.pi):
        along, across = x * math.cos(angle) + y * math.sin(angle), y * math.cos(angle) - x * math.sin(angle)
        half = 0.017 + 0.010 * np.clip((along - 0.05) / 0.17, 0.0, 1.0)
        mask = (1.0 - smooth(half, np.abs(across), p)) * smooth(0.0, along, p) * (1.0 - smooth(ri + 0.005, along, p))
        for hole in (0.095, 0.13, 0.165): mask = mask * smooth(0.008, np.hypot(along - hole, across), p)
        layer.paint(32.0 + grain, mask)
    layer.paint(24.0 + grain, 1.0 - smooth(0.058, r, p))
    ring = (1.0 - smooth(ro, r, p)) * smooth(ri, r, p)
    t = np.clip((r - ri) / (ro - ri), 0.0, 1.0)
    layer.paint(20.0 + 46.0 * np.sin(np.pi * t) ** 1.5 + grain, ring)
    mark = np.maximum(ring * (1.0 - smooth(0.0075, np.abs(x), p)) * (y > 0.0), 1.0 - smooth(0.022, r, p))
    return with_mark(layer.image(), mark, (250, 200, 20, 255), retro)


def p928_body(width, retro):
    """A long bonnet with two round headlights, a board of leather, and doors with the Pasha pattern; the right half"""
    paint, inside = Layer(width), Layer(width)
    x, y, p = inside.x, inside.y, inside.pixel
    grain = np.random.default_rng(4).normal(0.0, 2.2, x.shape) if not retro else 2.5 * (np.indices(x.shape).sum(0) % 2)
    below = lambda edge: 1.0 - smooth(edge, y, p)
    warm = np.array([1.0, 0.97, 0.93])

    top = 0.214 - 0.030 * (x / 0.5) ** 2.4
    board = 0.196 - 0.040 * (x / 0.5) ** 2 + 0.20 * np.clip(x - 0.42, 0.0, 1.0) ** 1.5
    t = np.clip((top - y) / 0.06, 0.0, 1.0)
    shade = 0.62 + 0.38 * np.exp(-((t - 0.2) / 0.3) ** 2)
    if retro: shade = np.round(shade * 6.0) / 6.0
    else: shade = shade - 0.16 * np.exp(-((x - 0.17 - 0.25 * (0.214 - y)) / 0.004) ** 2)
    paint.paint(255.0 * shade, below(top) * smooth(board - 2.0 * p, y, p))

    # The headlights lie in the bonnet
    lx, ly, rx, ry = 0.365, 0.216, 0.060, 0.022
    light = np.hypot((x - lx) / rx, (y - ly) / ry)
    paint.paint(255.0 * np.clip(1.0 - 0.30 * light + 0.12 * (y - ly) / ry, 0.0, 1.0), np.clip((1.0 - light) * ry / p + 0.5, 0.0, 1.0))
    if not retro: inside.paint(255.0, 0.4 * np.exp(-((t - 0.2) / 0.08) ** 2) * below(top) * (light > 1.05))
    glass = np.hypot((x - lx) / (0.72 * rx), (y - ly - 0.002) / (0.60 * ry))
    inside.paint(40.0, np.clip((1.12 - glass) * 0.6 * ry / p + 0.5, 0.0, 1.0))
    inside.paint(np.dstack([c + 60.0 * (y - ly) / ry for c in (150.0, 165.0, 178.0)]), np.clip((1.0 - glass) * 0.6 * ry / p + 0.5, 0.0, 1.0))

    # The board, with a seam
    roll = 0.040
    inside.paint(8.0, below(board + 0.0025))
    lit = np.where(y > board - roll, 92.0 - 44.0 * (board - y) / roll + 30.0 * np.exp(-((board - y - 0.008) / 0.006) ** 2),
                   46.0 - 60.0 * np.clip(board - roll - y, 0.0, 0.3))
    inside.paint((lit + grain)[..., None] * warm, below(board))
    inside.paint(20.0, 1.0 - smooth(max(0.0012, 0.5 * p), np.abs(y - board + roll), p))
    if not retro: inside.paint(118.0, (1.0 - smooth(0.0008, np.abs(y - board + roll - 0.006), p)) * ((x / 0.0045 % 1.0) < 0.6))

    # Squares that get wider and narrower
    edge = x - 0.44 - 0.35 * (0.17 - y)
    a = 150.0 * x + 1.1 * np.sin(150.0 * x / 2.6)
    b = 225.0 * y + np.sin(150.0 * y / 1.9 + 18.0 * x)
    light = np.sin(a) * np.sin(b)
    light = (light > 0.0) * 1.0 if retro else np.clip(6.0 * light + 0.5, 0.0, 1.0)
    inside.paint((24.0 + 181.0 * light)[..., None] * np.array([1.0, 0.96, 0.86]), smooth(0.0, edge, p) * below(board - roll - 0.012))
    inside.paint(14.0, (1.0 - smooth(max(0.0016, 0.6 * p), np.abs(edge), p)) * below(board - roll - 0.012))

    # One wide oval around all meters
    def oval(w, h): return (np.abs(x / w) ** 3.0 + (np.maximum(y - 0.066, 0.0) / h) ** 2.6) ** (1.0 / 2.8)
    within = lambda value, size: np.clip((1.0 - value) * size / p + 0.5, 0.0, 1.0)
    outer = oval(0.222, 0.158)
    inside.paint(6.0, within(oval(0.225, 0.161), 0.15))
    inside.paint((np.clip(118.0 - 105.0 * (1.0 - outer), 44.0, 118.0) + grain)[..., None] * warm, within(outer, 0.15))
    inside.paint((15, 15, 16), within(oval(0.203, 0.130), 0.13))
    if not retro: wheel_shadow(inside)
    return paint.image(), inside.image()


def p928_board(width, retro, large):
    s = 1 if retro else 2
    paint, half = p928_body(width, retro)
    if retro: paint, half = few_colors(paint, 7), few_colors(half, 18)
    b = both_halves(half, width, s, retro)
    white, orange = (240, 240, 232, 255), (255, 90, 25, 255)
    b.gauge(-0.056, 0.09, 0.051, -130, 130, 280, 40, 40 if retro else 20, 'km/h', None, () if large else (0, 80, 160, 240) if retro else range(0, 281, 40), white)
    b.gauge(0.056, 0.09, 0.051, -130, 130, 7, 1, 1 if retro else 0.5, 'x1000', 6, (2, 4, 6) if large else range(0, 8), white)
    for x, label, angle in ((-0.137, 'FUEL', 35), (0.137, 'OIL', 10)):  # these always show the same
        b.gauge(x, 0.083, 0.029, -130, 130, 10, 5, 5 if retro else 2.5, label)
        a = math.radians(angle)
        b.line([(x, 0.083), (x + 0.024 * math.sin(a), 0.083 + 0.024 * math.cos(a))], 0.0014, orange)

    # Outlets for air
    for x, y in ((0.285, 0.132), (0.365, 0.132), (-0.325, 0.122)):
        b.rect(x - 0.034, y - 0.014, x + 0.034, y + 0.014, 0.004, (10, 10, 11, 255))
        for i in (-1, 0, 1): b.line([(x - 0.029, y + 0.007 * i), (x + 0.029, y + 0.007 * i)], 0.0025, (62, 62, 64, 255))

    # The pattern of the gears, painted on a plate; its places are in cockpit.conf
    gx, gy = 0.325, 0.05
    plate = [(gx - 0.072, 0.0), (gx - 0.060, 0.1), (gx + 0.060, 0.1), (gx + 0.072, 0.0)]
    b.draw.polygon([b.at(*q) for q in plate], fill=(30, 29, 28, 255))
    b.line(plate, 0.0022, (92, 90, 86, 255))
    for i in (-1, 0, 1): b.line([(gx + 0.034 * i, gy - 0.026), (gx + 0.034 * i, gy + 0.026)], 0.0035, (215, 215, 205, 255))
    b.line([(gx - 0.034, gy), (gx + 0.034, gy)], 0.0035, (215, 215, 205, 255))
    return (paint,) + split(b.image, width, half.height)


def p928_wheel(width, retro):
    """Four wide spokes, and a seam in the rim"""
    layer, r, p = wheel_layer(width)
    x, y = layer.x, layer.y
    ro, ri = 0.252, 0.218
    for angle in (-12, -168, -50, -130):
        a = math.radians(angle)
        along, across = x * math.cos(a) + y * math.sin(a), y * math.cos(a) - x * math.sin(a)
        half = 0.024 + 0.008 * np.clip(along / 0.2, 0.0, 1.0)
        layer.paint(38.0 - 14.0 * np.clip(np.abs(across) / 0.03, 0.0, 1.0),
                    (1.0 - smooth(half, np.abs(across), p)) * smooth(0.0, along, p) * (1.0 - smooth(ri + 0.005, along, p)))
    layer.paint(30.0, 1.0 - smooth(0.085, r, p))
    layer.paint(44.0, (1.0 - smooth(0.085, r, p)) * smooth(0.081, r, p))
    ring = (1.0 - smooth(ro, r, p)) * smooth(ri, r, p)
    layer.paint(20.0 + 50.0 * np.sin(np.pi * np.clip((r - ri) / (ro - ri), 0.0, 1.0)) ** 1.5, ring)
    if not retro: layer.paint(120.0, ring * (1.0 - smooth(0.0008, np.abs(r - ri - 0.006), p)) * ((np.arctan2(y, x) * 60.0 % 1.0) < 0.5))
    return with_mark(layer.image(), ring * (1.0 - smooth(0.0075, np.abs(x), p)) * (y > 0.0), (235, 235, 228, 255), retro)


def jeep_body(width, retro):
    """A flat bonnet, the frame of the windscreen, and a board of painted metal; the right half"""
    paint, inside = Layer(width), Layer(width)
    x, y, p = inside.x, inside.y, inside.pixel
    grain = np.random.default_rng(4).normal(0.0, 2.4, x.shape) if not retro else 2.5 * (np.indices(x.shape).sum(0) % 2)
    below = lambda edge: 1.0 - smooth(edge, y, p)
    box = lambda x0, x1, y0, y1: smooth(x0, x, p) * (1.0 - smooth(x1, x, p)) * smooth(y0, y, p) * (1.0 - smooth(y1, y, p))

    # The fenders are lower than the bonnet, which is raised in the middle
    fender = 0.214 - 0.05 * np.clip((x - 0.60) / 0.1, 0.0, 1.0) ** 2
    paint.paint(255.0 * np.where(y > fender - 0.006, 1.0, 0.62), below(fender) * smooth(0.37, x, p) * (1.0 - smooth(0.70, x, p)))
    bonnet = 0.231 - 0.007 * np.clip((x - 0.20) / 0.02, 0.0, 1.0) - 0.0035 * (x / 0.37) ** 4
    t = bonnet - y
    shade = 0.80 - 0.10 * t / 0.03 + 0.2 * np.exp(-(t / 0.004) ** 2) - 0.28 * np.exp(-((x - 0.21 - 0.3 * t) / 0.006) ** 2)
    if retro: shade = np.round(shade * 6.0) / 6.0
    paint.paint(255.0 * np.clip(shade, 0.0, 1.0), below(bonnet) * (1.0 - smooth(0.372, x, p)))
    paint.paint(107.0, (1.0 - smooth(0.003, np.abs(x - 0.372), p)) * below(0.224))
    inside.paint(22.0, box(0.322, 0.346, 0.208, 0.2335))  # what holds the bonnet
    inside.paint(120.0, box(0.327, 0.341, 0.2215, 0.2305))
    inside.paint(70.0, box(0.330, 0.338, 0.210, 0.221))

    # The windscreen can be folded down, so its frame has hinges
    board = 0.199
    inside.paint(12.0, below(board + 0.011))
    inside.paint(52.0 + grain + 46.0 * np.exp(-((board + 0.007 - y) / 0.0025) ** 2), below(board + 0.009))
    for hinge in (0.27, 0.55):
        inside.paint(20.0, box(hinge - 0.02, hinge + 0.02, board - 0.002, board + 0.016))
        inside.paint(95.0, box(hinge - 0.016, hinge + 0.016, board + 0.008, board + 0.013))
    inside.alpha *= 1.0 - below(board)

    shade = 0.66 - 0.9 * np.clip(board - y - 0.01, 0.0, 0.2) + 0.34 * np.exp(-((board - 0.005 - y) / 0.0035) ** 2)
    shade -= 0.30 * np.exp(-((board - 0.016 - y) / 0.002) ** 2)
    if retro: shade = np.round(shade * 8.0) / 8.0 + 0.03 * (np.indices(x.shape).sum(0) % 2)
    paint.paint(255.0 * np.clip(shade, 0.0, 1.0), below(board))
    for screw in (0.21, 0.455, 0.60, 0.74, 0.88):
        d = np.hypot(x - screw, y - 0.172)
        inside.paint(170.0, 1.0 - smooth(0.0036, d, p))
        if not retro: inside.paint(60.0, (1.0 - smooth(0.0008, np.abs(y - 0.172 - 0.5 * (x - screw)), p)) * (1.0 - smooth(0.003, d, p)))

    # The panel of the large meters, with a metal edge
    panel = lambda w, h: np.clip((1.0 - ((x / w) ** 7 + np.abs((y - 0.078) / h) ** 7) ** (1.0 / 7.0)) * 0.09 / p + 0.5, 0.0, 1.0)
    inside.paint(190.0, panel(0.176, 0.096))
    inside.paint((22, 22, 23), panel(0.171, 0.091))
    if not retro: wheel_shadow(inside)
    return paint.image(), inside.image()


def jeep_board(width, retro, large):
    s = 1 if retro else 2
    paint, half = jeep_body(width, retro)
    if retro: paint, half = few_colors(paint, 10), few_colors(half, 16)
    b = both_halves(half, width, s, retro)
    ink = (240, 232, 200, 255)
    b.gauge(-0.064, 0.087, 0.055, -130, 130, 160, 20, 20 if retro else 10, 'km/h', None, () if large else (0, 40, 80, 120, 160) if retro else range(0, 161, 20), ink)
    b.gauge(0.064, 0.087, 0.055, -130, 130, 5, 1, 1 if retro else 0.25, 'x1000', 4.5, (1, 4) if large else range(0, 6), ink)
    gx = 0.325
    for i, (label, angle) in enumerate((('FUEL', 30), ('H2O', -10), ('OIL', 8), ('VOLT', 15))):  # these always show the same
        x, a = gx - 0.099 + 0.066 * i, math.radians(angle)
        b.gauge(x, 0.144, 0.0265, -130, 130, 10, 5, 5 if retro else 2.5, label)
        b.line([(x, 0.144), (x + 0.022 * math.sin(a), 0.144 + 0.022 * math.cos(a))], 0.0013, (245, 240, 225, 255))

    # Knobs to pull, and a sign
    for x in (-0.44, -0.37, -0.30):
        b.disc(x, 0.135, 0.0125, (20, 20, 21, 255))
        b.disc(x - 0.002, 0.138, 0.006, (88, 88, 90, 255))
    b.rect(-0.445, 0.070, -0.295, 0.108, 0.003, (178, 176, 160, 255))
    b.rect(-0.441, 0.074, -0.299, 0.104, 0.002, (38, 38, 38, 255))
    if retro: pixel_text(b.draw, *b.at(-0.37, 0.089), '4x4', (210, 208, 190, 255))
    else:
        b.text(-0.37, 0.095, 0.011, '4 x 4', (210, 208, 190, 255))
        b.text(-0.37, 0.083, 0.0085, '2H   4H   N   4L', (210, 208, 190, 255))

    # The pattern of the gears; its places are in cockpit.conf. And the lever for four driven wheels
    gy = 0.05
    plate = [(gx - 0.064, 0.0), (gx - 0.054, 0.1), (gx + 0.054, 0.1), (gx + 0.064, 0.0)]
    b.draw.polygon([b.at(*q) for q in plate], fill=(28, 28, 29, 255))
    b.line(plate, 0.0022, (96, 96, 98, 255))
    for i in (-1, 0, 1): b.line([(gx + 0.034 * i, gy - 0.026), (gx + 0.034 * i, gy + 0.026)], 0.0035, (215, 215, 205, 255))
    b.line([(gx - 0.034, gy), (gx + 0.034, gy)], 0.0035, (215, 215, 205, 255))
    b.line([(gx + 0.115, 0.0), (gx + 0.104, 0.06)], 0.006, (150, 152, 156, 255))
    b.disc(gx + 0.104, 0.068, 0.0135, (150, 24, 20, 255))
    b.disc(gx + 0.1005, 0.072, 0.0045, (235, 140, 130, 255))
    return (paint,) + split(b.image, width, half.height)


def jeep_wheel(width, retro):
    """A thin rim, and three spokes of wire"""
    layer, r, p = wheel_layer(width)
    x, y = layer.x, layer.y
    ro, ri = 0.252, 0.229
    for angle in (-90, -15, 195):
        a = math.radians(angle)
        along, across = x * math.cos(a) + y * math.sin(a), y * math.cos(a) - x * math.sin(a)
        for wire in (-0.011, 0.0, 0.011):
            d = np.abs(across - wire)
            layer.paint(150.0 - 60.0 * np.clip(d / 0.004, 0.0, 1.0), (1.0 - smooth(0.0032, d, p)) * smooth(0.0, along, p) * (1.0 - smooth(ri + 0.005, along, p)))
    layer.paint(30.0, 1.0 - smooth(0.05, r, p))
    ring = (1.0 - smooth(ro, r, p)) * smooth(ri, r, p)
    layer.paint(20.0 + 54.0 * np.sin(np.pi * np.clip((r - ri) / (ro - ri), 0.0, 1.0)) ** 1.5, ring)
    return with_mark(layer.image(), ring * (1.0 - smooth(0.0075, np.abs(x), p)) * (y > 0.0), (235, 200, 40, 255), retro)


def metal(light, tone): return np.clip(light, 0.0, 1.0)[..., None] * 245.0 * np.array(tone)


BRASS = (1.0, 0.78, 0.36)


def tford_body(width, retro):
    """Two curved fenders, a narrow bonnet with the cap of the radiator, two lamps, and a board of wood; the right half"""
    paint, inside = Layer(width), Layer(width)
    x, y, p = inside.x, inside.y, inside.pixel
    rng = np.random.default_rng(4)
    below = lambda edge: 1.0 - smooth(edge, y, p)
    near = lambda value, half: 1.0 - smooth(half, np.abs(value), p)
    disc = lambda cx, cy, rx, ry: np.clip((1.0 - np.hypot((x - cx) / rx, (y - cy) / ry)) * min(rx, ry) / p + 0.5, 0.0, 1.0)

    # These cars are black, so the light on the paint has to be white
    fender = 0.222 - 1.98 * (x - 0.50) ** 2
    t, mask = fender - y, below(fender) * smooth(0.36, x, p) * (1.0 - smooth(0.66, x, p))
    paint.paint(255.0 * (0.45 + 0.55 * np.exp(-((t - 0.010) / 0.007) ** 2)), mask)
    inside.paint(255.0, (0.10 + 0.45 * np.exp(-((t - 0.009) / 0.004) ** 2)) * mask)
    bonnet = 0.209 - 0.030 * (x / 0.17) ** 1.6
    t, mask = bonnet - y, below(bonnet) * (1.0 - smooth(0.172, x, p))
    paint.paint(255.0 * np.clip(0.55 + 0.45 * np.exp(-(t / 0.010) ** 2) + 0.1 * (x < 0.09), 0.0, 1.0), mask)
    inside.paint(255.0, (0.08 + 0.38 * np.exp(-((t - 0.005) / 0.0035) ** 2)) * mask)
    inside.paint(metal(0.9 - 50.0 * x, BRASS), below(0.212) * near(x, 0.0035))
    for slot in (0.07, 0.085, 0.10, 0.115, 0.13): inside.paint(0.0, 0.5 * near(x - slot, 0.0016) * near(y - bonnet + 0.018, 0.008))

    # The radiator, with a thermometer in its cap
    inside.paint(metal(0.55 + 0.5 * np.exp(-((y - 0.2115) / 0.002) ** 2), BRASS), near(x, 0.06) * near(y - 0.2105, 0.0035))
    inside.paint(metal(0.5 + 0.5 * np.exp(-(x / 0.005) ** 2), BRASS), near(x, 0.007) * near(y - 0.2135, 0.0035))
    inside.paint(metal(0.55 + 0.45 * (y - 0.2135) / 0.012, BRASS), disc(0.0, 0.2265, 0.0125, 0.0125))
    inside.paint((236, 232, 214), disc(0.0, 0.2265, 0.0088, 0.0088))
    inside.paint((200, 30, 24), near(x, 0.0012) * near(y - 0.2245, 0.0045))

    # The lamps from behind
    lx, ly = 0.262, 0.208
    shine = np.exp(-(((x - lx + 0.008) / 0.010) ** 2 + ((y - ly - 0.008) / 0.009) ** 2))
    inside.paint(metal(0.35 + 0.75 * shine + 0.25 * (np.hypot((x - lx) / 0.026, (y - ly) / 0.024) > 0.86), BRASS), disc(lx, ly, 0.026, 0.024))
    inside.paint(metal(0.5 + 0.5 * np.exp(-((x - lx) / 0.003) ** 2), BRASS), disc(lx, ly + 0.0235, 0.006, 0.005))

    # Wood
    board = 0.180 - 0.012 * (x / 0.5) ** 2
    inside.alpha *= 1.0 - below(board)
    bend = sum(size * np.sin(x * f + y * f * 2.1 + rng.uniform(0.0, 6.0)) for f, size in ((5.3, 1.0), (13.1, 0.45), (31.0, 0.2)))
    light = 0.72 + 0.11 * (1.0 + np.sin(250.0 * y + 5.0 * bend + 2.5 * np.sin(3.1 * x))) + 0.02 * np.sin(260.0 * x + 9.0 * bend)
    light -= 1.3 * np.clip(board - 0.05 - y, 0.0, 0.2)
    light = np.round(7.0 * light) / 7.0 if retro else light + 0.03 * rng.normal(0.0, 1.0, (x.shape[0], 1))
    inside.paint(np.clip(light, 0.0, 1.1)[..., None] * np.array([148.0, 78.0, 36.0]), below(board))

    # Its edge, and what holds the windscreen
    edge = board + 0.004
    inside.paint(8.0, near(y - edge, 0.0062))
    inside.paint(metal(0.45 + 0.65 * np.exp(-((y - edge - 0.0012) / 0.0018) ** 2), BRASS), near(y - edge, 0.0048))
    for sx in (0.215, 0.49, 0.72):
        sy = 0.1845 - 0.012 * (sx / 0.5) ** 2
        inside.paint(metal(0.4 + 0.6 * np.exp(-((x - sx) / 0.004) ** 2), BRASS), near(x - sx, 0.009) * near(y - sy - 0.0005, 0.011))
        inside.paint(metal(0.63 - 70.0 * np.hypot(x - sx, y - sy), BRASS), disc(sx, sy, 0.0045, 0.0045))
    if not retro: wheel_shadow(inside)
    return paint.image(), inside.image()


def tford_board(width, retro, large):
    s = 1 if retro else 2
    paint, half = tford_body(width, retro)
    if retro: paint, half = few_colors(paint, 7), few_colors(half, 26)
    b = both_halves(half, width, s, retro)
    brass, dark, shine, ink = (206, 160, 70, 255), (128, 92, 34, 255), (255, 226, 150, 255), (40, 34, 26, 255)

    def meter(x, y, r, maximum, step, minor, label, numbers, red=None):
        """A light scale in a ring of brass"""
        def point(part, v):
            a = math.radians(-130.0 + 260.0 * v / maximum)
            return x + part * r * math.sin(a), y + part * r * math.cos(a)
        b.disc(x + 0.002, y - 0.003, 1.17 * r, (20, 14, 8, 255))
        b.disc(x, y, 1.15 * r, dark)
        b.disc(x - 0.001, y + 0.001, 1.11 * r, brass)
        b.disc(x - 0.0015, y + 0.0015, 1.05 * r, shine)
        b.disc(x, y, 1.02 * r, dark)
        b.disc(x, y, 0.98 * r, (238, 230, 206, 255))
        if red is not None: b.line([point(0.92, red + (maximum - red) * i / 20) for i in range(21)], 0.08 * r, (190, 40, 30, 255))
        for i in range(round(maximum / minor) + 1):
            v = i * minor
            major = abs(v / step - round(v / step)) < 0.001
            b.line([point(0.95, v), point(0.78 if major else 0.87, v)], (0.04 if major else 0.018) * r, ink)
        for v in numbers:
            if retro: pixel_text(b.draw, *b.at(*point(0.56, v)), str(v), ink)
            else: b.text(*point(0.60, v), (0.20 if maximum < 50 else 0.17) * r, str(v), ink)
        if not retro: b.text(x, y - 0.38 * r, 0.15 * r, label, ink)
    meter(-0.345, 0.088, 0.057, 80, 20 if large else 10, 10 if retro else 5, 'km/h', (20, 60) if large else (0, 20, 40, 60, 80) if retro else range(0, 81, 10))
    meter(0.325, 0.088, 0.057, 7, 1, 1 if retro else 0.5, 'x1000', (1, 6) if large else range(0, 8), 6.5)

    # The gate of the gears; its places are in cockpit.conf. There are only three, and reverse
    gx, gy = 0.455, 0.072
    for size, color in ((0.0, dark), (0.002, brass), (0.007, (177, 137, 60, 255))):
        b.rect(gx - 0.038 + size, gy - 0.056 + size, gx + 0.038 - size, gy + 0.056 - size, 0.006 - 0.3 * size, color)
    for i in (-1, 1): b.line([(gx + 0.017 * i, gy - 0.030), (gx + 0.017 * i, gy + 0.030)], 0.008, (24, 18, 12, 255))
    b.line([(gx - 0.017, gy), (gx + 0.017, gy)], 0.008, (24, 18, 12, 255))

    # An arc for the levers under the wheel. The left one is for the spark; the game draws the other one
    def polar(r, angle): return r * math.cos(math.radians(angle)), r * math.sin(math.radians(angle)) - 0.055
    b.line([polar(0.103, a) for a in range(25, 156, 3)], 0.009, dark)
    b.line([polar(0.1045, a) for a in range(25, 156, 3)], 0.005, brass)
    if not retro:
        for a in range(27, 154, 4): b.line([polar(0.099, a), polar(0.1075, a)], 0.0016, (70, 50, 20, 255))
    b.line([polar(0.05, 128), polar(0.142, 128)], 0.006, dark)
    b.line([polar(0.05, 128.7), polar(0.142, 128.7)], 0.003, shine)
    x, y = polar(0.147, 128)
    b.disc(x, y, 0.0115, (18, 16, 15, 255))
    b.disc(x - 0.003, y + 0.0035, 0.0038, (110, 106, 100, 255))
    return (paint,) + split(b.image, width, half.height)


def tford_wheel(width, retro):
    """A rim of wood, and four spokes of brass. The meters are beside it, so these can go everywhere"""
    layer, r, p = wheel_layer(width)
    x, y = layer.x, layer.y
    ro, ri = 0.252, 0.226
    for angle in (45, 135, -45, -135):
        a = math.radians(angle)
        along, across = x * math.cos(a) + y * math.sin(a), y * math.cos(a) - x * math.sin(a)
        half = 0.0065 + 0.004 * np.clip((along - 0.17) / 0.05, 0.0, 1.0)
        layer.paint(metal(0.45 + 0.6 * np.exp(-((across - 0.0015) / 0.0028) ** 2), BRASS),
                    (1.0 - smooth(half, np.abs(across), p)) * smooth(0.0, along, p) * (1.0 - smooth(ri + 0.006, along, p)))
    layer.paint(metal(0.8 - 10.0 * r, BRASS), 1.0 - smooth(0.04, r, p))
    ring = (1.0 - smooth(ro, r, p)) * smooth(ri, r, p)
    t = np.sin(np.pi * np.clip((r - ri) / (ro - ri), 0.0, 1.0)) ** 1.3
    grain = 0.05 * np.sin(1500.0 * r + 4.0 * np.sin(3.0 * np.arctan2(y, x)))
    layer.paint(np.clip(0.34 + 0.66 * t + grain, 0.0, 1.0)[..., None] * np.array([176.0, 98.0, 46.0]), ring)
    return with_mark(layer.image(), ring * (1.0 - smooth(0.0075, np.abs(x), p)) * (y > 0.0), (250, 214, 110, 255), retro)


def knob(width, size, retro):
    s = 1 if retro else 4
    n = round(size * width / W) * s
    image = Image.new('RGBA', (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(image)
    disc = lambda x, y, r, color: d.ellipse((n * (x - r), n * (y - r), n * (x + r) - 1, n * (y + r) - 1), fill=color)
    if not retro: disc(0.53, 0.54, 0.45, (0, 0, 0, 130))
    disc(0.5, 0.5, 0.44, (24, 24, 26, 255))
    disc(0.36, 0.34, 0.12, (125, 125, 130, 255))
    return image if retro else image.resize((n // s, n // s), Image.LANCZOS)


def save(car, part, variant, image):
    image.save('%s/cockpit%s%s.png' % (car, part, variant), optimize=True)


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'cars'))
    for name, width in VARIANTS:
        retro, large = name != '', name == '_retro_large'
        paint, inside = formula_body(width, retro)
        if retro: paint, inside = few_colors(paint, 7), few_colors(inside, 20)
        save('f1', '_paint', name, paint)
        save('f1', '', name, inside)
        save('f1', '_meter', name, formula_meter(width, retro, large))

        for car, board, wheel, size in (('ferrarif40', f40_board, f40_wheel, 0.036), ('porsche928', p928_board, p928_wheel, 0.040),
                                        ('jeep', jeep_board, jeep_wheel, 0.040), ('tford', tford_board, tford_wheel, 0.036)):
            paint, right, left = board(width, retro, large)
            save(car, '_paint', name, paint)
            save(car, '', name, right)
            save(car, '_left', name, left)
            save(car, '_wheel', name, wheel(width, retro))
            save(car, '_knob', name, knob(width, size, retro))


if __name__ == '__main__':
    main()
