#!/usr/bin/env python3
"""Makes the ground of tracks in winter: data/textures/snow1.jpg.

It has the size of grass2.jpg, which it replaces, and its sides fit together. Needs numpy and Pillow.
"""
import os

import numpy as np
from PIL import Image

SIZE = 512


def noise(rng, smallest, largest):
    """Random waves with lengths between these, in pixels; from about -1 to 1"""
    f = np.fft.fftfreq(SIZE)
    r = np.hypot(*np.meshgrid(f, f))
    with np.errstate(divide='ignore'):
        waves = np.where((r > 1 / largest) & (r < 1 / smallest), 1 / r, 0)
    n = np.real(np.fft.ifft2(np.fft.fft2(rng.normal(size=(SIZE, SIZE))) * waves))
    return n / n.std() / 2


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    rng = np.random.default_rng(12)
    height = noise(rng, 40, 300) + 0.10 * noise(rng, 6, 40)
    # The light comes from the side, so that the ground isn't just white. The colors look dark here, but
    # the sun makes everything brighter in the game.
    light = np.roll(height, 3, 1) - np.roll(height, -3, 1)
    light = light / light.std()
    shade = 0.55 + 0.10 * light + 0.07 * noise(rng, 2, 6) + 0.05 * noise(rng, 100, 500)
    shade = np.clip(shade, 0, 1)[..., None]
    picture = np.array([134, 150, 178]) * (1 - shade) + np.array([198, 205, 216]) * shade
    picture += (rng.random((SIZE, SIZE, 1)) > 0.997) * 12  # some crystals
    filename = 'data/textures/snow1.jpg'
    Image.fromarray(np.clip(picture + 0.5, 0, 255).astype(np.uint8)).save(filename, quality=90)
    print(filename, os.path.getsize(filename) // 1024, 'kB, average', picture.mean(axis=(0, 1)).round())


if __name__ == '__main__':
    main()
