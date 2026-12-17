"""check_arrange.py: the C arranger (src/music.c, by host/notes.c) against arrange.py, note for note, over songs, levels and
takes. Needs WSL's gcc. MIT License, as cmm2img.h."""
import os, subprocess, sys
import arrange as a

APP = os.path.dirname(a.HERE)
UNIX = '/mnt/' + APP[0].lower() + APP[2:].replace('\\', '/')
SONGS = {'summer': None, 'grace': None,
         'accents': "title Accents\nkey Bb\nmix drums off\nmix piano 40 busy play organ\nmix melody 70\nmix bass simple play pick-bass\ntempo 140\nstyle bossa\nchoruses 2\nintro 1\nA | Bbmaj7 | Gm7! | Cm7 <F7 | Bb6_ |\nB | Ebmaj9 . <Dm7b5 G7b9 | rest | C/E F7sus4 | . |\n",
         'quick': "title Quick\nkey Am\ntempo 190\nstyle bossa\nchoruses 3\nintro 4\ntake 7\nA | Am9 | Dm6/F | E7#9 E7 | Am/G |\nB | F69 | Bdim7 | E7b9 | Am Am/G Am/F# F7 |\nA | C13 | Faug | 7 |\n".replace('| 7 |', '| E5 |')}


def wsl(*c):
    p = subprocess.run(['wsl.exe', '-d', 'Ubuntu', '--cd', UNIX, '-e', *c], capture_output=True)
    return p.stdout.decode('latin-1') + p.stderr.decode('latin-1')


def main():
    print(wsl('sh', '-c', 'gcc -O1 -g -Wall -Wextra -fsanitize=address,undefined -o out/notes host/notes.c src/music.c -lm'), end='')
    bad = 0
    for name, text in SONGS.items():
        path = os.path.join(APP, 'songs', name + '.txt') if text is None else os.path.join(APP, 'out', name + '.txt')
        if text:
            open(path, 'w').write(text)
        song = a.read_song(path)
        for style, level, take in [(song['style'], l, t) for l in a.LEVELS for t in (1, 2, 3)] + [(s[:-4], l, 1) for s in sorted(os.listdir(a.STYLES)) for l in a.LEVELS if s[:-4] != song['style'] and '%d/4' % a.read_style(os.path.join(a.STYLES, s))['meter'] == song['meter']]:
                st = a.read_style(os.path.join(a.STYLES, style + '.txt'))
                want, _ = a.arrange(song, st, level, take)
                want = sorted((st['parts'].index(p), t, n, q, v) for p, t, n, q, v in want)
                rel = os.path.relpath(path, APP).replace('\\', '/')
                out = wsl('env', 'ASAN_OPTIONS=detect_leaks=0', './out/notes', rel, 'styles/%s.txt' % style, level, str(take))
                got, held = [], {}
                for l in out.splitlines():
                    w = l.split()
                    if w[0] == 'on':
                        held.setdefault((w[1], w[3]), []).append([int(w[1]), int(w[2]), None, int(w[3]), int(w[4])])
                        got.append(held[(w[1], w[3])][-1])
                    elif w[0] == 'off':
                        x = held[(w[1], w[3])].pop(0)
                        x[2] = int(w[2]) - x[1]
                    else:
                        print(l)
                got = sorted(map(tuple, got), key=lambda x: tuple(-1 if y is None else y for y in x))
                diff = [(x, y) for x, y in zip(want, got) if x != y]
                if len(want) != len(got) or diff:
                    bad += 1
                    print('%s %s %s %d: %d notes and %d, %d differ; first %s' % (name, style, level, take, len(want), len(got), len(diff), diff[:2]))
                else:
                    print('%s %s %s %d: the same %d notes' % (name, style, level, take, len(want)))
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
