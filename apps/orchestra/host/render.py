"""render.py: a song and a style played by sampled instruments into a WAV file, on the PC: how the CMM2's own mixer should
sound, to judge styles by. MIT License, as cmm2img.h.

    python render.py SONG.txt OUT.wav [--style NAME] [--take N] [--level L] [--rate 44100] [--bank FILE.dls]

The instruments are a DLS bank's; without --bank Windows's own (gm.dls, 22 kHz samples). That bank is Microsoft's and
Roland's: it is for listening on this PC only, and nothing of it goes into The Maximite Orchestra."""
import math, os, struct, sys, wave
import numpy as np
import arrange as a

WET = {'drums': 0.10, 'bass': 0.03, 'guitar': 0.16, 'piano': 0.18, 'vibes': 0.28, 'strings': 0.30, 'congas': 0.16}


class Bank:
    """a DLS file's instruments: regions of keys, each a looped sample and its envelope"""
    def __init__(self, path):
        self.d = d = open(path, 'rb').read()
        self.ins, self.pool, waves = {}, [], {}
        for i, b, e in self.chunks(12, len(d)):
            if i == b'ptbl':
                size, n = struct.unpack_from('<II', d, b)
                self.pool = list(struct.unpack_from('<%dI' % n, d, b + size))
            elif i == b'LIST' and d[b:b + 4] == b'wvpl':
                waves = {x - 8 - (b + 4): (x, y) for _, x, y in self.chunks(b + 4, e)}
        for i, b, e in self.chunks(12, len(d)):
            if i == b'LIST' and d[b:b + 4] == b'lins':
                for _, x, y in self.chunks(b + 4, e):
                    self.instrument(x, y)
        self.waves, self.cache = waves, {}

    def chunks(self, b, e):
        while b + 8 <= e:
            n = struct.unpack_from('<I', self.d, b + 4)[0]
            yield self.d[b:b + 4], b + 8, b + 8 + n
            b += 8 + n + (n & 1)

    def art(self, b, e):
        """the volume envelope's blocks: attack, decay, sustain, release"""
        eg = {}
        for i, x, y in self.chunks(b, e):
            if i in (b'art1', b'art2'):
                size, n = struct.unpack_from('<II', self.d, x)
                for k in range(n):
                    src, ctl, dst, _, scale = struct.unpack_from('<HHHHi', self.d, x + size + 12 * k)
                    if src == 0 and ctl == 0:
                        eg[dst] = scale
        return eg

    def wsmp(self, b):
        size, note, tune, gain, _, loops = struct.unpack_from('<IHhiII', self.d, b)
        loop = struct.unpack_from('<IIII', self.d, b + size)[2:] if loops else None
        return note, tune, gain, loop

    def instrument(self, b, e):
        regions, eg, key = [], {}, None
        for i, x, y in self.chunks(b + 4, e):
            kind = self.d[x:x + 4]
            if i == b'insh':
                _, bank, prog = struct.unpack_from('<III', self.d, x)
                key = (bool(bank & 0x80000000), bank & 0x7F7F, prog)
            elif i == b'LIST' and kind in (b'lart', b'lar2'):
                eg = self.art(x + 4, y)
            elif i == b'LIST' and kind == b'lrgn':
                for _, u, v in self.chunks(x + 4, y):
                    g = dict(eg=None, wsmp=None, group=0)
                    for j, p, q in self.chunks(u + 4, v):
                        if j == b'rgnh':
                            g['lo'], g['hi'], g['vlo'], g['vhi'], _, g['group'] = struct.unpack_from('<HHHHHH', self.d, p)
                        elif j == b'wsmp': g['wsmp'] = self.wsmp(p)
                        elif j == b'wlnk': g['wave'] = struct.unpack_from('<I', self.d, p + 8)[0]
                        elif j == b'LIST' and self.d[p:p + 4] in (b'lart', b'lar2'): g['eg'] = self.art(p + 4, q)
                    regions.append(g)
        for g in regions:
            g['eg'] = g['eg'] or eg
        self.ins[key] = regions

    def sample(self, n):
        if n not in self.cache:
            b, e = self.waves[self.pool[n]]
            rate = data = smp = None
            for i, x, y in self.chunks(b + 4, e):
                if i == b'fmt ': rate = struct.unpack_from('<I', self.d, x + 4)[0]
                elif i == b'data': data = np.frombuffer(self.d, '<i2', (y - x) // 2, x).astype(np.float64) / 32768
                elif i == b'wsmp': smp = self.wsmp(x)
            self.cache[n] = (rate, data, smp)
        return self.cache[n]

    def find(self, drum, prog, note, vel):
        for key in ((drum, 0, prog), (drum, 0, 0)):
            for g in self.ins.get(key, []):
                if g['lo'] <= note <= g['hi'] and g['vlo'] <= vel <= max(g['vhi'], 1):
                    return g
        return None


def seconds(v, default):
    return default if v is None else 0.0 if v == -0x80000000 else 2 ** (v / 65536 / 1200)


def note_audio(bank, rate, drum, prog, note, vel, length):
    g = bank.find(drum, prog, note, vel)
    if g is None:
        return None
    sr, data, smp = bank.sample(g['wave'])
    unity, tune, gain, loop = g['wsmp'] or smp or (60, 0, 0, None)
    eg = g['eg']
    attack, decay, release = seconds(eg.get(0x206), 0.001), seconds(eg.get(0x207), 10), seconds(eg.get(0x209), 0.05)
    sustain = eg.get(0x20A, 1000 * 65536) / 65536 / 1000
    release = min(max(release, 0.05 if drum else 0.16), 3)   # (a string damped by a finger takes a moment to stop)
    if drum:
        length = max(length, 2.5)                   # (a drum sounds to its end)
    n = int((length + release) * rate)
    step = sr / rate * 2 ** ((note - unity + tune / 100) / 12)
    pos = np.arange(n) * step
    if loop:
        start, size = loop
        over = pos >= start + size
        pos[over] = start + (pos[over] - start) % size
        data = np.concatenate([data[:start + size], data[start:start + 2]])
    else:
        pos = pos[pos < len(data) - 2]
        n = len(pos)
        if n == 0:
            return None
    k = pos.astype(np.int64)
    f = pos - k
    k1 = np.minimum(k + 1, len(data) - 1)
    x = data[k] * (1 - f) + data[k1] * f
    t = np.arange(n) / rate                         # the envelope: attack straight, decay and release in decibels
    env = np.minimum(1, t / max(attack, 0.001))
    if decay > 0 and sustain < 1:
        env *= 10 ** (-np.minimum((t - attack).clip(0) / decay, 1 - sustain) * 96 / 20)
    off = t - length
    env *= np.where(off > 0, 10 ** (-off.clip(0) / release * 60 / 20), 1)
    tail = min(n, int(0.004 * rate))
    env[-tail:] *= np.linspace(1, 0, tail)
    return x * env * (vel / 127) ** 1.6 * 10 ** (gain / 65536 / 200)


def reverb(x, rate, length=1.5):
    """a small hall: noise dying away, its treble first"""
    rnd = np.random.default_rng(7)
    n = int(length * rate)
    t = np.arange(n) / rate
    out = []
    for c in range(2):
        h = rnd.standard_normal(n) * np.exp(-6.9 * t / length)
        for _ in range(3):
            h = 0.5 * h + 0.5 * np.concatenate([[0], h[:-1]])
        h[:int(0.012 * rate)] = 0
        h /= np.sqrt((h ** 2).sum())
        m = 1 << math.ceil(math.log2(len(x) + n))
        out.append(np.fft.irfft(np.fft.rfft(x, m) * np.fft.rfft(h, m), m)[:len(x)])
    return np.stack(out, 1)


def render(bank, st, notes, bars, tempo, rate, gain=None):
    """stereo from -1 to 1 and the most voices at once; gain None: brought to full level, its peaks rounded"""
    sec = 60 / tempo / a.TPB
    total = int((bars * st['meter'] * a.TPB * sec + 3) * rate)
    mix, wet = np.zeros((total, 2)), np.zeros(total)
    cache, ends = {}, []
    for p in st['parts']:
        prog = a.KITS[p.play] if p.kind == 'drums' else a.INSTRUMENTS[p.play]
        dry = np.zeros(total)
        for q, t, n, note, vel in notes:
            if q is not p:
                continue
            key = (p.kind == 'drums', prog, note, vel // 4, n // 24 if p.kind != 'drums' else 0)
            if key not in cache:
                cache[key] = note_audio(bank, rate, key[0], prog, note, vel, n * sec)
            x = cache[key]
            if x is None:
                continue
            i = int(t * sec * rate)
            m = min(len(x), total - i)
            dry[i:i + m] += x[:m]
            ends += [(i, 1), (i + m, -1)]
        dry *= (p.volume / 100) ** 1.6
        ang = (p.pan / 100 + 1) * math.pi / 4
        mix[:, 0] += dry * math.cos(ang)
        mix[:, 1] += dry * math.sin(ang)
        wet += dry * WET.get(p.name, 0.15)
        print('  %-8s level %.4f' % (p.name, float(np.sqrt((dry ** 2).mean()))))
    mix += reverb(wet, rate)
    now = most = 0
    for _, d in sorted(ends):
        now += d
        most = max(most, now)
    if gain is not None:
        return mix * gain, most
    mix *= 0.9 / np.abs(mix).max()
    mix = np.tanh(mix * 1.5) / np.tanh(1.35) * 0.9  # (the peaks rounded, so the rest is louder)
    return np.clip(mix, -1, 1), most


if __name__ == '__main__':
    opt = dict(zip([x[2:] for x in sys.argv[3::2]], sys.argv[4::2]))
    song = a.read_song(sys.argv[1])
    st = a.read_style(os.path.join(a.STYLES, (opt.get('style') or song['style']) + '.txt'))
    notes, bars = a.arrange(song, st, opt.get('level', 'normal'), opt.get('take', song['take']))
    rate = int(opt.get('rate', 44100))
    bank = Bank(opt.get('bank', 'C:/Windows/System32/drivers/gm.dls'))
    x, most = render(bank, st, notes, bars, int(song['tempo'] or st['tempo'][2]), rate)
    with wave.open(sys.argv[2], 'wb') as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes((x * 32767).astype('<i2').tobytes())
    print('%s: %.0f s, at most %d voices at once, their releases included' % (sys.argv[2], len(x) / rate, most))
