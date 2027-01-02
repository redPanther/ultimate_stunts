"""What the pictures of all cockpits are made of; see makecockpits.py"""
import math

import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageOps

FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'
W, H = 0.96, 0.24  # of the right half
VARIANTS = (('', 2048), ('_retro', 512), ('_retro_large', 256))  # and the width of the right half
CHROME = (0.95, 0.98, 1.02)

# Digits with 3x5 pixels, because a font is not readable in this size
PIXELS = {'0': (7, 5, 5, 5, 7), '1': (2, 6, 2, 2, 7), '2': (7, 1, 7, 4, 7), '3': (7, 1, 3, 1, 7), '4': (5, 5, 7, 1, 1),
          '5': (7, 4, 7, 1, 7), '6': (7, 4, 7, 5, 7), '7': (7, 1, 2, 2, 2), '8': (7, 5, 7, 5, 7), '9': (7, 5, 7, 1, 7), 'x': (0, 5, 2, 5, 0)}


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
        self.hand = (240, 240, 235, 255)  # the color of needles that never move
        self.gear = None

    def gate(self):
        """The gate of the gears has its own picture, because it slides out of the screen"""
        if self.gear is None: self.gear = Board(Image.new('RGBA', self.image.size), self.u, self.retro)
        return self.gear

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


def split(board, width, height):
    """The right half, the left one as a mirror image, and the right half of the gate, if there is one"""
    def small(b): return b.image.resize((2 * width, height), Image.LANCZOS) if b.image.width > 2 * width else b.image
    image, right = small(board), (width, 0, 2 * width, height)
    return image.crop(right), ImageOps.mirror(image.crop((0, 0, width, height))), small(board.gear).crop(right) if board.gear is not None else None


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


def metal(light, tone): return np.clip(light, 0.0, 1.0)[..., None] * 245.0 * np.array(tone)


class Parts(Layer):
    """The inside of a car, a layer for what has its paint, and shapes for both"""

    def __init__(self, width, retro, grain=2.3):
        super().__init__(width)
        self.body, self.retro = Layer(width), retro
        self.grain = 2.5 * (np.indices(self.x.shape).sum(0) % 2) if retro else np.random.default_rng(4).normal(0.0, grain, self.x.shape)

    def below(self, edge): return 1.0 - smooth(edge, self.y, self.pixel)
    def near(self, value, half): return 1.0 - smooth(half, np.abs(value), self.pixel)
    def disc(self, cx, cy, r): return 1.0 - smooth(r, np.hypot(self.x - cx, self.y - cy), self.pixel)
    def steps(self, light, number): return np.round(light * number) / number if self.retro else light

    def panel(self, cx, cy, half_w, half_h, radius):
        dx = np.maximum(np.abs(self.x - cx) - half_w + radius, 0.0)
        dy = np.maximum(np.abs(self.y - cy) - half_h + radius, 0.0)
        return 1.0 - smooth(radius, np.hypot(dx, dy), self.pixel)

    def tube(self, start, end, r):
        """The mask of a tube, and the light on it"""
        dx, dy = end[0] - start[0], end[1] - start[1]
        length = math.hypot(dx, dy)
        along = np.clip(((self.x - start[0]) * dx + (self.y - start[1]) * dy) / length ** 2, 0.0, 1.0)
        ex, ey = self.x - start[0] - along * dx, self.y - start[1] - along * dy
        side = (ey * dx - ex * dy) / length * (1 if dx >= 0 else -1) / r
        return 1.0 - smooth(r, np.hypot(ex, ey), self.pixel), 0.5 + 0.5 * np.exp(-((side - 0.35) / 0.4) ** 2) - 0.25 * (side < -0.4)

    def paint_body(self, light, mask, steps=6): self.body.paint(255.0 * np.clip(self.steps(light, steps), 0.0, 1.0), mask)

    def cut(self, mask):
        """What is painted on the body next is in front of this"""
        self.alpha *= 1.0 - mask

    def board(self, drawing, large, width, body_colors=9, colors=30):
        """Both halves with the things that drawing(board, large) adds"""
        paint, half = self.body.image(), self.image()
        if self.retro: paint, half = few_colors(paint, body_colors), few_colors(half, colors)
        b = both_halves(half, width, 1 if self.retro else 2, self.retro)
        drawing(b, large)
        return (paint,) + split(b, width, half.height)


def gear_pattern(b, x, y, plate, line, gears):
    """A plate with the pattern of the gears; its places are in cockpit.conf"""
    b = b.gate()
    points = [(x - 0.064, 0.0), (x - 0.054, 0.1), (x + 0.054, 0.1), (x + 0.064, 0.0)]
    b.draw.polygon([b.at(*q) for q in points], fill=plate)
    b.line(points, 0.0022, tuple(min(255, v + 70) for v in plate[:3]) + (255,))
    for i in (-1, 0, 1): b.line([(x + 0.034 * i, y - (0.026 if i < 1 or gears > 4 else 0.0)), (x + 0.034 * i, y + 0.026)], 0.0035, line)
    b.line([(x - 0.034, y), (x + 0.034, y)], 0.0035, line)


def spokes(layer, r, p, angles, half0, half1, inner, color, holes=(), hole=0.008):
    """color: a function of the distance from the middle of a spoke"""
    for angle in angles:
        a = math.radians(angle)
        along, across = layer.x * math.cos(a) + layer.y * math.sin(a), layer.y * math.cos(a) - layer.x * math.sin(a)
        mask = (1.0 - smooth(half0 + (half1 - half0) * np.clip(along / 0.2, 0.0, 1.0), np.abs(across), p)) * smooth(0.0, along, p) * (1.0 - smooth(inner + 0.005, along, p))
        for h in holes: mask = mask * smooth(hole, np.hypot(along - h, across), p)
        layer.paint(color(np.abs(across)), mask)


def rim(layer, r, p, inner, dark=20.0, light=52.0, outer=0.252):
    ring = (1.0 - smooth(outer, r, p)) * smooth(inner, r, p)
    layer.paint(dark + light * np.sin(np.pi * np.clip((r - inner) / (outer - inner), 0.0, 1.0)) ** 1.4, ring)
    return ring


def mark_on_top(layer, ring, p, half): return ring * (1.0 - smooth(half, np.abs(layer.x), p)) * (layer.y > 0.0)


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
