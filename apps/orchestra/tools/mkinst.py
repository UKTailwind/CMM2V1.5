"""mkinst.py: The Maximite Orchestra's instrument files (src/sampler.h's .ins) made from a SoundFont. MIT License, as cmm2img.h.

    python tools/mkinst.py soundfont/MuseScore_General.sf2 out/inst [NAME ...] [--small]

MuseScore_General.sf2 (206 MB, by S. Christian Collins from Frank Wen's FluidR3 and Michael Cowgill's mono version) is under
the MIT licence: its COPYING goes with the files made from it.

What is done to each sample, so that an instrument is a few hundred KB and costs the mixer one voice a note:
  - of several layers the loudest is kept, as it sounds at loudness 90. Strings and the like that are recorded in stereo
    keep both sides, as two voices; the rest are made mono;
  - the SoundFont's low pass filter is applied here, not by the mixer;
  - an instrument that dies away (a piano, a guitar) has its fall taken out of the sample and given to the envelope, so
    that a short loop, its ends blended, can stand for the rest of the note. The fall is measured from the sample, but is
    no faster than SLOWEST says: at the samples' own rates the band sounded thin (Peter: "less full", 16 Dec 2026);
  - every third or fourth note's sample is kept, in the range the styles use;
  - it is brought to the lowest rate that keeps its treble, its loop a whole number of samples;
  - every sample is given the instrument's level (LEVEL), measured as dB over the first half second. They are those of the
    rendering Peter liked on 16 Dec 2026 (host/render.py, the second bossa nova), so a style's volumes mean the same.
--small makes the G1's set: lower rates, shorter samples, fewer of them, strings in mono. A style is 1.2 to 1.9 MB of it, and 2.8 to
5.6 MB of the full set. Measured against the full set, a band is as loud and as balanced, but for the octave above 11 kHz."""
import os, struct, sys
import numpy as np
import sf2

# name: (bank, program, lowest and highest note, notes between samples, most samples a second, seconds kept, how it lasts)
FALLS, HOLDS = 'falls', 'holds'
TUNED = {
    'piano':          (0, 0, 28, 100, 5, 32000, 1.5, FALLS), 'electric-piano': (0, 4, 40, 96, 5, 32000, 1.3, FALLS),
    'vibraphone':     (0, 11, 53, 96, 5, 32000, 1.2, FALLS), 'organ':        (0, 16, 36, 96, 5, 32000, 1.0, HOLDS),
    'accordion':      (0, 21, 48, 96, 5, 32000, 1.2, HOLDS), 'nylon-guitar': (0, 24, 40, 88, 4, 32000, 1.2, FALLS),
    'steel-guitar':   (0, 25, 40, 88, 4, 32000, 1.2, FALLS), 'jazz-guitar':  (0, 26, 40, 88, 4, 32000, 1.2, FALLS),
    'clean-guitar':   (0, 27, 40, 88, 4, 32000, 1.2, FALLS), 'rock-guitar':  (0, 29, 40, 88, 4, 32000, 1.5, HOLDS),
    'upright-bass':   (0, 32, 24, 58, 4, 32000, 1.3, FALLS), 'finger-bass':  (0, 33, 24, 60, 4, 32000, 1.3, FALLS),
    'pick-bass':      (0, 34, 24, 60, 4, 32000, 1.3, FALLS), 'slap-bass':    (0, 36, 24, 60, 4, 32000, 1.2, FALLS),
    'violin':         (0, 40, 55, 100, 5, 32000, 1.6, HOLDS), 'warm-strings': (0, 48, 40, 96, 5, 32000, 2.2, HOLDS),
    'choir':          (0, 52, 43, 86, 5, 32000, 2.0, HOLDS), 'trumpet':      (0, 56, 52, 88, 4, 32000, 1.2, HOLDS),
    'brass':          (0, 61, 40, 88, 5, 32000, 1.2, HOLDS), 'alto-sax':     (0, 65, 49, 84, 4, 32000, 1.4, HOLDS),
    'tenor-sax':      (0, 66, 42, 78, 4, 32000, 1.4, HOLDS), 'clarinet':     (0, 71, 50, 91, 5, 32000, 1.2, HOLDS),
    'flute':          (0, 73, 59, 98, 5, 32000, 1.4, HOLDS)}
LEVEL = {'piano': -16.5, 'electric-piano': -13.4, 'organ': -14.4, 'accordion': -15.4, 'nylon-guitar': -16.5,
         'steel-guitar': -16.7, 'jazz-guitar': -13.5, 'clean-guitar': -17.9, 'rock-guitar': -15.1, 'upright-bass': -13.1,
         'finger-bass': -13.2, 'pick-bass': -14.7, 'slap-bass': -15.2, 'violin': -14.8, 'warm-strings': -15.8, 'choir': -14.6,
         'trumpet': -15.9, 'brass': -17.4, 'alto-sax': -16.9, 'tenor-sax': -16.5, 'clarinet': -14.3, 'flute': -14.1, 'vibraphone': -11.8}
KITS = {'kit-standard': 0, 'kit-rock': 16, 'kit-electronic': 24, 'kit-jazz': 32, 'kit-brush': 40}
# a drum's note: (its loudest twentieth of a second in dB, the most seconds kept)
DRUMS = {36: (-6.5, 1.0), 37: (-17.9, 0.6), 38: (-19.0, 0.9), 39: (-14.0, 0.8), 42: (-23.8, 0.5), 44: (-26.0, 0.5), 45: (-11.8, 1.2),
         46: (-18.6, 1.4), 47: (-12.0, 1.2), 49: (-13.1, 2.8), 50: (-12.7, 1.0), 51: (-20.7, 2.4), 53: (-18.1, 2.0), 54: (-18.3, 0.6),
         56: (-13.9, 0.6), 60: (-14.1, 0.6), 61: (-12.5, 0.8), 63: (-12.7, 0.8), 64: (-11.9, 0.9), 69: (-20.8, 0.4), 70: (-23.6, 0.4),
         75: (-14.1, 0.4), 81: (-19.1, 2.0)}
HATS = (42, 44, 46)
METAL = (42, 44, 46, 49, 51, 54, 69, 70)                 # (most of a band's sound above 11 kHz: a G1 has these at 32 kHz)
# the fastest a held note may die away, in dB a second (after its first quarter second, which may drop by PLUCK a second)
SLOWEST = {'piano': 6, 'electric-piano': 3, 'vibraphone': 3.5, 'nylon-guitar': 4, 'steel-guitar': 4, 'jazz-guitar': 4, 'clean-guitar': 4,
           'upright-bass': 4.5, 'finger-bass': 4, 'pick-bass': 4.5, 'slap-bass': 5}
PLUCK = 22
RELEASE = {'vibraphone': 2.5, 'electric-piano': 0.8, 'piano': 0.8, 'nylon-guitar': 0.8, 'steel-guitar': 0.8, 'jazz-guitar': 0.8,
           'clean-guitar': 0.8, 'upright-bass': 0.5}      # at least, in seconds to fall by 100 dB
# where a drum sits, -64 to 63, as an audience hears a kit (the congas to the left, away from it)
PLACE = {42: 18, 44: 18, 46: 18, 45: 24, 47: 4, 50: -16, 49: -24, 51: 28, 53: 28, 54: 20, 56: 14, 60: -30, 61: -38, 63: -30, 64: -40,
         69: 34, 70: 34, 75: -22, 81: 38, 38: -4, 37: -6}
# warmer than it was recorded: dB taken from 3 kHz up, none below 600 Hz, to sit in the band as the liked recording's did
TONE = {'nylon-guitar': -6, 'steel-guitar': -3, 'warm-strings': -4}
BRIGHT = {'nylon-guitar': 22, 'steel-guitar': 26, 'jazz-guitar': 16, 'clean-guitar': 24, 'piano': 24, 'electric-piano': 18,
          'upright-bass': 22, 'finger-bass': 24, 'vibraphone': 16, 'trumpet': 22, 'brass': 22, 'violin': 24, 'alto-sax': 24, 'tenor-sax': 24}


def db(x):
    return 20 * np.log10(max(x, 1e-9))


def lowpass(x, rate, hz, q=0.0):
    """two poles, as a SoundFont's filter; q its resonance in dB"""
    if hz >= 0.45 * rate:
        return x
    w = 2 * np.pi * hz / rate
    a = np.sin(w) / (2 * 10 ** (max(q - 3.01, -3.01) / 20))
    b = np.array([(1 - np.cos(w)) / 2, 1 - np.cos(w), (1 - np.cos(w)) / 2]) / (1 + a)
    a1, a2 = -2 * np.cos(w) / (1 + a), (1 - a) / (1 + a)
    n = 1 << int(np.ceil(np.log2(len(x) + 4096)))   # (by its frequency response: the sample is at rest at both ends)
    z = np.exp(-2j * np.pi * np.arange(n // 2 + 1) / n)
    return np.fft.irfft(np.fft.rfft(x, n) * (b[0] + b[1] * z + b[2] * z * z) / (1 + a1 * z + a2 * z * z), n)[:len(x)]


def resample(x, at, step):
    """x read at the places at (step apart), through a windowed sinc that cuts what the new rate cannot hold"""
    cut, half = min(1.0, 0.94 / step), 24
    half = int(half / cut)
    out = np.empty(len(at))
    pad = np.concatenate([np.zeros(half), x, np.zeros(half + 2)])
    for k in range(0, len(at), 4096):
        p = at[k:k + 4096]
        i = np.floor(p).astype(int)
        j = np.arange(-half + 1, half + 1)
        t = (i[:, None] + j) - p[:, None]
        w = cut * np.sinc(cut * t) * (0.5 + 0.5 * np.cos(np.pi * np.clip(t / half, -1, 1)))
        out[k:k + 4096] = (pad[np.clip(i[:, None] + j + half, 0, len(pad) - 1)] * w).sum(1)
    return out


def treble(x, rate, floor=58):
    """the highest frequency that is ever within floor dB of the loudest: the attack's, mostly, which is what a lower rate
    would dull"""
    w = 1024
    hop = [x[i:i + w] for i in range(0, max(1, len(x) - w), w // 2)]
    s = np.max([np.abs(np.fft.rfft(np.pad(h, (0, w - len(h))) * np.hanning(w))) for h in hop], axis=0)
    s = np.convolve(s, np.ones(5) / 5, 'same')
    return (np.nonzero(s > s.max() * 10 ** (-floor / 20))[0].max() + 1) * rate / w


def sound(font, zones):
    """what a note's zones sound: the loudest, with its other side if it is half of a stereo pair: mono, its rate, loop,
    pitch, and the zone"""
    z = min(zones, key=lambda z: z[sf2.ATTENUATION])
    x, rate, loop, root = font.audio(z)
    kind, link = font.samples[z[sf2.SAMPLE]][9], font.samples[z[sf2.SAMPLE]][8]
    if kind in (2, 4):                              # 2 the right, 4 the left
        for o in zones:
            if o is not z and o[sf2.SAMPLE] == link:
                y, r2, l2, ro2 = font.audio(o)
                if r2 == rate and ro2 == root and l2 == loop:
                    n = min(len(x), len(y))
                    m = (x[:n] + y[:n]) / 2
                    if db(np.sqrt((m ** 2).mean())) > db(np.sqrt((x[:n] ** 2).mean())) - 4:     # (else they cancel: one side)
                        x = m
                break
    fc = 8.176 * 2 ** ((z[sf2.FILTER_FC] + 0.7 * max(0, z[sf2.MODENV_FC]) - 300) / 1200)        # (300: at loudness 90)
    return lowpass(x, rate, fc, z[sf2.FILTER_Q] / 10), rate, loop, root, z


def warm(x, rate, db3k):
    f = np.fft.rfftfreq(len(x), 1 / rate)
    g = np.interp(np.log2(np.maximum(f, 1)), [np.log2(600), np.log2(3000)], [0, db3k])
    return np.fft.irfft(np.fft.rfft(x) * 10 ** (g / 20), len(x))


def slope(x, rate, a, b):
    """how fast the sound falls from a to b seconds, in dB a second"""
    w = int(0.05 * rate)
    t = np.arange(int(a * rate), min(int(b * rate), len(x)) - w, w)
    if len(t) < 4:
        return 0
    e = [db(np.sqrt((x[i:i + w] ** 2).mean())) for i in t]
    return max(0, -np.polyfit(t / rate, e, 1)[0])


def level_out(x, rate, fall):
    """the sample with its dying away taken out, for an envelope that falls by fall dB a second to put back: its first
    twentieth of a second as it is, then a drop of no more than PLUCK dB a second to a quarter of a second, then level"""
    w = max(8, int(0.005 * rate))
    e = np.convolve(x ** 2, np.ones(6 * w) / (6 * w), 'same')[::w]
    e = 10 * np.log10(e + 1e-12)
    t = np.arange(len(e)) * w / rate
    want = e + fall * t
    for i in range(1, len(e)):
        if t[i] > 0.05:
            want[i] = max(want[i] if t[i] < 0.25 else -999, want[i - 1] - (PLUCK * w / rate if t[i] < 0.25 else 0))
    g = np.minimum(want - e, 45)
    g = np.convolve(np.pad(g, 4, 'edge'), np.ones(9) / 9, 'valid')
    return x * 10 ** (np.interp(np.arange(len(x)), np.arange(len(e)) * w, g) / 20)


def find_loop(x, rate, end, hz):
    """a loop that ends at end or a little before it: the length, 0.12 s to 0.5 s, whose start is most like its end; its end
    is then blended into what comes before its start, so the join is smooth"""
    w = int(0.03 * rate)
    best = (-2, 0, 0)
    for e in range(end, int(0.7 * end), -max(1, int(0.043 * rate))):
        tail = x[e - w:e]
        lo, hi = int(0.12 * rate), min(int(0.5 * rate), e - 2 * w)
        o = x[e - hi - w:e - lo]                    # (every length at once: a correlation)
        c = np.correlate(o, tail, 'valid')
        p = np.cumsum(np.concatenate([[0], o ** 2]))
        c = c / (np.sqrt((tail ** 2).sum() * (p[w:] - p[:-w])) + 1e-12)
        k = int(np.argmax(c))
        if c[k] > best[0] + 0.004:
            best = (c[k], hi - k, e)
        if best[0] > 0.993:
            break
    c, n, end = best
    y = x[:end].copy()
    f = np.linspace(0, 1, w)
    y[end - w:end] = x[end - w:end] * np.cos(f * np.pi / 2) ** 2 + x[end - n - w:end - n] * np.sin(f * np.pi / 2) ** 2
    return y, (end - n, end), c


def zone(**k):
    return struct.pack('<4B i 4I 2H 2H H h b B H', k['lo'], k['hi'], 0, 127, int(round(k['root'])), k['rate'], k['start'], k['end'],
                       k['loop'], k['attack'], k['hold'], k['decay'], k['release'], k['sustain'], k['gain'], k['pan'], k['choke'], k['bright'])


def to_int(x):
    """16 bits, at full level; and the gain that puts it back, in 1/100 dB"""
    p = np.abs(x).max() / 0.98
    return np.clip(np.round(x / p * 32767), -32768, 32767).astype('<i2'), p


def tuned(font, name, small):
    bank, prog, low, high, gap, most, keep, kind = TUNED[name]
    if small:
        gap, most, keep = gap + 2, min(most, 22050), keep * 0.65
    keys = {}                                       # each note's sample, and the notes that share one
    for k in range(low, high + 1):
        zs = font.playing(bank, prog, k, 90)
        if zs:
            keys[k] = min(zs, key=lambda z: z[sf2.ATTENUATION])[sf2.SAMPLE]
    groups = {}
    for k, s in keys.items():
        groups.setdefault(s, []).append(k)
    centre = []                                     # the note each sample is nearest to its own pitch on
    for s, ks in groups.items():
        root = font.samples[s][6]
        centre.append((min(ks, key=lambda k: abs(k - root)), s))
    centre.sort()
    kept = [centre[0]]
    for c in centre[1:]:
        if c[0] - kept[-1][0] >= gap:
            kept.append(c)
    zones, data, at, report = [], [], 0, []
    sides = []
    for i, (key, _) in enumerate(kept):
        lo = 0 if i == 0 else (kept[i - 1][0] + key) // 2 + 1
        hi = 127 if i + 1 == len(kept) else (key + kept[i + 1][0]) // 2
        zs = font.playing(bank, prog, key, 90)
        left, right = ([z for z in zs if side * z[sf2.PAN] > 200] for side in (-1, 1))
        if kind == HOLDS and left and right and not small:
            sides += [(key, lo, hi, left, -44), (key, lo, hi, right, 44)]
        else:
            sides.append((key, lo, hi, zs, 0))
    for key, lo, hi, zs, pan in sides:
        x, rate, loop, root, z = sound(font, zs)
        x = warm(x, rate, TONE.get(name, 0))
        hz = 440 * 2 ** ((root - 6900) / 1200)
        attack, hold, decay = (sf2.seconds(z[g]) for g in (sf2.ATTACK, sf2.HOLD, sf2.DECAY))
        sustain = min(100, max(0, z.get(sf2.SUSTAIN, 0) / 10))
        own = 100 / decay if decay > 0.02 and sustain > 3 else 0                                  # (its envelope's fall, dB a second)
        join = 1.0
        if kind == FALLS:
            if loop:                                # its own loop gone round for long enough to be measured and cut
                a, b = loop
                need = int((keep + 1.2) * rate)
                while len(x[:b]) < need and b - a > 8:
                    x = np.concatenate([x[:b], np.tile(x[a:b], 1 + (need - b) // (b - a))])
                    b = len(x)
            n = min(int(keep * rate), len(x) - int(0.05 * rate))
            lead = int(np.argmax(np.abs(x) > 0.02 * np.abs(x).max()))                             # (silence before the note)
            x = x[max(0, lead - 8):]
            n = min(n, len(x) - 64)
            fall = min(slope(x, rate, 0.45 * n / rate, 1.6 * n / rate) + own, SLOWEST.get(name, 6))
            x = level_out(x[:n], rate, fall)
            x, loop, join = find_loop(x, rate, n, hz)
            attack = 0 if attack < 0.004 else attack
            sustain, decay = 100, 100 / max(fall, 1.5)
        else:
            if not loop:
                loop = (len(x) // 2, len(x))
            a, b = loop
            if a > keep * rate:                     # (a late loop: moved earlier, a new one found there)
                x, loop, join = find_loop(x, rate, int(keep * rate), hz)
            else:
                x = x[:b]
            if own == 0:
                sustain, decay = 0, 10
        a, b = loop
        top = treble(x, rate)
        new = min(most, max(11025 if small else 22050, 2.2 * top), rate)
        size = max(8, round((b - a) * new / rate))  # the loop a whole number of samples
        step = (b - a) / size
        before = int(a / step)
        places = b - (np.arange(before + size)[::-1] + 1) * step
        y = resample(np.concatenate([x[:b], np.tile(x[a:b], 1 + 200 // max(1, b - a))[:200]]), places, step)
        new = rate / step
        w = min(int(0.5 * new), len(y))             # the level, over the first half second, the envelope's fall counted
        env = 10 ** (-np.minimum(np.arange(w) / new / max(decay, 0.01) * 100, sustain) / 20)
        level = db(np.sqrt(((y[int(0.05 * new):w] * env[int(0.05 * new):]) ** 2).mean()))
        s, p = to_int(y)
        gain = LEVEL[name] - level + db(p) - (3 if pan else 0)
        zones.append(zone(lo=lo, hi=hi, root=root, rate=int(round(new)), start=at, end=at + len(s), loop=at + before,
                          attack=int(attack * 1000), hold=int(hold * 1000) if kind == HOLDS else 0, decay=int(min(decay, 60) * 1000),
                          release=int(min(max(sf2.seconds(z[sf2.RELEASE]), RELEASE.get(name, 0.4)), 4) * 1000),
                          sustain=int(sustain * 100), gain=int(round(gain * 100)), pan=pan, choke=0, bright=BRIGHT.get(name, 0)))
        data.append(np.concatenate([s, s[before:before + 2]]))
        at += len(s) + 2
        report.append('%d:%.1fk %.2fs %+.1fdB/s %.2f' % (key, new / 1000, len(s) / new, -100 / decay if sustain else 0, join))
    return zones, data, report


def kit(font, name, small):
    prog = KITS[name]
    zones, data, at, report = [], [], 0, []
    for note, (want, keep) in DRUMS.items():
        zs = font.playing(128, prog, note, 90)
        if not zs:
            report.append('%d none' % note)
            continue
        x, rate, loop, root, z = sound(font, zs)
        if small:
            keep *= 0.6
        n = int(keep * rate)
        if loop and loop[1] < n:
            x = np.concatenate([x[:loop[1]], np.tile(x[loop[0]:loop[1]], 1 + (n - loop[1]) // (loop[1] - loop[0]))])
        x = x[:n].copy()
        lead = int(np.argmax(np.abs(x) > 0.01 * np.abs(x).max()))
        x = x[max(0, lead - 4):]
        t = np.arange(len(x)) / rate                # its envelope put into the sample
        hold, decay = sf2.seconds(z[sf2.HOLD]), sf2.seconds(z[sf2.DECAY])
        if decay > 0.01:
            x *= 10 ** (-np.minimum((t - hold).clip(0) / decay * 100, min(100, z.get(sf2.SUSTAIN, 0) / 10)) / 20)
        e = np.sqrt(np.convolve(x ** 2, np.ones(int(0.02 * rate)) / int(0.02 * rate), 'same'))
        loudest = e.max()
        end = len(x) - int(np.argmax(e[::-1] > loudest * 0.0015))                                # (cut where it is 56 dB down)
        x = x[:end]
        w = min(len(x) // 3, int((0.15 if keep < 1.5 else 0.8) * rate))
        x[-w:] *= np.linspace(1, 0, w) ** 1.5
        new = min(44100 if not small else 32000 if note in METAL else 22050, max(11025, 2.2 * treble(x, rate, 50)), rate)
        y = resample(x, np.arange(int(len(x) * new / rate)) * rate / new, rate / new)
        w = int(0.05 * new)
        e = np.convolve(y ** 2, np.ones(w) / w)
        level = 10 * np.log10(e.max())
        s, p = to_int(y)
        bend = (z.get(sf2.SCALE, 100) == 0)
        pitch = note * 100 if bend else root        # (heard at this note alone, so only its own offset matters)
        zones.append(zone(lo=note, hi=note, root=pitch, rate=int(round(new)), start=at, end=at + len(s), loop=0xFFFFFFFF, attack=0, hold=0,
                          decay=60000, release=500, sustain=0, gain=int(round((want - level + db(p)) * 100)),
                          pan=PLACE.get(note, 0), choke=1 if note in HATS else 0, bright=0))
        data.append(np.concatenate([s, np.zeros(2, '<i2')]))
        at += len(s) + 2
        report.append('%d:%.1fk %.2fs' % (note, new / 1000, len(s) / new))
    return zones, data, report


def main():
    arg = [x for x in sys.argv[1:] if not x.startswith('--')]
    small = '--small' in sys.argv
    font = sf2.SoundFont(arg[0])
    os.makedirs(arg[1], exist_ok=True)
    total = 0
    for name in arg[2:] or list(TUNED) + list(KITS):
        zones, data, report = (kit if name in KITS else tuned)(font, name, small)
        body = np.concatenate(data).astype('<i2')
        with open(os.path.join(arg[1], name + '.ins'), 'wb') as f:
            f.write(struct.pack('<IHHI20s', 0x534E494F, 1, len(zones), len(body), name.encode()[:19]) + b''.join(zones) + body.tobytes())
        size = 32 + len(b''.join(zones)) + 2 * len(body)
        total += size
        print('%-15s %4d KB, %2d samples: %s' % (name, size // 1024, len(zones), '; '.join(report)))
    print('in all %d KB' % (total // 1024))


if __name__ == '__main__':
    main()
