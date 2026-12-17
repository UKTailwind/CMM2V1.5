"""sf2.py: a SoundFont 2 file read: its presets' zones, with their generators worked out, and its samples.
MIT License, as cmm2img.h."""
import struct
import numpy as np

# the generators used, by number, with their defaults (SoundFont 2.04, section 8.1)
START, END, LOOPSTART, LOOPEND, START_C = 0, 1, 2, 3, 4
FILTER_FC, FILTER_Q, MODENV_FC, END_C, PAN = 8, 9, 11, 12, 17
DELAY, ATTACK, HOLD, DECAY, SUSTAIN, RELEASE = 33, 34, 35, 36, 37, 38
INSTRUMENT, KEYRANGE, VELRANGE, LOOPSTART_C, ATTENUATION, LOOPEND_C = 41, 43, 44, 45, 48, 50
COARSE, FINE, SAMPLE, MODES, SCALE, CHOKE, ROOT = 51, 52, 53, 54, 56, 57, 58
DEFAULT = {FILTER_FC: 13500, DELAY: -12000, ATTACK: -12000, HOLD: -12000, DECAY: -12000, RELEASE: -12000, SCALE: 100, ROOT: -1}
ADDED = (FILTER_FC, FILTER_Q, MODENV_FC, PAN, DELAY, ATTACK, HOLD, DECAY, SUSTAIN, RELEASE, ATTENUATION, COARSE, FINE)


class SoundFont:
    def __init__(self, path):
        self.f = open(path, 'rb')
        self.info, chunks = {}, {}
        head = self.f.read(12)
        if head[:4] != b'RIFF' or head[8:] != b'sfbk':
            raise SystemExit('%s is not a SoundFont' % path)
        end = 8 + struct.unpack('<I', head[4:8])[0]
        at = 12
        while at + 8 <= end:
            self.f.seek(at)
            name, n, kind = struct.unpack('<4sI4s', self.f.read(12))
            sub = at + 12
            while sub + 8 <= at + 8 + n:
                self.f.seek(sub)
                i, m = struct.unpack('<4sI', self.f.read(8))
                if kind == b'INFO':
                    self.info[i.decode()] = self.f.read(m).split(b'\0')[0].decode('latin-1')
                elif kind == b'sdta' and i == b'smpl':
                    self.smpl = sub + 8
                elif kind == b'pdta':
                    chunks[i] = self.f.read(m)
                sub += 8 + m + (m & 1)
            at += 8 + n + (n & 1)

        def table(i, fmt):
            size = struct.calcsize(fmt)
            return [struct.unpack_from(fmt, chunks[i], k) for k in range(0, len(chunks[i]) - size + 1, size)]
        self.samples = table(b'shdr', '<20sIIIIIBbHH')  # name, start, end, loop start, loop end, rate, key, cents, link, type
        pbag, pgen = table(b'pbag', '<HH'), table(b'pgen', '<HH')
        ibag, igen, inst = table(b'ibag', '<HH'), table(b'igen', '<HH'), table(b'inst', '<20sH')
        self.presets = {}
        ph = table(b'phdr', '<20sHHHIII')
        self.inst = [self.zones(ibag, igen, inst[k][1], inst[k + 1][1], SAMPLE) for k in range(len(inst) - 1)]
        for k in range(len(ph) - 1):
            name, prog, bank, first = ph[k][:4]
            self.presets[(bank, prog)] = (name.split(b'\0')[0].decode('latin-1'), self.zones(pbag, pgen, first, ph[k + 1][3], INSTRUMENT))

    def zones(self, bags, gens, first, last, final):
        """each zone's generators over the global zone's"""
        out, common = [], {}
        for b in range(first, last):
            g = {}
            for op, raw in gens[bags[b][0]:bags[b + 1][0]]:
                g[op] = (raw & 255, raw >> 8) if op in (KEYRANGE, VELRANGE) else raw - 65536 if raw > 32767 and op not in (SAMPLE, INSTRUMENT) else raw
            if final in g:
                out.append({**common, **g})
            elif b == first:
                common = g
        return out

    def playing(self, bank, prog, key, vel):
        """the zones a note sounds: each a dict of generators, the preset's added to the instrument's"""
        out = []
        inside = lambda g: all(lo <= v <= hi for v, (lo, hi) in ((key, g.get(KEYRANGE, (0, 127))), (vel, g.get(VELRANGE, (0, 127)))))
        for p in self.presets[(bank, prog)][1]:
            if inside(p):
                for i in self.inst[p[INSTRUMENT]]:
                    if inside(i):
                        z = {**DEFAULT, **i}
                        for op in ADDED:
                            z[op] = z.get(op, 0) + p.get(op, 0)
                        out.append(z)
        return out

    def audio(self, z):
        """a zone's sample: samples from -1 to 1, the rate, its loop (or None), and its pitch in cents"""
        name, start, end, ls, le, rate, key, cents, link, kind = self.samples[z[SAMPLE]]
        ls += z.get(LOOPSTART, 0) + 32768 * z.get(LOOPSTART_C, 0) - start
        le += z.get(LOOPEND, 0) + 32768 * z.get(LOOPEND_C, 0) - start
        skip = z.get(START, 0) + 32768 * z.get(START_C, 0)
        self.f.seek(self.smpl + 2 * (start + skip))
        x = np.frombuffer(self.f.read(2 * (end + z.get(END, 0) + 32768 * z.get(END_C, 0) - start - skip)), '<i2').astype(np.float64) / 32768
        ls, le = ls - skip, le - skip
        root = z[ROOT] if 0 <= z[ROOT] <= 127 else key if key <= 127 else 60
        looped = z.get(MODES, 0) & 1 and 0 <= ls < le <= len(x) and le - ls > 8
        return x, rate, (ls, le) if looped else None, root * 100 - cents - 100 * z[COARSE] - z[FINE]


def seconds(timecents):
    return 2 ** (timecents / 1200) if timecents > -12000 else 0.0
