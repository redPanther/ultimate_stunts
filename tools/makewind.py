#!/usr/bin/env python3
"""Synthesises the sound of the wind at high speeds: data/environment/wind.wav.

It repeats without a gap, because it's a sum of whole periods. Needs numpy.
"""
import os
import wave

import numpy as np

RATE, SECONDS = 22050, 5


def noise(rng, shape):
    """Periodic noise with a given spectrum"""
    n = RATE * SECONDS
    f = np.fft.rfftfreq(n, 1.0 / RATE)
    spectrum = shape(np.maximum(f, 1e-3)) * np.exp(2j * np.pi * rng.random(len(f)))
    spectrum[0] = 0.0
    x = np.fft.irfft(spectrum, n)
    return x / np.sqrt(np.mean(x * x))


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    rng = np.random.default_rng(1)
    # A deep roar and a softer hiss, both with slow gusts
    roar = noise(rng, lambda f: (f / 90.0) / (1.0 + (f / 180.0) ** 2) ** 1.2)
    hiss = noise(rng, lambda f: (f / 700.0) ** 2 / (1.0 + (f / 1100.0) ** 2) ** 2)
    gusts = noise(rng, lambda f: np.where(f < 1.6, 1.0, 0.0))
    x = roar * (1.0 + 0.18 * gusts) + 0.35 * hiss * (1.0 + 0.3 * np.roll(gusts, RATE))
    x *= 0.8 / np.max(np.abs(x))
    with wave.open('data/environment/wind.wav', 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes((x * 32767).astype('<i2').tobytes())


if __name__ == '__main__':
    main()
