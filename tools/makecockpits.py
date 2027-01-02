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
          '5': (7, 4, 7, 1, 7), '6': (7, 4, 7, 5, 7), '7': (7, 1, 2, 2, 2), '8': (7, 5, 7, 5, 7), '9': (7, 5, 7, 1, 7)}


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

    # The shadow of the wheel
    if not retro:
        r = np.hypot(x - 0.003, y + 0.059)
        inside.paint(0.0, 0.5 * np.clip((0.258 - r) / 0.006, 0.0, 1.0) * np.clip((r - 0.212) / 0.006, 0.0, 1.0))
    return paint.image(), inside.image()


def f40_board(width, retro, large):
    """Both halves with all that is not felt"""
    s = 1 if retro else 2
    paint, half = f40_body(width, retro)
    if retro: paint, half = few_colors(paint, 6), few_colors(half, 14)
    image = Image.new('RGBA', (2 * width, half.height))
    image.paste(half, (width, 0))
    image.paste(ImageOps.mirror(half), (0, 0))
    b = Board(image.resize((image.width * s, image.height * s), Image.BILINEAR) if s > 1 else image, width / W * s, retro)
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

    image = b.image.resize((2 * width, half.height), Image.LANCZOS) if s > 1 else b.image
    return paint, image.crop((width, 0, 2 * width, half.height)), ImageOps.mirror(image.crop((0, 0, width, half.height)))


def f40_wheel(width, retro):
    """Three spokes with holes. The game turns it"""
    radius, ro, ri = 0.255, 0.252, 0.217
    size = round(2.0 * radius * width / W)
    layer = Layer(size)
    p = 2.0 * radius / size
    y, x = np.mgrid[0:size, 0:size]
    x, y = (x + 0.5) * p - radius, radius - (y + 0.5) * p
    layer.rgb, layer.alpha = np.zeros((size, size, 3)), np.zeros((size, size))
    r = np.hypot(x, y)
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
    image = few_colors(layer.image(), 6) if retro else layer.image()
    yellow = np.maximum(ring * (1.0 - smooth(0.0075, np.abs(x), p)) * (y > 0.0), 1.0 - smooth(0.022, r, p))
    mark = Image.fromarray((255.0 * yellow).astype(np.uint8))
    if retro: mark = mark.point(lambda v: 255 if v >= 128 else 0)
    image.paste((250, 200, 20, 255), (0, 0), mark)
    return image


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

        paint, right, left = f40_board(width, retro, large)
        save('ferrarif40', '_paint', name, paint)
        save('ferrarif40', '', name, right)
        save('ferrarif40', '_left', name, left)
        save('ferrarif40', '_wheel', name, f40_wheel(width, retro))
        save('ferrarif40', '_knob', name, knob(width, 0.036, retro))


if __name__ == '__main__':
    main()
