#!/usr/bin/env python3
"""Draws the road signs: data/misc/signs.png, 8x4 pictures.

usage: tools/makesigns.py [FONT.ttf]
Row 1 and 2: the types in the order of SRoadSign::eType, then the back sides.
Row 3 and 4: speed limits from 30 to 140, recommended speeds 110, 130 and 170,
and the back side of a plate. Needs Pillow.
"""
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFont

CELL, SCALE = 256, 4
N = CELL * SCALE
FONT = sys.argv[1] if len(sys.argv) > 1 else '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'
RED, WHITE, BLACK, BLUE, GRAY, YELLOW = (205, 22, 28), (250, 250, 246), (18, 18, 20), (18, 82, 170), (120, 124, 128), (255, 200, 20)


def font(size): return ImageFont.truetype(FONT, int(size * N))


def p(*points): return [(x * N, y * N) for x, y in points]


def rounded(draw, points, r, color):
    """A convex shape with round corners"""
    points = p(*points)
    r *= N
    draw.polygon(points, fill=color)
    draw.line(points + points[:2], fill=color, width=int(2 * r), joint='curve')
    for x, y in points: draw.ellipse([x - r, y - r, x + r, y + r], fill=color)


def path(draw, points, width, color=BLACK, head=None):
    draw.line(p(*points), fill=color, width=int(width * N), joint='curve')
    for x, y in points:
        r = 0.5 * width
        draw.ellipse([(x - r) * N, (y - r) * N, (x + r) * N, (y + r) * N], fill=color)
    if head:
        (x0, y0), (x1, y1) = points[-2], points[-1]
        d = math.hypot(x1 - x0, y1 - y0)
        dx, dy = (x1 - x0) / d, (y1 - y0) / d
        draw.polygon(p((x1 + head * dx, y1 + head * dy), (x1 - 0.7 * head * dy, y1 + 0.7 * head * dx),
                       (x1 + 0.7 * head * dy, y1 - 0.7 * head * dx)), fill=color)


def arc(cx, cy, r, a0, a1, n=40):
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
             cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def diamond(symbol):
    """Yellow with a black line, like in the original Stunts"""
    im = Image.new('RGBA', (N, N))
    draw = ImageDraw.Draw(im)
    for size, r, color in ((0.455, 0.035, BLACK), (0.448, 0.03, YELLOW), (0.415, 0.022, BLACK), (0.393, 0.018, YELLOW)):
        rounded(draw, [(0.5, 0.5 - size), (0.5 + size, 0.5), (0.5, 0.5 + size), (0.5 - size, 0.5)], r, color)
    # The symbol, in the middle and as large as possible
    layer = Image.new('RGBA', (N, N))
    symbol(ImageDraw.Draw(layer))
    x0, y0, x1, y1 = layer.getbbox()
    cx, cy = 0.5 * (x0 + x1), 0.5 * (y0 + y1)
    alpha = layer.getchannel('A').load()
    reach = max(abs(x - cx) + abs(y - cy) for y in range(y0, y1, 4) for x in range(x0, x1, 4) if alpha[x, y] > 128)
    zoom = min(0.365 * N / reach, 1.9)
    layer = layer.transform((N, N), Image.AFFINE, (1 / zoom, 0, cx - 0.5 * N / zoom, 0, 1 / zoom, cy - 0.5 * N / zoom), Image.BICUBIC)
    im.alpha_composite(layer)
    return im


def mirrored(im): return im.transpose(Image.FLIP_LEFT_RIGHT)


def corner(draw): path(draw, [(0.57, 0.77), (0.57, 0.64)] + arc(0.42, 0.64, 0.15, 0, -62), 0.055, head=0.085)


def sharp(draw): path(draw, [(0.58, 0.77), (0.58, 0.585), (0.45, 0.585)], 0.06, head=0.095)


def double(draw):
    path(draw, [(0.56, 0.78), (0.56, 0.71), (0.45, 0.63), (0.45, 0.60), (0.54, 0.525), (0.54, 0.49)], 0.05, head=0.075)


def looping(draw):
    path(draw, [(0.29, 0.745), (0.50, 0.745)] + arc(0.51, 0.62, 0.125, 90, -250) + [(0.68, 0.745)], 0.045, head=0.06)


def jump(draw):
    draw.polygon(p((0.27, 0.77), (0.50, 0.77), (0.50, 0.63)), fill=BLACK)
    path(draw, [(0.50, 0.555), (0.57, 0.52), (0.64, 0.56), (0.675, 0.66)], 0.035, head=0.06)


def corkscrew(draw):
    points = [(0.29 + 0.36 * t / 60, 0.655 + 0.085 * math.sin(4 * math.pi * t / 60)) for t in range(61)]
    path(draw, points, 0.05, head=0.07)


def slalom(draw):
    path(draw, [(0.50 + 0.075 * math.sin(2 * math.pi * t / 40), 0.78 - 0.33 * t / 40) for t in range(41)], 0.045, head=0.06)
    draw.rectangle(p((0.34, 0.655), (0.44, 0.695)), fill=BLACK)
    draw.rectangle(p((0.57, 0.57), (0.65, 0.61)), fill=BLACK)


def danger(draw):
    draw.polygon(p((0.455, 0.42), (0.545, 0.42), (0.525, 0.65), (0.475, 0.65)), fill=BLACK)
    draw.ellipse(p((0.455, 0.68), (0.545, 0.77)), fill=BLACK)


def slippery(draw):
    rounded(draw, [(0.42, 0.52), (0.58, 0.52), (0.60, 0.60), (0.40, 0.60)], 0.012, BLACK)
    rounded(draw, [(0.45, 0.46), (0.55, 0.46), (0.57, 0.52), (0.43, 0.52)], 0.008, BLACK)
    for x in (0.43, 0.57):
        path(draw, [(x + 0.022 * math.sin(2.4 * math.pi * t / 30), 0.635 + 0.135 * t / 30) for t in range(31)], 0.028)


def chevron():
    """To the left, over the whole width"""
    im = Image.new('RGBA', (N, N))
    draw = ImageDraw.Draw(im)
    rounded(draw, [(0.03, 0.03), (0.97, 0.03), (0.97, 0.97), (0.03, 0.97)], 0.02, WHITE)
    rounded(draw, [(0.05, 0.05), (0.95, 0.05), (0.95, 0.95), (0.05, 0.95)], 0.02, RED)
    draw.polygon(p((0.62, 0.05), (0.90, 0.05), (0.52, 0.5), (0.90, 0.95), (0.62, 0.95), (0.20, 0.5)), fill=WHITE)
    return im


def back(shape=None):
    """The same shape as the front"""
    im = Image.new('RGBA', (N, N), GRAY + (255,))
    if shape: im.putalpha(shape.getchannel('A'))
    return im


def speed(value, limit):
    im = Image.new('RGBA', (N, N))
    draw = ImageDraw.Draw(im)
    text = str(value)
    draw.ellipse(p((0.02, 0.02), (0.98, 0.98)), fill=WHITE)
    draw.ellipse(p((0.035, 0.035), (0.965, 0.965)), fill=RED if limit else BLUE)
    if limit: draw.ellipse(p((0.15, 0.15), (0.85, 0.85)), fill=WHITE)
    size = 0.46 if len(text) < 3 else 0.36
    draw.text((0.5 * N, 0.5 * N), text, font=font(size), fill=BLACK if limit else WHITE, anchor='mm')
    return im


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    pictures = []
    for symbol in (corner, sharp, double): pictures += [diamond(symbol), mirrored(diamond(symbol))]
    pictures += [diamond(s) for s in (looping, jump, corkscrew, slalom, danger, slippery)]
    pictures += [chevron(), mirrored(chevron()), back(diamond(danger)), back()]
    pictures += [speed(v, True) for v in range(30, 150, 10)] + [speed(v, False) for v in (110, 130, 170)]
    pictures += [back(speed(30, True))]
    atlas = Image.new('RGBA', (8 * CELL, 4 * CELL))
    for i, picture in enumerate(pictures):
        cell = picture.resize((CELL, CELL), Image.LANCZOS)
        # Transparent pixels get the color of the edge, otherwise smaller versions have dark edges
        solid = Image.new('RGB', cell.size, WHITE)
        solid.paste(cell, mask=cell)
        atlas.paste(Image.merge('RGBA', (*solid.split(), cell.getchannel('A'))), (i % 8 * CELL, i // 8 * CELL))
    atlas.save('data/misc/signs.png', optimize=True)


if __name__ == '__main__':
    main()
