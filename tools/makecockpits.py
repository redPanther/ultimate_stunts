#!/usr/bin/env python3
"""Draws the cockpits that fill the whole width of the screen, also of wide ones.

usage: tools/makecockpits.py [FONT.ttf]
Every cockpit has three pictures. The game draws them in this order, and then the needle, speed and gear:
- _paint.png: what has the paint of the car, in white and grey
- .png: everything else. Only the right half; the left one is its mirror image
- _meter.png: the engine speed
And all of them again for the style of 1990: _retro with few colors, and _retro_large with the pixels of the
original game. The sizes have to fit to graphics/widecockpit.h. They are fractions of the width of a picture with
4:3, x from the middle and y from the lower edge. Needs Pillow and numpy.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

FONT = sys.argv[1] if len(sys.argv) > 1 else '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'
W, H = 0.96, 0.24  # of the right half
MW, MH = 0.27, 0.135  # of the meter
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
            x = round(x - 2 * len(str(v)) + 0.5)
            for c in str(v):
                for row in range(5):
                    for column in range(3):
                        if PIXELS[c][row] >> (2 - column) & 1: d.point((x + column, round(y) - 2 + row), fill=yellow)
                x += 4
        else:
            d.text((x, y), str(v), font=ImageFont.truetype(FONT, int((0.0185 if retro else 0.0165) * u)), fill=yellow, anchor='mm')
    if not large:
        d.text((0.5 * w, h - 0.055 * u), 'x1000', font=ImageFont.truetype(FONT, int(0.0115 * u) + (2 if retro else 0)), fill=(190, 170, 60, 255), anchor='mm')
    return image if retro else image.resize((w // s, h // s), Image.LANCZOS)


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'cars'))
    for name, width in VARIANTS:
        retro = name != ''
        paint, inside = formula_body(width, retro)
        meter = formula_meter(width, retro, name == '_retro_large')
        if retro: paint, inside = few_colors(paint, 7), few_colors(inside, 20)
        for part, image in (('_paint', paint), ('', inside), ('_meter', meter)):
            image.save('f1/cockpit%s%s.png' % (part, name), optimize=True)


if __name__ == '__main__':
    main()
