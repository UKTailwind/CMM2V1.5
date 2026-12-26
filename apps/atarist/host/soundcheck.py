#!/usr/bin/env python3
"""soundcheck.py: is the sound right? It takes the PC test's samples and its list of the ST's writes to the YM2149

    st_bench tos.img sound.st -frames 2400 -wav t.wav ; python3 soundcheck.py t.wav         (needs numpy)

and works out from the writes alone, tick by tick, what the chip's output is, and from that what the samples should be; says how far the
file's are from them; then measures the test disk's (host/testdisks.py's sound.st) notes, volumes and samples in the file itself. MIT License."""
import re, sys, os
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
CPU = 8021247
TICK = CPU / 32                                 # 8 of the chip's clocks
LEVEL = [int(x) * 4 / 3 for x in re.search(r'ym_level\[32\] = \{([^}]*)\}', open(
    os.path.join(HERE, '../esp32ste/components/atari_st/psg.c')).read()).group(1).replace(' ', '').replace('\n', '').strip(',').split(',')]


def envelope(shape, n):
    """the datasheet's shapes: the 5-bit volume at steps n"""
    cont, att, alt, hold = shape >> 3 & 1, shape >> 2 & 1, shape >> 1 & 1, shape & 1
    ramp, at = n // 32, n % 32
    first = at if att else 31 - at
    if not cont: return np.where(ramp == 0, first, 0)
    if hold: return np.where(ramp == 0, first, 31 if att ^ alt else 0)
    down = (ramp & 1) & alt ^ (0 if att else 1)
    return np.where(down == 1, 31 - at, at)


def chip(log, end):
    """the sum of the three channels at every tick"""
    x = np.zeros(end)
    bits, s = np.empty(1 << 17, np.uint8), 1                         # the noise: 17 bits, taps 0 and 3
    for i in range(len(bits)): bits[i] = s & 1; s = s >> 1 | ((s ^ s >> 3) & 1) << 16
    reg = [0] * 14; reg[7] = 63
    out, cnt, ncnt, npos, ecnt, estep = [0] * 3, [0] * 3, 0, 0, 0, 0
    log.append((end, 99, 0))
    now = 0
    for at, r, v in log:
        at = min(at, end)
        n = at - now
        if n > 0:
            t = np.arange(n)
            ch = [reg[8 + c] & 31 for c in range(3)]
            # (as the app's: noise that nobody hears does not move on)
            if any(ch[c] and not reg[7] >> 3 + c & 1 for c in range(3)):
                np_ = max(reg[6] & 31, 1) * 2
                noise = bits[(npos + (ncnt + t) // np_) % 131071]
                npos += (ncnt + n) // np_; ncnt = (ncnt + n) % np_
            else: noise = bits[npos % 131071]
            ep = max(reg[11] | reg[12] << 8, 1)
            e = envelope(reg[13] & 15, estep + (ecnt + t) // ep) if any(c & 16 for c in ch) else 0
            estep += (ecnt + n) // ep; ecnt = (ecnt + n) % ep
            for c in range(3):
                p = max(reg[2 * c] | (reg[2 * c + 1] & 15) << 8, 1)
                if ch[c]:
                    tone = out[c] ^ ((cnt[c] + t) // p & 1)
                    on = (tone | reg[7] >> c & 1) & (noise | reg[7] >> 3 + c & 1)
                    vol = np.array(LEVEL)[e] if ch[c] & 16 else LEVEL[ch[c] * 2 + 1]
                    x[now:at] += on * vol
                out[c] ^= (cnt[c] + n) // p & 1; cnt[c] = (cnt[c] + n) % p
        now = at
        if r > 13: break
        reg[r] = v
        for c in range(3): cnt[c] = min(cnt[c], max(reg[2 * c] | (reg[2 * c + 1] & 15) << 8, 1) - 1)
        ncnt = min(ncnt, max(reg[6] & 31, 1) * 2 - 1)
        ecnt = min(ecnt, max(reg[11] | reg[12] << 8, 1) - 1)
        if r == 13: ecnt = estep = 0
    return x


def samples(x, rate, n):
    """each sample: x's average over the two samples' time around it, weighted as a triangle"""
    a = np.arange(len(x)) * (rate / TICK)
    b = a + rate / TICK
    k = np.floor(a).astype(np.int64)
    cut = np.minimum(b, k + 1)
    out = np.zeros(n + 3)
    for lo, hi, i in ((a, cut, k), (cut, b, k + 1)):                 # a tick's two parts: the second mostly empty
        w = hi - lo; mid = (lo + hi) / 2 - i
        out += np.bincount(np.minimum(i, n + 2), x * w * (1 - mid), n + 3)
        out += np.bincount(np.minimum(i + 1, n + 2), x * w * mid, n + 3)
    return out[:n]


def main():
    f = open(sys.argv[1], 'rb').read()
    rate = int.from_bytes(f[24:28], 'little')
    y = np.frombuffer(f[44:], '<i2').astype(float)
    log = [tuple(map(int, l.split())) for l in open(sys.argv[1] + '.log')]
    x = chip(log, int((len(y) + 2) / rate * TICK))
    v = samples(x, rate, len(y))
    dc = 0.0; want = np.empty(len(v))
    for i, s in enumerate(v): dc += (s - dc) / 2048; want[i] = s - dc
    want = np.clip(want, -32768, 32767)
    err = y - want
    print('%d samples, %d writes; loudest %d and %d; furthest from what they should be %.1f, usually %.2f (of 32768)' %
          (len(y), len(log), y.min(), y.max(), abs(err).max(), err.std()))
    if abs(err).max() > 40:
        i = int(abs(err).argmax()); print('  worst at %.4f s: %d, should be %.0f' % (i / rate, y[i], want[i]))

    # the test disk's notes, from its first tone on: where a VBL's wait of 15 or more gives time to measure
    def pitch(t0, t1):
        s = y[int(t0 * rate):int(t1 * rate)]; s = s - s.mean()
        p = abs(np.fft.rfft(s * np.hanning(len(s)), 1 << 20))
        return p[1:].argmax() * rate / (1 << 20) + rate / (1 << 20), s
    changes = [(at, r, v) for at, r, v in log if at > 100]
    marks = [at / TICK for at, r, v in changes if r < 6 and r % 2]                          # each note's second register
    names = 'C D E F G A B C2'.split()
    st = [261.63, 293.66, 329.63, 349.23, 392.0, 440.0, 493.88, 523.25]
    if len(marks) >= 8:
        print('  the scale:  ' + '  '.join('%s %.1f (%+.1f cents)' % (n, p, 1200 * np.log2(p / w)) for n, w, p in
              ((n, w, pitch(m + .03, m + .27)[0]) for n, w, m in zip(names, st, marks))))
    loud = [at for at, r, v in changes if r == 8]
    set_to = [v for at, r, v in changes if r == 8]
    run = [i for i in range(len(loud) - 14) if set_to[i] == 15 and set_to[i:i + 15] == list(range(15, 0, -1))]
    if run:
        rms = []
        for at in loud[run[0]:run[0] + 15]:
            s = y[int((at / TICK + .03) * rate):int((at / TICK + .11) * rate)]; rms.append(s.std())
        print('  volumes 15 to 1, dB below the first: ' + ' '.join('%.1f' % (20 * np.log10(r / rms[0])) for r in rms))
    s = [at for at, r, v in changes if r == 8]                                              # the sampled sound: writes 78 us apart
    fast = [a for a, b in zip(s, s[1:]) if b - a < 30]
    if fast:
        p, _ = pitch(fast[0] / TICK + .02, fast[0] / TICK + .5)
        gaps = np.diff([a for a in fast])
        print('  the sampled note: %.1f Hz (440); its writes %.2f us apart on average, %.0f to %.0f' %
              (p, gaps.mean() / TICK * 1e6, gaps.min() / TICK * 1e6, gaps.max() / TICK * 1e6))


main()
