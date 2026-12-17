"""check_manual.py: the examples in The Maximite Orchestra's manual (docs/orchestra/text) tried in the program itself: each style, whole or
a piece, is read and played; the song files are opened; the demonstration is run; and every button the text names in bold is looked
for in the program's source. MIT License, as cmm2img.h."""
import glob, os, re, sys
from ui_test import run, APP

TEXT = os.path.join(APP, '..', '..', 'docs', 'orchestra', 'text')
CARD = os.path.join(APP, 'out', 'app')
put = lambda name, t: open(os.path.join(CARD, name), 'w').write(t)
bad = n = 0
ini = open(os.path.join(CARD, 'orchestra.ini')).read()


def tried(what, song, script='', want_play=True):
    global bad, n
    n += 1
    put('orchestra.ini', 'song %s\ntouch 1.00000 0.00 1.00000 0.00\n' % song)
    code, out = run('wait 5000\n' + (script or 'tap 60 570\nwait 27000\n') + 'stats\nshot out/cm.ppm\n', ROOM=9000)
    st = out.strip().splitlines()[-1] if out.strip() else ''
    ok = code == 0 and 'runtime' not in out and 'playing' in st and (not want_play or int(re.search(r'(\d+) notes', st)[1]) > 8)
    title = open(os.path.join(APP, 'out', 'cm.png'), 'rb').read() if ok else b''
    bad += not ok
    print('%-4s %s: %s' % ('ok' if ok else 'BAD', what, st[:60]))
    return title


blocks = []
for f in sorted(glob.glob(os.path.join(TEXT, '*.md'))):
    for m in re.finditer(r'^```\n(.*?)^```$', open(f, encoding='utf-8').read(), re.M | re.S):
        blocks.append((os.path.basename(f), m[1]))
sys.path.insert(0, os.path.join(APP, 'host'))
import arrange as a
summer = open(os.path.join(APP, 'songs', 'summer.txt')).read()
for f, b in blocks:
    body = [l for l in b.splitlines() if l.strip() and not l.strip().startswith("'")]
    if not body:
        continue
    first = body[0].split()[0]
    if first in ('style', 'part', 'A', 'cowbell') and not body[0].startswith('A |'):
        t = b
        if first == 'cowbell':
            t = 'part drums drums kit brush\n  A\n    hat     | xoxo xoxo | xoxo xoxo |\n' + t
        if first == 'A':
            t = 'part bass line play upright-bass range E1-A2\n' + t
        if first == 'part' and len(body) == 1:
            t += '  A\n    hits | x... x... |\n'
        if first != 'style':
            t = 'style Try\nmeter 4/4\ntempo 60-200 usual 120\ngrid 8\n' + t
        elif len(body) == 1:
            t = b + '\npart drums drums kit brush\n  A\n    hat | xoxo xoxo |\n'
        put('styles/trial.txt', t)
        st = a.read_style(os.path.join(CARD, 'styles', 'trial.txt'))                        # (the PC's reader)
        put('songs/trial.txt', summer.replace('bossa', 'trial'))
        notes, _ = a.arrange(a.read_song(os.path.join(CARD, 'songs', 'trial.txt')), st)
        tried('%s: a style of %d lines, %d notes on the PC' % (f, len(body), len(notes)), 'trial')
    elif first == 'title' or body[0].startswith('A |'):
        put('songs/trial.txt', b if first == 'title' else 'title x\nkey C\nstyle bossa\n' + b)
        a.read_song(os.path.join(CARD, 'songs', 'trial.txt'))
        tried('%s: a song of %d lines' % (f, len(body)), 'trial')
    elif first.startswith('+'):
        put('demo.txt', b)
        tried('%s: a demonstration of %d lines' % (f, len(body)), 'summer', 'tap 965 28\nwait 200\ntap 240 327\nwait 50000\n')
# the buttons
src = re.sub(r'\s+', ' ', open(os.path.join(APP, 'src', 'ui.c'), encoding='utf-8').read())
said = set()
for f in glob.glob(os.path.join(TEXT, '*.md')):
    t = re.sub(r'^```\n.*?^```$', '', open(f, encoding='utf-8').read(), flags=re.M | re.S)
    said |= {x.rstrip('.,:;?') if not x.endswith('...') else x for x in re.findall(r'\*\*(.+?)\*\*', t)}
print('in bold, and not a name in the program:', sorted(x for x in said if '"%s"' % x not in src and x not in src))
put('orchestra.ini', ini)
for f in ('styles/trial.txt', 'songs/trial.txt'):
    os.remove(os.path.join(CARD, f))
open(os.path.join(CARD, 'demo.txt'), 'w').write(open(os.path.join(APP, 'demo.txt')).read())
print(n, 'examples tried,', bad, 'bad')
sys.exit(bad != 0)
