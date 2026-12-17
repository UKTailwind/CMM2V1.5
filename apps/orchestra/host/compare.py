"""compare.py SONG.txt: the live mixer (out/play, its instruments in out/inst) against render.py's recording, a player at a
time: level, how much of the sound is sustained, its width, how long it rings on, and its spectrum. MIT License, as cmm2img.h."""
import os, subprocess, sys, wave
import numpy as np
import arrange as a, render as r

HERE = os.path.dirname(os.path.abspath(__file__))
APP = os.path.dirname(HERE)
BANDS = [(40, 150), (150, 400), (400, 1000), (1000, 2500), (2500, 6000), (6000, 11000)]


def live(song, st, notes, tempo, *options):
    mid, wav = os.path.join(APP, 'out', 'part.mid'), os.path.join(APP, 'out', 'part.wav')
    a.midi_file(mid, song, st, notes, tempo)
    unix = '/mnt/' + APP[0].lower() + APP[2:].replace('\\', '/')
    p = subprocess.run(['wsl.exe', '-d', 'Ubuntu', '--cd', unix, '-e', './out/play', 'out/part.mid', 'out/part.wav', '-folder', 'out/', *options], capture_output=True)
    if p.returncode:
        sys.exit(p.stdout.decode('utf-8', 'replace'))
    w = wave.open(wav)
    return w.getframerate(), np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, 2) / 32768


def figures(x, rate):
    m = x.mean(1)
    w = int(0.05 * rate)
    e = np.sqrt(np.convolve(m ** 2, np.ones(w) / w, 'same')[::w] + 1e-12)
    loud = 20 * np.log10(np.sqrt((x ** 2).mean()) + 1e-9)
    db = 20 * np.log10(e)
    on = db[db > db.max() - 50]
    width = np.std(x[:, 0] - x[:, 1]) / (np.std(x[:, 0] + x[:, 1]) + 1e-9)
    s, n = np.zeros(2049), 4096
    for i in range(0, len(m) - n, n):
        s += np.abs(np.fft.rfft(m[i:i + n] * np.hanning(n))) ** 2
    f = np.fft.rfftfreq(n, 1 / rate)
    t = s.sum()
    return loud, np.percentile(on, 25) - 20 * np.log10(np.sqrt((m ** 2).mean())), width, [10 * np.log10(s[(f >= lo) & (f < hi)].sum() / t + 1e-9) for lo, hi in BANDS]


if __name__ == '__main__':
    song = a.read_song(sys.argv[1])
    st = a.read_style(os.path.join(a.STYLES, song['style'] + '.txt'))
    notes, bars = a.arrange(song, st, 'normal', song['take'])
    tempo = int(song['tempo'] or st['tempo'][2])
    bank = r.Bank('C:/Windows/System32/drivers/gm.dls')
    sys.stdout, out = open(os.devnull, 'w'), sys.stdout
    rows = []
    full = r.render(bank, st, notes, bars, tempo, 44100, 1.0)[0]
    gain = 0.9 / np.abs(full).max() * 1.5 / np.tanh(1.35) * 0.9         # (what the recording's parts were multiplied by)
    for p in st['parts'] + [None]:
        part = [n for n in notes if p is None or n[0] is p]
        keep = r.render(bank, st, part, bars, tempo, 44100, gain)[0]
        rate, x = live(song, st, part, tempo)
        rows.append((p.name if p else 'ALL', figures(keep, 44100), figures(x, rate)))
    sys.stdout = out
    print('%-9s %-10s %7s %8s %6s   %s' % ('', '', 'level', 'sustain', 'width', ' '.join('%6d' % lo for lo, _ in BANDS)))
    for name, *two in rows:
        for who, f in zip(('recording', 'live'), two):
            print('%-9s %-10s %7.1f %8.1f %6.2f   %s' % (name if who[0] == 'r' else '', who, f[0], f[1], f[2], ' '.join('%6.1f' % b for b in f[3])))
