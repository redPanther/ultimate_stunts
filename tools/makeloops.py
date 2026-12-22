#!/usr/bin/env python3
"""Makes the sounds of the engines repeat without a click.

usage: tools/makeloops.py FILE.wav...
Looks for the place near the end that is most similar to the beginning, and fades from
there into the beginning. Files that already repeat well are not changed. Needs numpy.
"""
import sys
import wave

import numpy as np


def quality(d, end, n):
    """How similar are the samples after "end" to the beginning? 1.0 = equal"""
    a, b = d[:n], d[end:end + n]
    return np.dot(a, b) / (np.sqrt(np.dot(a, a) * np.dot(b, b)) + 1e-9)


def main():
    for name in sys.argv[1:]:
        with wave.open(name) as w:
            parameters = w.getparams()
            assert parameters.sampwidth == 2 and parameters.nchannels == 1, name
            d = np.frombuffer(w.readframes(parameters.nframes), '<i2').astype(float)
        n = int(0.05 * parameters.framerate)
        jump = abs(d[0] - d[-1]) / np.sqrt(np.mean(np.diff(d) ** 2))
        if jump < 2.5:
            print(name, 'is fine (%.1f)' % jump)
            continue
        # The new end, in the last third of the sound
        ends = range(2 * len(d) // 3, len(d) - n)
        end = max(ends, key=lambda e: quality(d, e, n))
        q = quality(d, end, n)
        # The end of the loop fades into what comes before the beginning: the beginning
        # itself gets the part after "end" and fades to its own sound
        t = np.linspace(0.0, 1.0, n)
        out = d[:end].copy()
        # Similar sounds add up linearly, different ones by their energy
        a, b = (t, 1 - t) if q > 0.5 else (np.sin(0.5 * np.pi * t), np.cos(0.5 * np.pi * t))
        out[:n] = a * d[:n] + b * d[end:end + n]
        with wave.open(name, 'wb') as w:
            w.setparams(parameters)
            w.writeframes(np.clip(out, -32768, 32767).astype('<i2').tobytes())
        print('%s: %d -> %d samples, similarity %.2f' % (name, len(d), end, q))


if __name__ == '__main__':
    main()
