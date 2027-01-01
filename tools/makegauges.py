#!/usr/bin/env python3
"""Draws the round meters of the dashboards that don't have a good photo.

usage: tools/makegauges.py [FONT.ttf]
The scales have to belong to the values analog_*_an0, an1 and max in data/cars/*.conf.
Leave the area below the middle free: the game draws the gear there. Needs Pillow.
"""
import math
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

SIZE = 512
S = 3 * SIZE  # drawn larger, for smooth edges
C = S / 2
FONT = sys.argv[1] if len(sys.argv) > 1 else '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'

STYLES = {
    'classic': dict(face=(222, 209, 186), edge=(186, 171, 147), ink=(28, 26, 24), rim='black', red=(196, 30, 22)),
    'black': dict(face=(30, 31, 35), edge=(12, 12, 14), ink=(238, 238, 232), rim='chrome', red=(226, 44, 34)),
    'smiths': dict(face=(46, 42, 44), edge=(22, 20, 22), ink=(236, 228, 206), rim='chrome', red=(214, 60, 40)),
    'race': dict(face=(10, 10, 10), edge=(0, 0, 0), ink=(255, 222, 0), rim='yellow', red=(255, 50, 30)),
}


def font(size): return ImageFont.truetype(FONT, int(size * C))


def polar(angle, r): return C + r * C * math.sin(math.radians(angle)), C - r * C * math.cos(math.radians(angle))


def disc(draw, r, color): draw.ellipse([C - r * C, C - r * C, C + r * C, C + r * C], fill=color)


def gradient(inner, outer, power=2.0):
    """From the middle to the edge"""
    small = Image.new('RGB', (128, 128))
    small.putdata([tuple(int(a + (b - a) * min(1.0, math.hypot(x - 63.5, y - 63.5) / 64) ** power)
                         for a, b in zip(inner, outer)) for y in range(128) for x in range(128)])
    return small.resize((S, S), Image.BICUBIC)


def rim(kind):
    """A ring that shines at the top left"""
    ring = Image.new('RGB', (S, S))
    draw = ImageDraw.Draw(ring)
    dark, light = {'black': (8, 74), 'chrome': (70, 250), 'yellow': (0, 0)}[kind]
    for a in range(0, 360):
        shine = max(0.0, math.cos(math.radians(a + 45))) ** 2 + 0.45 * max(0.0, math.cos(math.radians(a - 150))) ** 6
        v = int(dark + (light - dark) * min(1.0, shine))
        color = (255, 222, 0) if kind == 'yellow' else (v, v, min(255, v + 4))
        draw.pieslice([0, 0, S, S], a - 90.6, a - 89.0 + 0.6, fill=color)
    return ring.filter(ImageFilter.GaussianBlur(S / 200))


def gauge(filename, style, an0, an1, maximum, step, minor, title, unit, red=None, factor=1.0):
    """maximum, step and red are in the unit of the scale; factor: from these to the numbers on it"""
    st = STYLES[style]
    image = rim(st['rim'])
    face = gradient(st['face'], st['edge'])
    mask = Image.new('L', (S, S))
    disc(ImageDraw.Draw(mask), 0.905 if st['rim'] != 'yellow' else 0.965, 255)
    shadow = Image.new('L', (S, S))
    disc(ImageDraw.Draw(shadow), 0.93, 200)
    image = Image.composite(Image.new('RGB', (S, S), (0, 0, 0)), image, shadow)
    image.paste(face, mask=mask)
    draw = ImageDraw.Draw(image)

    angle = lambda v: an0 + (an1 - an0) * v / maximum
    if red is not None:
        a, b = angle(red), angle(maximum)
        box = [C - 0.87 * C, C - 0.87 * C, C + 0.87 * C, C + 0.87 * C]
        draw.arc(box, a - 90, b - 90, fill=st['red'], width=int(0.085 * C))

    n = int(maximum / minor + 0.001)
    for i in range(n + 1):
        v = i * minor
        major = abs(v / step - round(v / step)) < 0.001
        a = angle(v)
        draw.line([polar(a, 0.87), polar(a, 0.755 if major else 0.81)], fill=st['ink'],
                  width=int((0.024 if major else 0.011) * C))
        if major:
            label = '%g' % round(v * factor, 2)
            f = font(0.17 if len(label) < 3 else 0.135)
            draw.text(polar(a, 0.625), label, font=f, fill=st['ink'], anchor='mm')
    draw.text((C, C - 0.36 * C), title, font=font(0.12), fill=st['ink'], anchor='mm')
    if unit: draw.text((C, C - 0.235 * C), unit, font=font(0.085), fill=st['ink'], anchor='mm')

    # A soft reflection of the glass
    glass = Image.new('L', (S, S))
    ImageDraw.Draw(glass).ellipse([0.12 * S, 0.02 * S, 0.88 * S, 0.52 * S], fill=26)
    glass = ImageChops.multiply(glass.filter(ImageFilter.GaussianBlur(S / 60)), mask)
    image.paste((255, 255, 255), mask=glass)

    alpha = Image.new('L', (S, S))
    disc(ImageDraw.Draw(alpha), 0.992, 255)
    image.putalpha(alpha)
    image.resize((SIZE, SIZE), Image.LANCZOS).save(filename, optimize=True)


KMH, MPH, RPM = 3.6, 2.23694, 30.0 / math.pi / 1000.0


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'cars'))
    gauge('generic/vel.png', 'classic', -160, 160, 85 * KMH, 50, 10, 'km/h', '')
    for name, limit, step, minor, red in (('generic/rpm', 950, 1, 0.25, 8), ('ferrarispider/rpm', 950, 1, 0.25, 8),
                                          ('generic/rpm_electric', 1700, 2, 0.5, 14), ('generic/rpm_buggy', 850, 1, 0.25, 7),
                                          ('generic/rpm_diesel', 720, 1, 0.25, 6)):
        gauge(name + '.png', 'classic', -160, 160, limit * RPM, step, minor, 'RPM', 'x 1000', red)
    gauge('countach/tacho.png', 'black', -220, 50, 92.2 * KMH, 40, 10, 'km/h', '')
    gauge('countach/rpm.png', 'black', -210, 30, 903 * RPM, 1, 0.25, 'RPM', 'x 1000', 7.5)
    gauge('db4gt/tacho.png', 'smiths', -125, 135, 83 * MPH, 20, 5, 'MPH', '')
    gauge('db4gt/rpm.png', 'smiths', -120, 135, 682 * RPM, 1, 0.25, 'RPM', 'x 100', 5.8, 10)
    gauge('frazernash/tacho.png', 'smiths', 20, 330, 46 * KMH, 20, 5, 'km/h', '')
    gauge('frazernash/rpm.png', 'smiths', 30, 330, 665 * RPM, 1, 0.25, 'RPM', 'x 100', None, 10)
    gauge('f1/vel.png', 'race', -160, 160, 400, 50, 10, 'km/h', '')
    gauge('f1/rpm.png', 'race', -160, 160, 1900 * RPM, 2, 0.5, 'RPM', 'x 1000', 16)


if __name__ == '__main__':
    main()
