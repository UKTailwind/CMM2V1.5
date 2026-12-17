"""check_export.py: the files the program makes on the PC (out/ui_test): the MIDI file's events against arrange.py's, and the WAV
file against what is heard when the song is played. MIT License, as cmm2img.h."""
import os, re, struct, sys, wave
import numpy as np
import arrange as a
from ui_test import run, APP

P = lambda *n: os.path.join(APP, *n)


def tracks(path):
    """a MIDI file's tracks, each the list of its events: (tick, bytes), those of one tick in order of their bytes"""
    d = open(path, 'rb').read()
    form, count, tpb = struct.unpack_from('>HHH', d, 8)
    at, out = 14, [(form, count, tpb)]
    while at < len(d):
        assert d[at:at + 4] == b'MTrk', (path, at)
        end = at + 8 + struct.unpack_from('>I', d, at + 4)[0]
        i, t, ev = at + 8, 0, []
        while i < end:
            v = 0
            while True:
                v = v << 7 | d[i] & 127
                i += 1
                if not d[i - 1] & 128: break
            t += v
            k = 3 + d[i + 2] if d[i] == 0xFF else 2 if d[i] >> 4 == 12 else 3
            ev.append((t, d[i:i + k]))
            i += k
        assert i == end, 'a track of the wrong length'
        out.append(sorted(ev))
        at = end
    return out


def live_notes(path):
    """the notes given to the mixer as the song was played (after those of the WAV file): (part, start, end, note), in seconds"""
    n = [tuple(map(int, l.split())) for l in open(path)]
    n = n[max(i for i in range(1, len(n)) if n[i][0] - n[i - 1][0] > 3 * 44118):]
    out, going = [], {}
    for t, ch, note, v in n:
        if v:
            going.setdefault((ch, note), []).append([ch & 15, t / 44118, None, note])
            out.append(going[ch, note][-1])
        elif going.get((ch, note)):
            going[ch, note].pop(0)[2] = t / 44118
    return out


def in_time(song, st, notes, live):
    """every note the arranger writes, struck and ended by the live band when it should be: the worst of each, in ms"""
    beat, worst, missing = 60 / int(song['tempo']) / 480, [0, 0], 0
    first = min(t for _, t, _, _, _ in notes) * beat - min(x[1] for x in live)
    for k, p in enumerate(st['parts']):
        for q in {x[3] for x in notes if x[0] is p}:
            want = sorted((t * beat - first, (t + n) * beat - first) for o, t, n, i, _ in notes if o is p and i == q)
            got = sorted((b, e) for c, b, e, i in live if c == (13 if p.name == 'melody' else k) and i == q)
            missing += abs(len(want) - len(got))
            for (b, e), (b2, e2) in zip(want, got):
                worst[0] = max(worst[0], abs(b - b2) * 1000)
                if e2 is not None and p.kind != 'drums': worst[1] = max(worst[1], abs(e - e2) * 1000)
    return worst, missing


def sound(path):
    w = wave.open(path)
    assert (w.getnchannels(), w.getsampwidth(), w.getframerate()) == (2, 2, 44100) or 'live' in path, path
    return np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, 2) / 32768.


def main():
    ini, bad = open(P('out/app/orchestra.ini')).read(), 0
    songs = [x for x in [('summer', s) for s in ('bossa', 'pop', 'ballad', 'rock', 'swing')] + [('kitchen', 'blues'), ('grace', 'waltz'), ('twinkle', 'bossa')] if len(sys.argv) < 2 or x[0] in sys.argv[1:]]
    try:
        for name, style in songs:
            text = re.sub(r'style .*', 'style     ' + style, open(P('songs', name + '.txt')).read())
            if name == 'kitchen':                       # (players of its own)
                text += '\nmix brass off\nmix piano 80 busy play organ\n'
            open(P('out/app/songs/try.txt'), 'w').write(text)
            open(P('out/app/orchestra.ini'), 'w').write(re.sub(r'(?m)^song .*', 'song try', ini))
            for f in ('mid', 'wav'):
                if os.path.exists(P('out/app/export/try.' + f)): os.remove(P('out/app/export/try.' + f))
            song, st = a.read_song(P('out/app/songs/try.txt')), a.read_style(P('styles', style + '.txt'))
            a.settle(song, st)
            notes, bars = a.arrange(song, st, 'normal', song['take'], True)
            secs = bars * st['meter'] * 60 / int(song['tempo'])
            os.path.exists(P('out/notes.log')) and os.remove(P('out/notes.log'))
            code, out = run('wait 8000\\ntap 965 28\\nkey 0x6d\\nwait 300\\nkey 0x77\\nwait 60000\\ntap 365 570\\ntap 60 570\\nwait %d\\nsound out/live.wav\\n'.replace('\\n', '\n') % (secs * 1000 + 4000), NOTES='out/notes.log')
            a.midi_file(P('out/py.mid'), song, st, notes, int(song['tempo']))
            c, py = tracks(P('out/app/export/try.mid')), tracks(P('out/py.mid'))
            same = c == py
            print('%s in %s: code %d; MIDI: %d tracks, %d events, %s' % (name, style, code, len(c) - 1, sum(map(len, c[1:])), 'the same' if same else 'NOT the same'))
            if not same:
                bad += 1
                for x, y in zip(c, py):
                    if x != y: print('   ', [e for e in x if e not in y][:4], [e for e in y if e not in x][:4])
            whole, st2 = a.read_song(P('out/app/songs/try.txt')), a.read_style(P('styles', style + '.txt'))
            whole['mix'] = [[w for w in m if w != 'off'] for m in whole['mix']]         # (a player that is off still has its notes)
            a.settle(whole, st2)
            every, _ = a.arrange(whole, st2, 'normal', whole['take'], True)
            worst, missing = in_time(whole, st2, every, live_notes(P('out/notes.log')))
            print('    live: %d notes, %d missing; struck within %.1f ms of their time, ended within %.1f' % (len(every), missing, *worst))
            bad += missing > 0 or worst[0] > 2
            w, live = sound(P('out/app/export/try.wav')), sound(P('out/live.wav'))
            on = np.nonzero(np.abs(live).max(1) > 0.002)[0]
            # the live one starts where the band does: the two lined up by their first seconds, then compared second by second
            m = min(len(w), 44118 * 8)
            x, y = w[:m].sum(1), live[on[0] - 8000:on[0] - 8000 + m + 8000].sum(1)
            n = 1 << 20
            lag = int(np.argmax(np.fft.irfft(np.fft.rfft(y, n) * np.conj(np.fft.rfft(x, n)), n)[:8000]))
            y = live[on[0] - 8000 + lag:][:len(w)]
            k = min(len(w), len(y))
            e = [20 * np.log10(np.sqrt(((w[i:i + 44100] - y[i:i + 44100]) ** 2).mean()) / (np.sqrt((y[i:i + 44100] ** 2).mean()) + 1e-9) + 1e-9) for i in range(0, k - 44100, 44100)]
            print('    WAV: %.1f s for %d bars of %.1f s; peak %.2f; the last sample %.4f; its difference from the live sound %.0f dB (the worst second %.0f)'
                  % (len(w) / 44100, bars, secs, np.abs(w).max(), np.abs(w[-1]).max(), np.median(e), max(e)))
            far = [(i, round(v)) for i, v in enumerate(e) if v > -40]
            if far:
                print('    seconds that differ:', far, 'their loudness', [round(float(20 * np.log10(np.sqrt((y[i * 44100:][:44100] ** 2).mean()) + 1e-9))) for i, _ in far], 'of', len(e))
            bad += code != 0 or not secs < len(w) / 44100 < secs + 8
    finally:
        open(P('out/app/orchestra.ini'), 'w').write(ini)
        os.remove(P('out/app/songs/try.txt'))
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
