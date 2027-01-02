# Builds every effect and background layer from nothing but arithmetic: struck modes, friction, bubbles, noise.
#   make_sounds.py <out dir>        48 kHz wav files, <name>_<variation>.wav and loop_<name>.wav
import os, sys, wave, zlib
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from scipy import signal as sg

SR = 48000
R = np.random.default_rng(1)


def n(sec): return int(sec * SR)
def t(sec): return np.arange(n(sec)) / SR
def white(sec): return R.standard_normal(n(sec))
def bp(x, lo, hi, order=2): return sg.sosfilt(sg.butter(order, [lo, min(hi, SR * 0.49)], 'band', fs=SR, output='sos'), x)
def lp(x, f, order=2): return sg.sosfilt(sg.butter(order, f, 'low', fs=SR, output='sos'), x)
def hp(x, f, order=2): return sg.sosfilt(sg.butter(order, f, 'high', fs=SR, output='sos'), x)
def u(a, b): return float(R.uniform(a, b))
def env(sec, a, d, curve=1.0):
    x = t(sec)
    return np.minimum(x / max(a, 1e-4), 1) * np.exp(-np.maximum(x - a, 0) / d * curve)
def pink(sec):
    k = n(sec); f = np.fft.rfftfreq(k, 1 / SR); s = np.fft.rfft(R.standard_normal(k)); s[1:] /= np.sqrt(f[1:]); s[0] = 0
    y = np.fft.irfft(s, k); return y / y.std()
def brown(sec, lo=20):
    k = n(sec); f = np.fft.rfftfreq(k, 1 / SR); s = np.fft.rfft(R.standard_normal(k)); s /= np.maximum(f, lo); s[0] = 0
    y = np.fft.irfft(s, k); return y / y.std()
def norm(x, peak=0.9): return x * (peak / max(np.abs(x).max(), 1e-9))
def at(dst, sec, x, g=1.0):
    i = n(sec); m = min(len(x), len(dst) - i)
    if m > 0: dst[i:i + m] += x[:m] * g
    return dst
def modal(sec, freqs, decays, amps=None, attack=0.0004):
    x = t(sec); y = np.zeros(len(x)); amps = np.ones(len(freqs)) if amps is None else amps
    for f, d, a in zip(freqs, decays, amps):
        if f < SR * 0.45: y += a * np.sin(2 * np.pi * f * x + u(0, 6.28)) * np.exp(-x / d)
    return y * np.minimum(x / attack, 1)
def metal(sec, base, count=14, spread=1.0, d0=0.5, bright=0.6):
    f = base * (np.arange(1, count + 1) ** 1.45) * (1 + 0.06 * spread * R.standard_normal(count))
    return modal(sec, f, d0 / (1 + (f / 2600) ** 1.1), (f / f[0]) ** -(1.3 - bright) * R.uniform(0.4, 1, count))
def thump(sec, f0, f1, d, drop=0.03):
    x = t(sec); f = f1 + (f0 - f1) * np.exp(-x / drop); return np.sin(2 * np.pi * np.cumsum(f) / SR) * env(sec, 0.0015, d)
def bubble(f, d=0.02, rise=1.6):
    s = d * 6; x = t(s); ff = f * (1 + rise * x / s); return np.sin(2 * np.pi * np.cumsum(ff) / SR) * np.exp(-x / d) * np.minimum(x / 0.0008, 1)
def wet(sec, count, lo=350, hi=2400, d=(0.004, 0.018)):
    y = np.zeros(n(sec))
    for _ in range(count):
        p = u(0, 1) ** 1.7 * sec * 0.9; at(y, p, bubble(u(lo, hi), u(*d), u(0.3, 2.2)), u(0.15, 1) * (1 - 0.7 * p / sec))
    return y
def grains(sec, rate, make, shape=None):
    y = np.zeros(n(sec)); p = 0
    while p < sec:
        r = rate(p / sec) if callable(rate) else rate
        p += R.exponential(1 / max(r, 0.1)); g = shape(p / sec) if shape else 1
        if p < sec: at(y, p, make(), g * u(0.3, 1))
    return y
def crackle(lo=1500, hi=9000, d=0.0015): return lambda: bp(white(d * 8) * env(d * 8, 0.0002, d), lo, hi)
def sweep(x, f0, f1, q=2.0):
    # a moving band: sum of three crossfaded fixed ones
    k = np.linspace(0, 1, len(x)); fs = [f0, (f0 * f1) ** 0.5, f1]; w = [np.clip(1 - 2 * k, 0, 1), 1 - np.abs(2 * k - 1), np.clip(2 * k - 1, 0, 1)]
    return sum(a * bp(x, f / q ** 0.5, f * q ** 0.5) for a, f in zip(w, fs))
def small(x, g=0.4):   # overtones, so that a phone's little speaker lets the deep ones through
    p = max(np.abs(x).max(), 1e-9); return x + g * p * hp(np.tanh(5 * x / p), 130) * 0.6
def BUMP(p): return 0.5 - 0.5 * np.cos(2 * np.pi * min(p, 1.0))
def soft(x, k=1.0): return np.tanh(x * k) / np.tanh(k)

# ------------------------------------------------------------------------------------------- one-shots
def Thud():   # a rubber block meets steel
    s = 0.28; return thump(s, u(230, 290), u(95, 120), 0.045) + 0.35 * lp(white(s), 1400) * env(s, 0.0006, 0.009) + 0.10 * metal(s, u(420, 520), 6, d0=0.05)
def Slap():   # thrown against a wall
    s = 0.4; return 0.9 * thump(s, u(320, 380), u(80, 105), 0.055) + 0.9 * bp(white(s), 700, 5200) * env(s, 0.0004, 0.014) + 0.35 * lp(white(s), 500) * env(s, 0.001, 0.06)
def Clank():
    s = 0.9; return metal(s, u(240, 420), 18, 1.2, u(0.16, 0.34), 0.75) + 0.4 * bp(white(s), 1500, 8000) * env(s, 0.0003, 0.006)
def Splat():
    s = 0.5; return 0.7 * thump(s, 190, 85, 0.035) + 0.8 * sweep(white(s) * env(s, 0.001, 0.045), 2600, 500) + 0.8 * wet(s, 26)
def Drip():
    s = 0.22; return at(at(np.zeros(n(s)), 0, bubble(u(700, 1300), u(0.012, 0.028), u(0.8, 1.8))), 0, crackle(2000, 9000, 0.0006)(), 0.3)
def Squish():
    s = u(0.35, 0.55); return 0.7 * sweep(white(s) * (0.5 + 0.5 * np.abs(sg.resample(R.standard_normal(24), n(s)))), 420, 1500) * env(s, 0.03, 0.16) + 0.8 * wet(s, 34, 240, 1600)
def Rip():    # flesh and rubber giving way: fibres going one after another
    s = u(0.45, 0.65); g = grains(s, lambda p: 260 + 900 * p, crackle(900, 6500, 0.002), lambda p: 0.3 + 0.9 * p)
    return 1.6 * g + 0.6 * sweep(white(s), 600, 1900) * np.linspace(0.15, 1, n(s)) ** 1.4 * env(s, 0.01, 0.9) + 0.5 * wet(s, 24, 300, 1800) + 0.7 * np.concatenate([np.zeros(n(s) - n(0.12)), thump(0.12, 210, 90, 0.03)])
def SleeveSlide():
    s = u(0.4, 0.6); m = 0.55 + 0.45 * np.abs(sg.resample(R.standard_normal(18), n(s))); return bp(white(s), 1800, 7500) * m * np.hanning(n(s)) ** 0.6 + 0.25 * grains(s, 90, crackle(1200, 5000, 0.0014))
def SleevePop():
    s = 0.2; return 0.8 * bp(white(s), 900, 4200) * env(s, 0.0005, 0.010) + 0.6 * thump(s, 420, 210, 0.018)
def Snip():
    s = 0.42; x = np.zeros(n(s)); a = hp(white(0.13), 3800) * np.linspace(0.1, 1, n(0.13)) ** 2 * (1 + 0.6 * np.sin(2 * np.pi * u(120, 170) * t(0.13)))
    at(x, 0, a, 0.30); at(x, 0.13, metal(0.28, u(1900, 2400), 10, 0.8, 0.06, 1.0), 0.45); return at(x, 0.128, bp(white(0.03), 2500, 11000) * env(0.03, 0.0002, 0.0035), 1.0)
def Blade():  # a knife is picked up
    s = 1.3; f = np.array([2310, 3470, 4980, 6890, 9120]) * u(0.94, 1.06); return modal(s, f, [0.55, 0.42, 0.3, 0.2, 0.1], [0.5, 1, 0.7, 0.5, 0.35], 0.02) + 0.3 * hp(white(s), 6000) * env(s, 0.03, 0.05)
def Slice():
    s = 0.36; return 0.9 * sweep(white(s), 5200, 1300) * np.hanning(n(s)) ** 0.8 + 0.6 * wet(s, 16, 300, 1500)
def Rub():    # one stroke on paper
    s = u(0.16, 0.24); saw = sg.sawtooth(2 * np.pi * np.cumsum(u(95, 150) * (1 + 0.15 * sg.resample(R.standard_normal(8), n(s)))) / SR); return bp(white(s) * (0.55 + 0.45 * saw), 500, 3600) * np.hanning(n(s)) ** 0.7 + 0.2 * bp(saw, 250, 1200) * np.hanning(n(s))
def Wipe():
    s = u(0.28, 0.4); return bp(white(s), 700, 4200) * np.hanning(n(s)) * (0.7 + 0.3 * np.abs(sg.resample(R.standard_normal(12), n(s))))
def Crush():  # the press reaches the bottom
    s = 1.1; g = grains(0.35, lambda p: 220 * (1 - p) + 25, crackle(500, 5000, 0.004), lambda p: 1 - 0.7 * p); x = 1.3 * thump(s, 130, 46, 0.16, 0.05) + 0.4 * metal(s, 170, 12, 1, 0.22, 0.3)
    at(x, 0.0, g, 1.5); at(x, 0.02, wet(0.9, 60, 180, 1300, (0.006, 0.03)), 1.0); return at(x, 0, lp(white(0.5), 900) * env(0.5, 0.002, 0.09), 0.9)
def Creak():  # rubber close to its limit
    s = u(0.5, 0.8); f = u(38, 70) * (1 + 0.5 * np.linspace(0, 1, n(s)) + 0.12 * sg.resample(R.standard_normal(10), n(s))); ph = np.cumsum(f) / SR; p = np.diff(np.floor(ph), prepend=0) * (0.6 + 0.4 * R.random(n(s)))
    y = sum(sg.lfilter([1], [1, -2 * r * np.cos(2 * np.pi * f0 / SR), r * r], p) * a for f0, r, a in ((u(280, 360), 0.996, 1), (u(620, 760), 0.995, 0.8), (u(1150, 1500), 0.993, 0.5))); return y * np.hanning(n(s)) ** 0.5
def Steam():
    s = 1.4; return hp(white(s), 2600) * env(s, 0.02, 0.42) + 0.3 * bp(white(s), 600, 1500) * env(s, 0.01, 0.18)
def Gate():
    s = 1.3; x = 0.5 * bp(white(s), 300, 2600) * np.where(t(s) < 0.75, 1, 0) * (0.6 + 0.4 * sg.square(2 * np.pi * 17 * t(s))); x = lp(x, 4000); at(x, 0.75, metal(0.55, 190, 16, 1.2, 0.22, 0.6), 0.9); return at(x, 0.75, thump(0.3, 160, 60, 0.07), 1.0)
def Deny():
    s = 0.62; x = t(s); y = sg.square(2 * np.pi * 146 * x) + 0.8 * sg.square(2 * np.pi * 148.7 * x); return lp(y, 1500) * np.where((x < 0.24) | ((x > 0.31) & (x < 0.58)), 1, 0) * 0.8
def Accept():
    s = 1.2; x = np.zeros(n(s)); at(x, 0, modal(1.1, [880, 1760, 2640, 3710], [0.35, 0.22, 0.12, 0.08], [1, 0.4, 0.25, 0.12])); return at(x, 0.14, modal(1.0, [1318.5, 2637, 3955, 5560], [0.45, 0.25, 0.13, 0.08], [1, 0.4, 0.2, 0.1]))
def Coin():
    s = 0.8; x = np.zeros(n(s))
    for i, p in enumerate((0, u(0.05, 0.08), u(0.13, 0.18), u(0.24, 0.3))): at(x, p, modal(0.45, np.array([5230, 7410, 9870, 12800, 15100]) * u(0.96, 1.05), [0.12, 0.10, 0.07, 0.05, 0.03], [1, 0.8, 0.6, 0.4, 0.25]), 0.75 ** i)
    return x
def Tape():
    s = u(0.55, 0.7); g = grains(s, 520, crackle(1100, 8000, 0.0012), lambda p: 0.7 + 0.3 * np.sin(9 * p)); return g + 0.35 * bp(white(s) * (0.6 + 0.4 * sg.sawtooth(2 * np.pi * 190 * t(s))), 900, 5200) * np.hanning(n(s)) ** 0.3
def Card():
    s = 0.3; return thump(s, 210, 120, 0.04) + 0.7 * bp(white(s), 250, 2400) * env(s, 0.001, 0.022)
def CardBurst():
    s = 0.9; x = 1.2 * grains(s, lambda p: 420 * (1 - p) + 30, crackle(400, 4500, 0.004), lambda p: 1 - p); at(x, 0, thump(0.4, 180, 70, 0.08), 1.2); return at(x, 0, bp(white(0.5), 250, 3000) * env(0.5, 0.002, 0.09), 1.0)
def Knock():
    s = 0.2; return thump(s, u(190, 260), u(120, 150), 0.03) + 0.35 * bp(white(s), 300, 1800) * env(s, 0.0008, 0.010)
def Crunch():
    s = u(0.25, 0.4); return grains(s, 130, crackle(700, 5200, 0.003), BUMP) + 0.35 * wet(s, 10, 300, 1400)
def Step():   # leather soles on concrete, some way off
    s = 0.45; x = 0.8 * thump(s, 150, 70, 0.045) + 0.7 * bp(white(s), 350, 2600) * env(s, 0.0008, 0.012); return at(x, 0.075, bp(white(0.2), 700, 4200) * env(0.2, 0.002, 0.018), 0.5)
def Door():
    s = 1.8; x = np.zeros(n(s)); at(x, 0, metal(0.5, 480, 10, 1, 0.09, 0.8), 0.5); c = Creak() * 0.22; at(x, 0.18, c / max(np.abs(c).max(), 1e-6), 0.35); at(x, 1.0, thump(0.7, 110, 42, 0.14), 1.5); return at(x, 1.0, metal(0.8, 120, 14, 1.2, 0.3, 0.4), 0.7)
def Tap(): s = 0.08; return 0.6 * thump(s, 620, 420, 0.010) + 0.5 * bp(white(s), 1500, 6500) * env(s, 0.0004, 0.0035)
def Swish(): s = u(0.22, 0.34); return sweep(white(s), 500, 1700) * np.hanning(n(s)) ** 1.6
def Pour(): s = 0.8; return grains(s, 900, crackle(2200, 9500, 0.0009), BUMP) + 0.12 * hp(white(s), 4000) * np.hanning(n(s))
def Click(): s = 0.06; return at(bp(white(s), 1800, 8000) * env(s, 0.0002, 0.0025), 0.018, bp(white(0.03), 1200, 5000) * env(0.03, 0.0002, 0.003), 0.6)
def Camera(): s = 0.7; x = t(s); return (0.5 * sg.sawtooth(2 * np.pi * 312 * x) + 0.4 * np.sin(2 * np.pi * 1248 * x) + 0.25 * white(s)) * np.minimum(np.minimum(x / 0.04, (s - x) / 0.06), 1).clip(0) * 0.5
def Stamp(): s = 0.3; return thump(s, 170, 80, 0.05) + 0.6 * lp(white(s), 1800) * env(s, 0.001, 0.02) + 0.2 * metal(s, 700, 6, 1, 0.05)
def Flap(): s = 0.25; return sweep(white(s), 900, 300) * env(s, 0.02, 0.05) + 0.7 * thump(s, 180, 110, 0.03)
def Sting():  # something terrible is certain now
    s = 3.2; x = t(s); y = np.zeros(n(s))
    for f in (58.3, 61.7, 116, 123.5, 174, 185, 246, 261.6, 277.2, 370, 392): y += np.sin(2 * np.pi * f * (1 - 0.012 * x) * x + u(0, 6)) * (140 / (f + 60)) * (1 + 0.5 * np.sin(2 * np.pi * u(4, 9) * x))
    y = soft(y, 0.8) * np.minimum(x / 0.02, 1) * np.exp(-x / 0.95); y += 0.5 * bp(white(s), 1500, 6000) * env(s, 0.004, 0.10); return y + 1.1 * thump(s, 90, 31, 0.7, 0.2)
def GlassTap():   # a fingernail on the clear wall
    s = 0.25; return modal(s, np.array([1180, 1890, 2750, 4100, 5600]) * u(0.95, 1.05), [0.028, 0.022, 0.016, 0.01, 0.007], [1, 0.8, 0.6, 0.4, 0.25]) + 0.3 * thump(s, 330, 240, 0.03)
def GlassKnock(): s = 0.28; return thump(s, u(300, 360), u(200, 230), 0.035) + 0.35 * modal(s, np.array([760, 1310, 2020]) * u(0.95, 1.05), [0.03, 0.02, 0.012])
def Rattle():
    s = 0.6; x = np.zeros(n(s))
    for _ in range(9): at(x, u(0, 0.42), GlassKnock(), u(0.2, 1))
    return x + 0.4 * lp(white(s), 700) * np.hanning(n(s))
def Latch(): s = 0.35; x = np.zeros(n(s)); at(x, 0, modal(0.2, [1650, 2900, 4300], [0.02, 0.014, 0.01]), 0.7); return at(x, 0.09, GlassKnock(), 1.0)
def Cloth(): s = 0.9; return bp(white(s), 250, 2600) * np.hanning(n(s)) * (0.45 + 0.55 * np.abs(sg.resample(R.standard_normal(14), n(s)))) + 0.5 * np.concatenate([np.zeros(n(0.5)), thump(0.4, 90, 60, 0.06)])[:n(s)]
def PowerOff():
    s = 2.6; x = t(s); f = 100 * np.exp(-x / 0.9) + 12; y = sg.sawtooth(2 * np.pi * np.cumsum(f) / SR) * np.exp(-x / 0.8); y = lp(y, 900); at(y, 0, metal(0.6, 260, 12, 1, 0.12, 0.7), 0.7); return at(y, 0, thump(0.6, 120, 45, 0.12), 1.3)
def PowerOn():
    s = 1.8; x = t(s); y = np.zeros(n(s)); at(y, 0, thump(0.4, 140, 55, 0.09), 1.2); at(y, 0, metal(0.5, 300, 12, 1, 0.09, 0.8), 0.6)
    for p in (0.12, 0.21, 0.36, 0.41, 0.62): at(y, p, bp(white(0.05), 1500, 7000) * env(0.05, 0.0004, 0.008), 0.5)
    return y + 0.35 * lp(sg.square(2 * np.pi * 100 * x), 1200) * np.clip(x - 0.5, 0, 0.5) * np.clip((s - x) * 2, 0, 1)
def Bounce(): s = 0.2; return thump(s, u(480, 560), u(300, 340), 0.03) + 0.2 * bp(white(s), 900, 3000) * env(s, 0.0005, 0.006)
def Needle():  # thin steel falls on something hard
    s = 0.7; x = np.zeros(n(s))
    for i, p in enumerate((0, 0.09, 0.15, 0.185, 0.21)): at(x, p, modal(0.3, np.array([4300, 6900, 9800, 13500]) * u(0.97, 1.03), [0.07, 0.05, 0.03, 0.02], [1, 0.8, 0.5, 0.3]), 0.62 ** i)
    return x
def Ladder(): s = 0.16; return thump(s, u(420, 500), 260, 0.02) + 0.35 * modal(s, np.array([980, 1700, 2600]) * u(0.94, 1.06), [0.02, 0.014, 0.01])
def Punch(): s = 0.24; return thump(s, u(240, 290), u(105, 130), 0.035) + 0.75 * bp(white(s), 400, 2600) * env(s, 0.0006, 0.013) + 0.2 * wet(s, 5, 300, 1200)
def Stab(): s = 0.4; x = 0.7 * sweep(white(s) * env(s, 0.004, 0.03), 3600, 900) + 0.8 * thump(s, 210, 100, 0.03); return at(x, 0.02, wet(0.35, 16, 250, 1500), 0.9)
def Bag(): s = 0.7; return grains(s, 150, crackle(1800, 9000, 0.0016), BUMP) + 0.2 * hp(white(s), 3000) * np.hanning(n(s))
def Phone(): s = 0.8; x = t(s); return lp(sg.square(2 * np.pi * 168 * x), 900) * np.where((x < 0.3) | ((x > 0.4) & (x < 0.7)), 1, 0) * (0.8 + 0.2 * np.sin(2 * np.pi * 31 * x))
def Beat():   # one heartbeat, felt more than heard
    s = 0.6; x = np.zeros(n(s)); at(x, 0, thump(0.3, 74, 42, 0.065, 0.03), 1.0); return lp(at(x, 0.19, thump(0.3, 88, 50, 0.05, 0.03), 0.7), 220)
def Lick(): s = 0.34; return 0.6 * bp(white(s), 900, 3600) * np.hanning(n(s)) ** 1.5 * (0.6 + 0.4 * sg.sawtooth(2 * np.pi * 85 * t(s))) + 0.7 * wet(s, 9, 500, 2200)
def Fall(): s = 0.35; return thump(s, 170, 78, 0.05) + 0.4 * lp(white(s), 900) * env(s, 0.001, 0.02)
def Shot():   # a small gas pistol: the valve, the puff, the slide going back and forth
    s = 0.42; x = 1.0 * bp(white(s), 900, 9000) * env(s, 0.0003, 0.010) + 0.9 * thump(s, 250, 115, 0.020) + 0.30 * hp(white(s), 2600) * env(s, 0.003, 0.055)
    at(x, 0.022, modal(0.2, np.array([1750, 2900, 4600, 7100]) * u(0.97, 1.03), [0.016, 0.012, 0.008, 0.005]), 0.42); return at(x, u(0.058, 0.066), modal(0.2, np.array([1450, 2500, 4100, 6500]) * u(0.97, 1.03), [0.020, 0.014, 0.009, 0.006]), 0.50)
def Ricochet():      # a grain of steel meets something hard
    s = 0.22; return modal(s, np.array([4700, 6900, 9400, 12800]) * u(0.88, 1.12), [0.030, 0.022, 0.014, 0.008]) + 0.5 * bp(white(s), 3000, 12000) * env(s, 0.0002, 0.0025)
def Gulp():   # something soft goes up the hose, knocking against the ribs
    s = 0.95; x = 0.55 * sweep(white(s), 350, 2300) * env(s, 0.03, 0.16); at(x, 0.02, thump(0.4, 95, 210, 0.06), 1.0)
    for i in range(9): at(x, 0.10 + 0.075 * i * u(0.9, 1.1), lp(thump(0.12, 300 + 40 * i, 190, 0.016), 2200), 0.62 * 0.80 ** i)
    return x

# ---- the body's own noises
def lips(sec, f0, f1, open_, jitter=0.18, choke=0.0):   # air through something soft that flutters: a train of small bursts, each a little different
    x = np.zeros(n(sec)); p = 0.004; ring = u(260, 420)
    while p < sec - 0.02:
        k = p / sec; f = f0 * (f1 / f0) ** k * (1 + jitter * R.standard_normal() * 0.5); w = min(0.9 / f, 0.02)
        g = open_(k) * u(0.7, 1) * (0 if R.random() < choke else 1)
        b = white(w) * np.hanning(n(w)); at(x, p, bp(b, 90, 1900) * 0.9 + 0.8 * np.sin(2 * np.pi * ring * t(w)) * np.hanning(n(w)), g); p += 1 / max(f, 25)
    return x + 0.5 * bp(x, 180, 520) + 0.18 * bp(white(sec), 700, 4200) * np.convolve(np.abs(x), np.ones(n(0.01)) / n(0.01), 'same')
def Fart(): return lips(u(0.28, 0.5), u(120, 190), u(85, 130), lambda k: min(k * 14, 1) * (1 - k) ** 0.45)
def FartLong(): return lips(u(0.95, 1.6), u(110, 150), u(60, 90), lambda k: min(k * 20, 1) * (0.65 + 0.35 * np.sin(k * u(16, 26))) * (1 - k) ** 0.3, 0.3, 0.12)
def FartSqueak(): s = u(0.3, 0.6); return lips(s, u(260, 360), u(480, 760), lambda k: min(k * 10, 1) * (1 - k) ** 0.6, 0.08) + 0.25 * np.sin(2 * np.pi * np.cumsum(np.linspace(u(500, 700), u(900, 1300), n(s))) / SR) * env(s, 0.05, 0.12)
def Pee(): s = 0.9; return 0.8 * grains(s, 420, lambda: bubble(u(1500, 4200), u(0.002, 0.005), u(0.4, 1.4))) + 0.35 * bp(white(s), 2600, 9000) * (0.75 + 0.25 * np.abs(sg.resample(R.standard_normal(20), n(s))))
def PeeDrip(): s = 0.16; return at(np.zeros(n(s)), 0, bubble(u(1300, 2300), u(0.008, 0.014), u(0.8, 1.6)))
def Burp(): s = u(0.25, 0.45); return bp(lips(s, u(95, 130), u(70, 100), lambda k: np.sin(np.pi * k) ** 0.6, 0.12), 120, 1400) + 0.3 * bp(white(s), 300, 1500) * np.hanning(n(s))
def Growl(): s = u(0.8, 1.4); return 0.9 * grains(s, 26, lambda: bubble(u(130, 330), u(0.02, 0.05), u(-0.2, 1.1)), BUMP) + 0.4 * lp(brown(s), 260) * np.hanning(n(s))
def Munch(): s = 0.34; x = np.zeros(n(s)); at(x, 0, bp(white(0.09), 500, 3600) * env(0.09, 0.004, 0.02)); at(x, 0.13, wet(0.15, 6, 300, 1300), 0.7); return at(x, 0.19, bp(white(0.09), 400, 2600) * env(0.09, 0.006, 0.02), 0.6)
def Sniff(): s = 0.3; return bp(white(s), 1200, 6000) * np.hanning(n(s)) ** 1.4 * (0.8 + 0.2 * np.sin(2 * np.pi * 34 * t(s)))
def Spurt(): s = 0.5; return 0.8 * sweep(white(s), 2600, 700) * env(s, 0.008, 0.07) + wet(s, 26, 400, 2600)
def Shiver(): s = 0.55; return bp(white(s), 900, 5200) * np.abs(np.sin(2 * np.pi * u(11, 15) * t(s))) ** 5 * np.hanning(n(s)) + 0.25 * grains(s, 60, crackle(2000, 7000, 0.001))
# ---- hands and cloth
def HandClap(): s = 0.13; return thump(s, 520, 300, 0.012) + 0.9 * bp(white(s), 700, 4200) * env(s, 0.0005, 0.008)
def Pat(): s = 0.15; return thump(s, u(260, 330), 170, 0.02) + 0.35 * bp(white(s), 400, 2200) * env(s, 0.002, 0.014)
def Scratch(): s = 0.36; m = np.abs(np.sin(2 * np.pi * 7.5 * t(s))) ** 0.7; return bp(white(s), 1500, 6800) * m * np.hanning(n(s)) ** 0.5 + 0.3 * grains(s, 200, crackle(2200, 8000, 0.0007))
def Hug(): s = 0.7; return bp(white(s), 200, 1700) * np.hanning(n(s)) ** 1.5 + 0.5 * at(np.zeros(n(s)), 0.05, thump(0.3, 130, 80, 0.05)) + 0.25 * at(np.zeros(n(s)), 0.2, Creak()[:n(0.35)])
def Grab(): s = 0.2; return at(0.6 * bp(white(s), 500, 3000) * env(s, 0.006, 0.02), 0.012, thump(0.15, 300, 190, 0.018), 0.8)
def SetDown(): s = 0.22; return thump(s, u(190, 230), 110, 0.03) + 0.3 * bp(white(s), 500, 2400) * env(s, 0.001, 0.012)
def Whoosh(): s = u(0.26, 0.36); return sweep(white(s), 260, 1500) * np.hanning(n(s)) ** 2.2
def Guard(): s = 0.2; return thump(s, 230, 150, 0.022) + 0.5 * thump(s, 420, 300, 0.012) + 0.4 * bp(white(s), 900, 3200) * env(s, 0.0008, 0.010)
def BodyFall(): s = 0.5; x = thump(s, 165, 75, 0.05) + 0.4 * lp(white(s), 1100) * env(s, 0.001, 0.02); at(x, u(0.09, 0.13), thump(0.25, 210, 120, 0.03), 0.55); return at(x, u(0.2, 0.26), thump(0.2, 240, 150, 0.02), 0.25)
def Drum(): s = 0.09; return thump(s, 640, 420, 0.008) + 0.3 * bp(white(s), 1500, 5000) * env(s, 0.0004, 0.003)
def ChestThump(): s = 0.24; return thump(s, 150, 92, 0.04) + 0.25 * bp(white(s), 300, 1500) * env(s, 0.001, 0.012)
def Paper(): s = u(0.3, 0.5); return grains(s, 210, crackle(1800, 9500, 0.0011), BUMP) + 0.35 * bp(white(s), 2200, 8000) * np.hanning(n(s))
# ---- floors and things
def StepCard(): s = 0.12; return thump(s, u(200, 260), 140, 0.018) + 0.45 * bp(white(s), 500, 2600) * env(s, 0.001, 0.012)
def StepMetal(): s = 0.24; return 0.6 * thump(s, 420, 300, 0.012) + 0.30 * modal(s, np.array([870, 1490, 2380, 3650]) * u(0.95, 1.05), [0.05, 0.04, 0.025, 0.015])
def StepGlass(): s = 0.14; return 0.7 * thump(s, 560, 390, 0.011) + 0.22 * modal(s, np.array([1900, 3300]) * u(0.96, 1.04), [0.02, 0.012])
def Straw(): s = u(0.35, 0.6); return grains(s, 170, crackle(1200, 6000, 0.0018), BUMP) + 0.25 * bp(white(s), 900, 4200) * np.hanning(n(s))
def Juice(): s = 0.5; return 0.6 * sweep(white(s), 1600, 500) * env(s, 0.02, 0.09) + wet(s, 20, 500, 2200)
def Snap(): s = 0.16; return 1.0 * bp(white(s), 1200, 9000) * env(s, 0.0002, 0.0035) + 0.7 * modal(s, [1250, 2150], [0.018, 0.010]) + 0.4 * thump(s, 500, 260, 0.01)
def Sweep(): s = 0.6; return grains(s, 320, crackle(1500, 7500, 0.0009), BUMP) + 0.5 * bp(white(s), 700, 3600) * np.hanning(n(s)) ** 1.3
def Sizzle(): s = 0.8; return grains(s, lambda p: 700 * (1 - p) + 60, crackle(3000, 11000, 0.0008), lambda p: 1 - 0.7 * p) + 0.2 * hp(white(s), 4500) * env(s, 0.02, 0.2)
def GunCock(): s = 0.34; x = np.zeros(n(s)); at(x, 0, bp(white(0.05), 1500, 8000) * env(0.05, 0.0003, 0.004)); at(x, 0.01, metal(0.2, 900, 7, 1, 0.03, 0.8), 0.5); at(x, 0.15, bp(white(0.05), 1200, 7000) * env(0.05, 0.0003, 0.005), 1.1); return at(x, 0.155, metal(0.18, 720, 7, 1, 0.035, 0.8), 0.6)
def LeadSnap(): s = 0.12; return bp(white(s), 2200, 10000) * env(s, 0.0002, 0.0022) + 0.5 * modal(s, [2700, 4400], [0.012, 0.007])
def Ping(): s = 0.5; return modal(s, np.array([1480, 2960, 4100]) * u(0.98, 1.02), [0.12, 0.07, 0.04], [1, 0.35, 0.2])

VAR = dict(Thud=4, Slap=4, Clank=3, Splat=4, Drip=5, Squish=4, Rip=3, SleeveSlide=3, SleevePop=2, Snip=3, Slice=3, Rub=5, Wipe=4, Crush=2, Creak=4, Knock=4, Crunch=4, Step=4, Tap=3, Swish=3, Card=3,
           Tape=2, Pour=2, GlassTap=4, GlassKnock=4, Rattle=3, Bounce=3, Needle=2, Ladder=5, Punch=5, Stab=3, Bag=2, Lick=3, Fall=3, Flap=2, Shot=4, Ricochet=4, Gulp=4,
           Fart=6, FartLong=5, FartSqueak=5, Pee=3, PeeDrip=5, Burp=4, Growl=4, Munch=4, Sniff=3, Spurt=4, Shiver=3, HandClap=4, Pat=4, Scratch=4, Hug=3, Grab=4, SetDown=4, Whoosh=4, Guard=4, BodyFall=4,
           Drum=4, ChestThump=3, Paper=4, StepCard=5, StepMetal=5, StepGlass=5, Straw=4, Juice=3, Snap=3, Sweep=3, Sizzle=3, GunCock=2, LeadSnap=3, Ping=2)

# ------------------------------------------------------------------------------------------- layers, 14 s, ends meet
L = 14.0
def wrap(x, fade=1.5):
    k = n(fade); m = len(x) - k; y = x[:m].copy(); w = np.linspace(0, 1, k); y[:k] = x[:k] * np.sqrt(w) + x[m:] * np.sqrt(1 - w); return y
def stereo(f): a, b = f(), f(); return np.stack([wrap(a), wrap(b)], 1)
def slow(sec, rate, lo=0.0, hi=1.0):
    k = max(4, int(sec * rate)); x = sg.resample(R.random(k), n(sec)); return lo + (hi - lo) * np.clip(x, 0, 1)
def lLine():
    s = L + 1.5; x = t(s)
    hum = sum(np.sin(2 * np.pi * f * x + u(0, 6)) * a for f, a in ((50, 0.6), (100, 1.0), (150, 0.35), (200, 0.4), (300, 0.22), (400, 0.10), (600, 0.06)))
    def ch():
        y = 0.16 * hum * slow(s, 0.6, 0.7, 1) + 0.30 * lp(brown(s), 700) + 0.05 * bp(white(s), 1200, 5000)
        for k in range(int(s / 1.75) + 1):          # a stamping machine in the next hall
            y = at(y, k * 1.75 + u(0, 0.02), lp(metal(0.8, 150, 10, 0.4, 0.2, 0.3), 900), 0.10); y = at(y, k * 1.75, thump(0.5, 95, 48, 0.09), 0.34)
            y = at(y, k * 1.75 + 0.86, bp(white(0.5), 900, 4200) * env(0.5, 0.03, 0.10), 0.05)
        return y
    return stereo(ch)
def lRoom(): s = L + 1.5; return stereo(lambda: 0.5 * lp(pink(s), 1600) * slow(s, 0.5, 0.7, 1) + 0.25 * bp(brown(s), 40, 180))
def lPit():
    s = L + 1.5
    def ch():
        y = 0.55 * lp(brown(s), 220) * slow(s, 0.4, 0.5, 1) + 0.10 * bp(pink(s), 300, 1400) * slow(s, 0.3, 0.2, 1); x = t(s)
        y += 0.10 * np.sin(2 * np.pi * 57 * x) * slow(s, 0.5) + 0.05 * np.sin(2 * np.pi * 91.3 * x) * slow(s, 0.4)
        ir = R.standard_normal(n(1.8)) * np.exp(-t(1.8) / 0.38); ir = lp(ir, 3800); d = np.zeros(n(s))
        for _ in range(3): at(d, u(0.2, s - 3), lp(metal(1.2, u(90, 200), 9, 1, 0.4, 0.3), 1500), u(0.05, 0.16))
        return y + 0.05 * sg.fftconvolve(d, ir)[:n(s)] + 0.25 * d * 0.3
    return stereo(ch)
def lHome():
    s = L + 1.5; x = t(s); fridge = sum(np.sin(2 * np.pi * f * x + p) * a for f, a, p in ((50, 1, 0), (100, 0.8, 1), (150, 0.15, 2), (250, 0.10, 3)))
    def ch():
        y = 0.05 * fridge + 0.10 * lp(brown(s), 300) * slow(s, 0.25, 0.3, 1) + 0.012 * pink(s)
        for k in range(int(s) + 1): y = at(y, k * 1.0, bp(white(0.03), 2200, 6000) * env(0.03, 0.0003, 0.002), 0.030 if k % 2 else 0.042)
        return y
    return stereo(ch)
def lBelt():
    s = L + 1.5; x = t(s)
    def ch():
        y = 0.25 * lp(sg.sawtooth(2 * np.pi * 47 * x + 0.3 * np.sin(2 * np.pi * 0.9 * x)), 420) + 0.20 * bp(pink(s), 250, 2200)
        for k in range(int(s / 0.31) + 1): y = at(y, k * 0.31 + u(0, 0.012), Tap(), u(0.05, 0.13))
        return y
    return stereo(ch)
def lHydraulics():
    s = L + 1.5; x = t(s); f = 96 * (1 + 0.01 * np.sin(2 * np.pi * 0.7 * x)); ph = 2 * np.pi * np.cumsum(f) / SR
    return stereo(lambda: 0.35 * lp(sg.sawtooth(ph) + 0.6 * sg.sawtooth(ph * 3.01) + 0.3 * sg.sawtooth(ph * 7.02), 1300) + 0.18 * bp(white(s), 1800, 6000) * slow(s, 2, 0.4, 1) + 0.25 * lp(brown(s), 160))
def lFlies():
    s = L + 1.5
    def ch():
        y = np.zeros(n(s))
        for _ in range(5):
            f = u(165, 245) * (1 + 0.10 * (slow(s, 3) - 0.5) + 0.05 * (slow(s, 11) - 0.5)); y += bp(sg.sawtooth(2 * np.pi * np.cumsum(f) / SR), 160, 3200) * slow(s, 1.6) ** 2.2
        return 0.4 * y
    return stereo(ch)
def lDrone():
    s = L + 1.5; x = t(s)
    def ch():
        y = sum(np.sin(2 * np.pi * f * x + u(0, 6)) * a * slow(s, 0.35, 0.3, 1) for f, a in ((36.7, 1), (38.9, 0.9), (55, 0.6), (58.3, 0.5), (73.4, 0.4), (110.6, 0.18), (116.5, 0.16)))
        return 0.30 * soft(y, 0.6) + 0.12 * bp(brown(s), 60, 400) * slow(s, 0.3) + 0.02 * bp(pink(s), 900, 2600) * slow(s, 0.25) ** 2
    return stereo(ch)
def lTension():
    s = L + 1.5; x = t(s)
    def ch():
        y = np.zeros(n(s))
        for f in (311.1, 329.6, 466.2, 493.9, 698.5, 739.9, 1108.7, 1174.7, 1661, 1760):
            v = f * (1 + 0.004 * np.sin(2 * np.pi * u(4.5, 6.5) * x + u(0, 6)) + 0.012 * (slow(s, 0.5) - 0.5)); y += (np.sin(2 * np.pi * np.cumsum(v) / SR) + 0.3 * sg.sawtooth(2 * np.pi * np.cumsum(v) / SR)) * slow(s, 0.6) ** 1.6 * (300 / f) ** 0.7
        return 0.22 * lp(y, 4200) + 0.05 * bp(white(s), 2200, 6500) * slow(s, 1.2) ** 2
    return stereo(ch)
def lRub():
    s = L + 1.5; x = t(s); m = np.abs(np.sin(2 * np.pi * 2.6 * x)) ** 0.7; saw = sg.sawtooth(2 * np.pi * 118 * x)
    return stereo(lambda: (0.5 * bp(white(s) * (0.6 + 0.4 * saw), 450, 3400) + 0.12 * bp(saw, 250, 1000)) * m * slow(s, 4, 0.6, 1))
def lLift():
    s = L + 1.5; x = t(s)
    def ch():
        y = 0.3 * lp(sg.sawtooth(2 * np.pi * 63 * x), 700) + 0.15 * bp(white(s), 700, 3000)
        for k in range(int(s / 0.17) + 1): y = at(y, k * 0.17, lp(metal(0.2, 900, 6, 1, 0.03, 0.6), 5000), u(0.05, 0.11))
        return y
    return stereo(ch)
def lSuction():      # the hose in the pit
    s = L + 1.5; x = t(s)
    def ch():
        f = 187 * (1 + 0.012 * np.sin(2 * np.pi * 0.43 * x) + 0.02 * (slow(s, 1.3) - 0.5)); ph = 2 * np.pi * np.cumsum(f) / SR
        return 0.55 * bp(white(s), 260, 1500) * slow(s, 5, 0.7, 1) + 0.30 * bp(pink(s), 1200, 6500) * slow(s, 7, 0.4, 1) + 0.16 * lp(sg.sawtooth(ph) + 0.5 * sg.sawtooth(ph * 2.01), 1100) + 0.20 * lp(brown(s), 140)
    return stereo(ch)
def lOutside():      # a road through the fields, early: wind in the grass, birds here and there, nothing else
    s = L + 1.5; x = t(s)
    def chirp():
        f0 = u(2600, 5200); k = int(R.integers(2, 7)); y = np.zeros(n(0.16 * k + 0.2)); up = u(-0.5, 0.6)
        for i in range(k):
            d = u(0.05, 0.12); q = t(d); f = f0 * (1 + up * q / d + 0.05 * np.sin(2 * np.pi * u(18, 40) * q)); e = np.sin(np.pi * q / d) ** 1.4
            y = at(y, i * u(0.11, 0.16), np.sin(2 * np.pi * np.cumsum(f) / SR) * e)
        return y
    calls = [(u(0, s - 1.6), chirp(), u(0.05, 0.9), u(0.012, 0.075)) for _ in range(int(s * 0.9))]
    side = iter((0, 1))
    def ch():
        r = next(side); g = slow(s, 0.35, 0.35, 1)
        y = 0.30 * bp(pink(s), 90, 620) * g + 0.12 * bp(white(s), 2200, 7800) * g ** 2 * slow(s, 2.2, 0.4, 1) + 0.10 * lp(brown(s), 110) * slow(s, 0.2)
        for a, c, p, v in calls: y = at(y, a + (0.0004 * p if r else 0.0004 * (1 - p)), lp(c, 7000), v * (p if r else 1 - p) ** 0.5)
        return y
    return stereo(ch)
LOOPS = dict(Line=lLine, Room=lRoom, Pit=lPit, Home=lHome, Belt=lBelt, Hydraulics=lHydraulics, Flies=lFlies, Drone=lDrone, Tension=lTension, Rub=lRub, Lift=lLift, Suction=lSuction, Outside=lOutside)
SHOTS = [k for k, v in list(globals().items()) if callable(v) and k[0].isupper() and k not in ('ProcessPoolExecutor', 'BUMP') and getattr(v, '__module__', '') == __name__]


def save(path, x):
    x = np.asarray(x); x = np.clip(x, -1, 1)
    with wave.open(path, 'wb') as w: w.setnchannels(1 if x.ndim == 1 else 2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x * 32767).astype('<i2').tobytes())


def job(a):
    global R
    out, kind, name = a
    R = np.random.default_rng(zlib.crc32((kind + name).encode()))
    if kind == 'loop':
        y = LOOPS[name]();
        if name in ('Line', 'Room', 'Pit', 'Home', 'Drone', 'Lift', 'Suction'): y = np.stack([small(y[:, 0]), small(y[:, 1])], 1)
        y *= 0.16 / np.sqrt((y ** 2).mean()); y *= min(1, 0.95 / np.abs(y).max()); save(f'{out}/loop_{name}.wav', y); return name
    for i in range(VAR.get(name, 1)):
        y = np.asarray(globals()[name](), float); y -= y.mean()
        if name in ('Beat', 'Thud', 'Crush', 'Door', 'Sting', 'Fall', 'Stamp'): y = small(y, 0.7)
        k = min(len(y), n(0.012)); y[-k:] *= np.linspace(1, 0, k); save(f'{out}/{name}_{i}.wav', norm(y, 0.92))
    return name


if __name__ == '__main__':
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    jobs = [(out, 'shot', k) for k in SHOTS] + [(out, 'loop', k) for k in LOOPS]
    with ProcessPoolExecutor(4) as p: print(len(list(p.map(job, jobs))), 'sounds:', ' '.join(SHOTS))
