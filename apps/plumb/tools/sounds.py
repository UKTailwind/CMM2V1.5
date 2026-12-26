"""sounds.py: Plumb's sounds, made from noise, sines and patience. 11,025 Hz, 16-bit. GPL-2.0 (LICENSE)"""
import struct
import numpy as np

R = 11025


def t(sec):
    return np.arange(int(sec * R)) / R


def hiss(sec, seed):
    return np.random.default_rng(seed).normal(0, 1, int(sec * R))


def low(x, hz, times=1):
    a = 1 - np.exp(-2 * np.pi * np.asarray(hz, float) / R)
    a = np.broadcast_to(a, x.shape)
    for _ in range(times):
        y, o = 0.0, np.empty_like(x)
        for i in range(len(x)):
            y += a[i] * (x[i] - y)
            o[i] = y
        x = o
    return x


def band(x, lo, hi):
    y = low(x, hi, 2)
    return y - low(y, lo)


def ends(x, a=0.004, b=0.02):
    n, m = int(a * R), int(b * R)
    x = x.copy()
    x[:n] *= np.linspace(0, 1, n)
    x[-m:] *= np.linspace(1, 0, m)
    return x


def norm(x, peak):
    return x / np.abs(x).max() * peak


def bell(sec, f, parts=((1, 1, 1), (2.76, 0.5, 2), (5.4, 0.22, 3.6), (8.9, 0.1, 6)), decay=3.0):
    x = t(sec)
    return sum(a * np.sin(2 * np.pi * f * m * x) * np.exp(-x * decay * d) for m, a, d in parts if f * m < 5000)


def wav(x, loop=False):
    d = (np.clip(x, -1, 1) * 32767).astype('<i2').tobytes()
    fmt = struct.pack('<HHIIHH', 1, 1, R, R * 2, 2, 16)
    body = b'WAVEfmt ' + struct.pack('<I', 16) + fmt
    if loop:                                            # (a cue at the start: the engine goes back to it)
        body += b'cue ' + struct.pack('<IIIIIIII', 28, 1, 1, 0, 0x61746164, 0, 0, 0)
    body += b'data' + struct.pack('<I', len(d)) + d
    return b'RIFF' + struct.pack('<I', len(body)) + body


def drone(sec, notes, seed, air):
    """a chord that has no beginning: every part of it goes round a whole number of times"""
    x = t(sec)
    n = len(x)
    out = np.zeros(n)
    rng = np.random.default_rng(seed)
    for f, a in notes:
        for det in (-1, 0, 1):
            k = round(f * sec) + det * 2
            slow = 1 + 0.45 * np.sin(2 * np.pi * (rng.integers(1, 4)) * x / sec + rng.random() * 6.28)
            for h, ha in ((1, 1), (2, 0.35), (3, 0.16), (4, 0.06)):
                out += a * ha * slow * np.sin(2 * np.pi * k * h * x / sec + rng.random() * 6.28)
    spec = np.zeros(n // 2 + 1, complex)                # and wind, that goes round too
    fr = np.arange(n // 2 + 1) / sec
    shape = np.exp(-((np.log(np.maximum(fr, 1)) - np.log(260)) / 0.6) ** 2)
    spec += shape * (rng.normal(size=len(fr)) + 1j * rng.normal(size=len(fr)))
    wind = np.fft.irfft(spec, n)
    out = norm(out, 1) + air * norm(wind, 1) * (1 + 0.5 * np.sin(2 * np.pi * 2 * x / sec))
    return norm(out, 0.5)


def sounds():
    out = {}
    for i in range(4):                                  # a step on stone
        s = band(hiss(0.13, 10 + i), 250, 1500 + i * 160) * np.exp(-t(0.13) * 48)
        s = norm(s, 1) + 0.8 * np.sin(2 * np.pi * (92 + i * 7) * t(0.13)) * np.exp(-t(0.13) * 42)
        out['step%d' % (i + 1)] = ends(norm(s, 0.33))
    x = t(0.95)                                         # the room turns: stone on stone, and a groan under it
    env = np.sin(np.pi * np.clip(x / 0.95, 0, 1)) ** 0.7
    g = band(hiss(0.95, 20), 70, 420) * (1 + 0.8 * np.sin(2 * np.pi * (17 + 10 * x) * x))
    groan = np.sin(2 * np.pi * (52 * x + 18 * np.sin(np.pi * x / 0.95))) + 0.5 * np.sin(2 * np.pi * (79 * x + 20 * np.sin(np.pi * x / 0.95)))
    out['turn'] = ends(norm((norm(g, 1) + 0.55 * groan) * env, 0.75), 0.02, 0.05)
    for i in range(2):                                  # a stone lands
        x = t(0.6)
        s = np.sin(2 * np.pi * (58 + 5 * i) * x * (1 + 0.5 * np.exp(-x * 30))) * np.exp(-x * 9)
        s += 0.9 * norm(band(hiss(0.6, 30 + i), 100, 900), 1) * np.exp(-x * 24)
        out['thud%d' % (i + 1)] = ends(norm(s, 0.9), 0.001)
    x = t(0.35)                                         # a cork: a hollow box
    s = np.sin(2 * np.pi * 235 * x) * np.exp(-x * 26) + 0.6 * np.sin(2 * np.pi * 391 * x) * np.exp(-x * 38) + 0.4 * norm(band(hiss(0.35, 40), 400, 2500), 1) * np.exp(-x * 60)
    out['cork'] = ends(norm(s, 0.6), 0.001)
    x = t(0.7)                                          # a gate slides, and stops
    s = norm(band(hiss(0.7, 50), 300, 2200), 1) * (0.5 + 0.5 * np.sign(np.sin(2 * np.pi * 24 * x))) * (x < 0.5) * 0.6
    s += np.where(x > 0.5, bell(0.7, 180, decay=1) * 0 + np.sin(2 * np.pi * 210 * (x - 0.5)) * np.exp(-np.maximum(x - 0.5, 0) * 30) + 0.5 * np.sin(2 * np.pi * 533 * (x - 0.5)) * np.exp(-np.maximum(x - 0.5, 0) * 40), 0)
    out['gate'] = ends(norm(s, 0.6))
    out['padon'] = ends(norm(bell(0.7, 523.25) + np.concatenate([np.zeros(900), bell(0.7, 783.99)[:-900]]), 0.5))
    out['padoff'] = ends(norm(bell(0.6, 523.25, decay=5) + np.concatenate([np.zeros(900), bell(0.6, 392.0, decay=5)[:-900]]), 0.4))
    x = t(0.32)                                         # no: a dull knock, twice
    k = np.sin(2 * np.pi * 105 * x) * np.exp(-x * 40)
    out['no'] = ends(norm(k + np.concatenate([np.zeros(1200), k[:-1200]]) * 0.8, 0.6), 0.001)
    x = t(1.1)                                          # falling into the sky
    out['fall'] = ends(norm(band(hiss(1.1, 60), 200 + 0 * x, 500 + 1500 * x) * np.clip(x * 2.2, 0, 1), 0.55), 0.05, 0.25)
    x = t(0.5)                                          # you land
    s = norm(band(hiss(0.25, 70), 120, 800), 1) * np.exp(-t(0.25) * 30) + np.sin(2 * np.pi * 70 * t(0.25)) * np.exp(-t(0.25) * 22)
    out['land'] = ends(norm(s, 0.6), 0.001)
    win = np.zeros(int(2.6 * R))                        # the way out: a chord let go, one bell at a time
    for i, f in enumerate((293.66, 440.0, 587.33, 739.99, 880.0, 1174.66)):
        b = bell(2.0, f, decay=1.6)
        at = int(i * 0.11 * R)
        win[at:at + len(b)] += b[:len(win) - at] * (0.9 - i * 0.08)
    out['out'] = ends(norm(win, 0.7), 0.002, 0.3)
    out['undo'] = ends(norm(bell(0.4, 440.0, decay=7)[::-1], 0.35), 0.03, 0.01)
    out['tick'] = ends(norm(bell(0.09, 880.0, decay=20), 0.35), 0.001)
    # three airs, for three storeys of the house
    out['air1'] = drone(8, ((73.42, 1), (110.0, 0.7), (146.83, 0.5), (220.0, 0.22)), 1, 0.10)
    out['air2'] = drone(8, ((65.41, 1), (98.0, 0.7), (155.56, 0.4), (233.08, 0.2)), 2, 0.16)
    out['air3'] = drone(8, ((61.74, 1), (92.5, 0.6), (185.0, 0.4), (277.18, 0.25)), 3, 0.30)
    return {k: wav(v, k.startswith('air')) for k, v in out.items()}
