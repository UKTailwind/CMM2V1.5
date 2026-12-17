"""check_mod.py [SONG ...]: the MOD files the program makes on the PC (out/ui_test), played by the firmware's own player
(Src/hxcmod.c): each is as long as the song, does not clip, and has the loudness and the tone of the Orchestra's own sound; and
one made to go round comes back after exactly its bars. Needs out/play (make_host.sh) and out/ui_test (make_ui.sh). MIT License,
as cmm2img.h."""
import os, re, struct, subprocess, sys, wave
import numpy as np
import arrange as a
from ui_test import run, APP, UNIX

P = lambda *n: os.path.join(APP, *n)
EDGES = (40, 120, 300, 700, 1500, 3000, 6000, 12000)
PLAYER = r'''#include <stdio.h>
#include <stdlib.h>
#include "hxcmod.h"
int main(int c, char **v) {                             /* IN OUT SECONDS: at most so many, and once only if SECONDS is 0 */
    FILE *f = fopen(v[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
    char *d = malloc(n + 256); static modcontext m; static short b[2048]; long clip = 0, made = 0; const long most = atol(v[3]) * 44100;
    if(fread(d, 1, n, f) != (size_t)n) return 1;
    fclose(f);
    hxcmod_init(&m); hxcmod_setcfg(&m, 44100, 1, 1);
    if(!hxcmod_load(&m, d, n)) return 2;
    f = fopen(v[2], "wb");
    while(made < (most ? most : 44100L * 1500)) {
        const int end = hxcmod_fillbuffer(&m, (void *)b, 1024, NULL, most == 0);
        for(int i = 0; i < 2048; i++) clip += b[i] >= 32767 || b[i] <= -32768;
        fwrite(b, 4, 1024, f); made += 1024;
        if(end) break;
    }
    fclose(f); printf("%ld\n", clip); return c < 4;
}'''


def wsl(*cmd):
    return subprocess.run(['wsl.exe', '-d', 'Ubuntu', '--cd', UNIX, '-e', *cmd], capture_output=True, text=True, check=True).stdout


def bands(x, hop=2205):
    n = len(x) // hop
    p = np.abs(np.fft.rfft(x[:n * hop].reshape(n, hop) * np.hanning(hop))) ** 2
    f = np.fft.rfftfreq(hop, 1 / 44100)
    return np.array([p[:, (f >= lo) & (f < hi)].sum(1) for lo, hi in zip(EDGES, EDGES[1:])])


def make(song, small, again):
    f = P('out/app/export', song + '.mod')
    if os.path.exists(f): os.remove(f)
    code, out = run('wait 8000\ntap 965 28\nkey 0x6f\nkey %d\nkey %d\nkey 13\nwait 60000\nstats\n' % (ord('s' if small else 'f'), ord('o' if again else 'a')))
    assert code == 0 and 'runtime error' not in out, out
    return f


def play(f, seconds=0):
    clip = int(wsl('./out/modplay', 'out/app/export/' + os.path.basename(f), 'out/mod.raw', str(seconds)))
    return np.fromfile(P('out/mod.raw'), '<i2').reshape(-1, 2).astype(float).mean(1), clip


def main():
    ini, bad = open(P('out/app/orchestra.ini')).read(), 0
    open(P('out/modplay.c'), 'w', newline='\n').write(PLAYER)
    wsl('gcc', '-O2', '-w', '-I../../Inc', '-o', 'out/modplay', 'out/modplay.c', '../../Src/hxcmod.c')
    try:
        for name in sys.argv[1:] or sorted(f[:-4] for f in os.listdir(P('songs'))):
            open(P('out/app/orchestra.ini'), 'w').write(re.sub(r'(?m)^song .*', 'song ' + name, ini))
            song, st = a.read_song(P('songs', name + '.txt')), a.read_style(P('styles', re.search(r'(?m)^style\s+(\S+)', open(P('songs', name + '.txt')).read())[1] + '.txt'))
            a.settle(song, st)
            notes, bars = a.arrange(song, st, 'normal', song['take'], True)
            bar = st['meter'] * 60 / int(song['tempo'] or st['tempo'][2])
            a.midi_file(P('out/mod.mid'), song, st, notes, int(song['tempo'] or st['tempo'][2]))
            wsl('./out/play', 'out/mod.mid', 'out/mod_ref.wav', '-reverb', '0', '-folder', UNIX + '/out/')
            w = wave.open(P('out/mod_ref.wav'))
            ref = bands(np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, 2).astype(float).mean(1))
            for small in (0, 1):
                f = make(name, small, 0)
                x, clip = play(f)
                mine, best = bands(x), (-1, 0, 0)
                r, m = np.sqrt(ref.sum(0)), np.sqrt(mine.sum(0))
                for lag in range(-30, 31):              # (a twentieth of a second each: the two do not start together)
                    u, v = r[max(0, -lag):], m[max(0, lag):]
                    k = min(len(u), len(v))
                    best = max(best, (np.corrcoef(u[:k], v[:k])[0, 1], lag, k))
                alike, lag, k = best
                d = 10 * np.log10(mine[:, max(0, lag):][:, :k].sum(1) / ref[:, max(0, -lag):][:, :k].sum(1))
                d -= d[1:5].mean()
                ok = clip == 0 and alike > 0.8 and np.abs(d[:5]).max() < 3 and bars * bar < len(x) / 44100 < (bars + 6) * bar + 2
                bad += not ok
                print('%-13s %s %4d KB, %5.1f s for %d bars of %.1f; loudness alike %.2f; tone %s dB%s' % (name, 'small' if small else 'full ', os.path.getsize(f) // 1024, len(x) / 44100, bars, bars * bar, alike, ' '.join('%+.0f' % v for v in d), '' if ok else '  NOT GOOD: clipped %d' % clip), flush=True)
            f = make(name, 0, 1)                        # over and over: the bars between the intro and the end, again and again
            round_, intro = len(song['bars']) * int(song['choruses']) * bar, min(int(song['intro']), len(song['bars'])) * bar
            x, _ = play(f, int(intro + 2.2 * round_) + 2)
            e = np.sqrt((x[:len(x) // 441 * 441].reshape(-1, 441) ** 2).mean(1))
            at, n = int((intro + 0.1 * round_) * 100), int(round_ * 100)
            alike, off = max((np.corrcoef(e[at:at + n], e[at + g:at + g + n])[0, 1], g) for g in range(n - 60, n + 61) if at + g + n <= len(e))
            ok = abs(off / 100 - round_) < 0.06 and alike > 0.8
            bad += not ok
            print('              goes round after %.2f s, for %.2f of music%s' % (off / 100, round_, '' if ok else '  NOT GOOD (%.2f)' % alike), flush=True)
    finally:
        open(P('out/app/orchestra.ini'), 'w').write(ini)
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
