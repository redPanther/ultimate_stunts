#!/usr/bin/env python3
"""
Makes the files in data/sounds: impacts on different materials, electric cars, and the sounds
of the style of 1990. Those of 1990 are made like in the sound cards of that time
("AdLib"): two oscillators, of which one changes the phase of the other one, few
different volumes and a low sample rate.

Needs numpy. The result is always the same: python3 tools/make_sounds.py
"""

import math
import os
import wave

import numpy as np

RATE = 22050
FOLDER = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'sounds')


def seconds(length):
	return np.arange(int(length * RATE)) / RATE


def save(name, sound, peak):
	sound = sound * peak / np.max(np.abs(sound))
	with wave.open(os.path.join(FOLDER, name + '.wav'), 'wb') as f:
		f.setnchannels(1)
		f.setsampwidth(2)
		f.setframerate(RATE)
		f.writeframes(np.round(32767 * sound).astype('<i2').tobytes())


def lowpass(sound, frequency):
	"""Without any phase shift, also for loops"""
	spectrum = np.fft.rfft(sound)
	f = np.fft.rfftfreq(len(sound), 1.0 / RATE)
	return np.fft.irfft(spectrum / np.sqrt(1.0 + (f / frequency) ** 4), len(sound))


def fade_out(sound, length=0.02):
	n = int(length * RATE)
	sound = sound.copy()
	sound[-n:] *= np.linspace(1.0, 0.0, n)
	return sound


def loop(sound, overlap):
	"""The end is mixed into the beginning"""
	n = int(overlap * RATE)
	ramp = np.sqrt(np.linspace(0.0, 1.0, n))
	ret = sound[:-n].copy()
	ret[:n] = ret[:n] * ramp + sound[-n:] * ramp[::-1]
	return ret


def drive(sound, amount):
	"""Louder, but not higher"""
	return np.tanh(amount * sound / np.max(np.abs(sound)))


def boom(t, start, end, decay):
	"""A low tone that gets lower"""
	frequency = end + (start - end) * np.exp(-t / (0.4 * decay))
	return np.sin(2.0 * math.pi * np.cumsum(frequency) / RATE) * np.exp(-t / decay)


"""
Impacts of today: a few resonances, noise and small pieces
"""


def pieces(rng, t, number, spread, low, high, decay):
	ret = np.zeros(len(t))
	for _ in range(number):
		start = rng.exponential(spread)
		s = t - start
		on = s > 0.0
		ret[on] += rng.uniform(0.2, 1.0) * math.exp(-start / spread) * np.sin(2.0 * math.pi * rng.uniform(low, high) * s[on]) * np.exp(-s[on] / decay)
	return ret


def impact_stone():
	rng, t = np.random.default_rng(1), seconds(0.7)
	noise = lowpass(rng.normal(size=len(t)), 4200.0) * np.exp(-t / 0.055)
	return fade_out(0.8 * boom(t, 160.0, 70.0, 0.07) + 1.5 * noise + 0.6 * pieces(rng, t, 45, 0.16, 900.0, 3800.0, 0.007))


def impact_wood():
	rng, t = np.random.default_rng(2), seconds(0.6)
	ret = 0.5 * boom(t, 130.0, 80.0, 0.06)
	for start, volume in ((0.0, 1.0), (0.035, 0.5), (0.085, 0.35), (0.15, 0.2)): # it breaks
		s = t - start
		on = s >= 0.0
		for frequency, decay, part in ((215, 0.050, 1.0), (490, 0.035, 0.8), (835, 0.024, 0.6), (1370, 0.014, 0.45), (2240, 0.008, 0.3)):
			ret[on] += volume * part * np.sin(2.0 * math.pi * frequency * rng.uniform(0.93, 1.07) * s[on]) * np.exp(-s[on] / decay)
	return fade_out(ret + 0.25 * lowpass(rng.normal(size=len(t)), 3500.0) * np.exp(-t / 0.02))


def impact_soft():
	rng, t = np.random.default_rng(3), seconds(0.5)
	earth = lowpass(lowpass(rng.normal(size=len(t)), 700.0), 1100.0)
	return fade_out(boom(t, 150.0, 62.0, 0.11) + 1.6 * earth * np.exp(-t / 0.09))


def impact_metal():
	"""
	The body of a car: a dull thump, and sheet metal that gets a dent. The tones don't change their height and are
	damped quickly; otherwise it sounds like a bell, or a weapon in a space film.
	"""
	rng, t = np.random.default_rng(14), seconds(0.5)
	ret = 0.9 * np.sin(2.0 * math.pi * 82.0 * t) * np.exp(-t / 0.070)
	for start, volume in ((0.0, 1.0), (0.028, 0.45), (0.071, 0.28), (0.13, 0.12)): # it gives way in some steps
		s = t - start
		on = s >= 0.0
		for frequency, decay, part in ((118, 0.055, 0.7), (187, 0.055, 0.9), (263, 0.050, 1.0), (344, 0.046, 0.95),
			(471, 0.040, 0.8), (622, 0.034, 0.65), (853, 0.027, 0.5), (1240, 0.018, 0.35)):
			phase = rng.uniform(0.0, 2.0 * math.pi)
			ret[on] += volume * part * np.sin(2.0 * math.pi * frequency * rng.uniform(0.95, 1.05) * s[on] + phase) * np.exp(-s[on] / decay)
		crunch = lowpass(rng.normal(size=len(t)), 1900.0)
		ret[on] += 2.6 * volume * crunch[on] * np.exp(-s[on] / 0.022)
	attack = np.minimum(1.0, t / 0.002)
	return fade_out(lowpass(ret * attack, 3000.0), 0.05)


"""
1990
"""


def old_card(sound, step=2, levels=64):
	"""Few samples and few volumes"""
	sound = np.repeat(sound[::step], step)[:len(sound)]
	sound = sound - np.mean(sound)
	return np.round(sound / np.max(np.abs(sound)) * levels) / levels


def fm(phase, ratio, depth):
	return np.sin(2.0 * math.pi * phase + depth * np.sin(2.0 * math.pi * ratio * phase))


def held_noise(rng, t, rate):
	"""A new value only a few times per second"""
	values = rng.uniform(-1.0, 1.0, int(t[-1] * rate) + 2)
	return values[(t * rate).astype(int)]


def old_engine():
	"""One turn has 123.5 Hz, which is 776 rad/s; an even number of turns for the loop"""
	turns = 40
	n = int(round(turns * RATE * 2.0 * math.pi / 776.0))
	turn = np.arange(n) * turns / n
	# Many overtones, because small speakers don't play the low tone of a slow engine
	sound = fm(2.0 * turn, 1.0, 3.2) + 0.7 * fm(2.0 * turn, 3.0, 2.6) + 0.45 * fm(turn, 5.0, 2.2) + 0.3 * fm(0.5 * turn, 7.0, 2.0)
	return old_card(sound, 1)


def old_skid():
	rng, t = np.random.default_rng(4), seconds(1.3)
	change = np.cumsum(1.0 + 0.045 * held_noise(rng, t, 55.0)) / RATE
	sound = fm(1050.0 * change, 1.0, 1.3) + 0.7 * fm(1390.0 * change, 2.0, 0.8)
	return loop(old_card(sound * (0.75 + 0.25 * held_noise(rng, t, 40.0))), 0.1)


def old_scrape():
	rng, t = np.random.default_rng(5), seconds(1.1)
	sound = held_noise(rng, t, 5200.0) * np.where((t * 38.0) % 1.0 < 0.6, 1.0, 0.45)
	return loop(old_card(sound + 0.5 * fm(310.0 * t, 1.41, 2.5)), 0.1)


def old_impact(seed, length, noise_rate, noise_decay, tones, low=1.0):
	rng, t = np.random.default_rng(seed), seconds(length)
	sound = held_noise(rng, t, noise_rate) * np.exp(-t / noise_decay) + low * boom(t, 190.0, 55.0, 0.10)
	for start, frequency, ratio, depth, decay, volume in tones:
		s = np.maximum(t - start, 0.0)
		sound += np.where(t >= start, volume * fm(frequency * s, ratio, depth * np.exp(-s / decay)) * np.exp(-s / decay), 0.0)
	return fade_out(old_card(drive(sound, 2.5)))


def horn():
	"""Two tones at the same time, like most cars"""
	t = seconds(0.55)
	sound = sum(np.sin(2.0 * math.pi * f * n * t + n) / n ** 0.8 for f in (418.0, 522.0) for n in range(1, 9))
	return fade_out(lowpass(sound, 3500.0) * np.minimum(1.0, t / 0.012), 0.06)


def old_horn():
	t = seconds(0.45)
	return old_card(fade_out(fm(418.0 * t, 1.0, 2.2) + fm(522.0 * t, 1.0, 2.2), 0.03))


def quack():
	"""A duck: a buzzing tone that goes down, through a mouth that opens and closes"""
	t = seconds(0.30)
	pitch = 330.0 - 330.0 * t + 60.0 * np.exp(-t / 0.03)
	phase = np.cumsum(pitch) / RATE
	opening = np.sin(math.pi * np.minimum(1.0, t / 0.24)) ** 0.6
	sound = np.zeros(len(t))
	for n in range(1, 30):
		f = n * pitch
		mouth = np.exp(-((f - 950.0 - 450.0 * opening) / 260.0) ** 2) + 0.8 * np.exp(-((f - 2300.0) / 420.0) ** 2) + 0.05
		sound += mouth * np.sin(2.0 * math.pi * n * phase)
	return fade_out(np.tanh(1.5 * sound) * opening * np.minimum(1.0, t / 0.006))


def band(rng, n, low, high):
	"""Noise between two frequencies"""
	noise = rng.normal(size=n)
	noise = lowpass(lowpass(noise, high), high)
	noise = noise - lowpass(lowpass(noise, low), low)
	return noise / np.sqrt(np.mean(noise ** 2))


def splash(variant=0):
	"""
	A heavy thing falls into the water. Only noise, and no tones at all: a tone that changes its height sounds like a
	laser. First the slap on the surface, then the water that is thrown up, and then it comes down in many drops.
	"""
	rng, t = np.random.default_rng(21 + variant), seconds(2.2)
	n = len(t)

	def hill(start, rise, decay):
		x = np.maximum(t - start, 0.0)
		return (1.0 - np.exp(-x / rise)) * np.exp(-x / decay)
	# The water doesn't move evenly
	rough = 1.0 + 0.45 * np.clip(lowpass(rng.normal(size=n), 14.0) * 38.0, -1.0, 1.0)
	ret = 1.3 * band(rng, n, 25.0, 130.0) * hill(0.0, 0.004, 0.10)
	ret += 1.0 * band(rng, n, 180.0, 900.0) * hill(0.0, 0.003, 0.13)
	ret += 0.55 * band(rng, n, 900.0, 4000.0) * hill(0.0, 0.006, 0.09)
	ret += 0.55 * rough * band(rng, n, 350.0, 2200.0) * hill(0.07, 0.09, 0.30)
	ret += 0.30 * rough * band(rng, n, 1500.0, 7000.0) * hill(0.22, 0.14, 0.36)
	# Drops: short pieces of noise
	drops = band(rng, n, 1200.0, 6500.0)
	volume = np.zeros(n)
	for _ in range(260):
		start = 0.25 + rng.gamma(2.2, 0.26)
		i = int(start * RATE)
		length = int(rng.uniform(0.004, 0.014) * RATE)
		if i + length < n: volume[i:i + length] += rng.uniform(0.1, 0.5) * np.exp(-3.0 * np.arange(length) / length) * math.exp(-0.9 * start)
	return fade_out(ret + drops * volume, 0.3)


def old_splash():
	"""Noise of the old sound cards, in three steps. Its height stays the same in each of them"""
	rng, t = np.random.default_rng(22), seconds(0.95)
	sound = 1.2 * held_noise(rng, t, 1100.0) * np.exp(-t / 0.06)
	for start, rate, volume, decay in ((0.03, 3200.0, 0.8, 0.14), (0.20, 6500.0, 0.5, 0.22)):
		x = np.maximum(t - start, 0.0)
		sound += volume * held_noise(rng, t, rate) * np.minimum(1.0, x / 0.03) * np.exp(-x / decay)
	return fade_out(old_card(sound), 0.1)


def electric_tones(length, tones):
	"""A sum of tones (frequency, volume) that repeats without a gap: the frequencies are whole numbers"""
	rng = np.random.default_rng(12)
	t = seconds(length)
	return sum(volume * np.sin(2.0 * math.pi * (f * t + rng.random())) for f, volume in tones)


def electric_motor():
	"""
	An electric motor at 1100 rad/s, or 175 turns per second. The whine is made by the
	poles of the motor and the teeth of the gear; two almost equal tones make it move.
	"""
	r = 175
	sound = electric_tones(1.0, [(r, 0.18), (2 * r, 0.20), (3 * r, 0.08), (4 * r, 0.20), (6 * r, 0.26),
		(8 * r, 0.50), (8 * r + 3, 0.24), (7 * r, 0.08), (9 * r, 0.08), (12 * r, 0.20), (12 * r - 4, 0.12),
		(16 * r, 0.14), (16 * r + 5, 0.08), (24 * r, 0.05)])
	# The air around it
	spectrum = np.fft.rfft(np.random.default_rng(13).normal(size=RATE))
	f = np.fft.rfftfreq(RATE, 1.0 / RATE)
	air = np.fft.irfft(spectrum * np.exp(-((f - 700.0) / 500.0) ** 2), RATE)
	return sound + 0.13 * air / np.sqrt(np.mean(air ** 2))


def electric_brake():
	"""The same motor as a generator: a higher and clearer howl"""
	r = 175
	return electric_tones(1.0, [(2 * r, 0.12), (6 * r, 0.40), (6 * r + 4, 0.30), (12 * r, 0.32), (12 * r + 7, 0.22),
		(18 * r, 0.10), (18 * r - 5, 0.08), (5 * r, 0.06), (24 * r, 0.05)])


def main():
	os.makedirs(os.path.join(FOLDER, '1990'), exist_ok=True)
	save('impact_stone', drive(impact_stone(), 3.0), 0.95)
	save('impact_wood', drive(impact_wood(), 3.0), 0.95)
	save('impact_metal', drive(impact_metal(), 2.0), 0.95)
	save('impact_soft', drive(impact_soft(), 2.5), 0.95)

	clang = [(0.0, 620.0, 1.41, 4.0, 0.16, 0.8), (0.05, 910.0, 1.73, 3.0, 0.10, 0.5)]
	save('horn', horn(), 0.7)
	save('quack', quack(), 0.85)
	save('electric', electric_motor(), 0.8)
	save('electric_brake', electric_brake(), 0.7)
	save('splash', drive(splash(), 1.8), 0.9)
	save('1990/splash', old_splash(), 0.8)
	save('1990/horn', old_horn(), 0.65)
	save('1990/engine', old_engine(), 0.7)
	save('1990/skid', old_skid(), 0.65)
	save('1990/scrape', old_scrape(), 0.65)
	save('1990/impact_stone', old_impact(6, 0.45, 6000.0, 0.09, []), 0.85)
	# Low and short tones: higher ones that fade slowly sound like a laser
	thud = [(0.0, 173.0, 1.41, 2.2, 0.07, 1.2), (0.03, 291.0, 1.73, 1.8, 0.05, 0.8)]
	save('1990/impact_metal', old_impact(7, 0.4, 3200.0, 0.035, thud, 0.7), 0.85)
	save('1990/impact_wood', old_impact(8, 0.35, 3000.0, 0.02, [(0.0, 300.0, 0.5, 2.0, 0.035, 1.0), (0.06, 390.0, 0.5, 2.0, 0.03, 0.6)], 0.4), 0.85)
	save('1990/impact_soft', old_impact(9, 0.35, 900.0, 0.05, [], 1.5), 0.85)
	save('1990/crash', old_impact(10, 1.6, 7000.0, 0.32, clang + [(0.16, 520.0, 1.41, 4.0, 0.25, 0.7), (0.34, 760.0, 1.73, 3.0, 0.2, 0.5)], 1.2), 0.9)


if __name__ == '__main__':
	main()
