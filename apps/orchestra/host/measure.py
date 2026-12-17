"""measure.py SONG.txt [--style NAME] [--take N] [--level L]: figures for what an ear hears in an arrangement: how full it
is, how long its notes are, how alike its choruses are, and what the FM synthesiser's 18 voices cut off (the firmware's own
way of sharing them, Src/OPL.c). MIT License, as cmm2img.h."""
import os, re, sys
import arrange as a

ROOT = os.path.join(a.HERE, '..', '..', '..')


def double():
    """the notes of the GENMIDI bank that take two FM voices"""
    t = open(os.path.join(ROOT, 'Src', 'OPLData.c'), errors='replace').read()
    b = t.index('{', t.index('OPLGenMidi['))
    g = [int(x, 0) for x in re.findall(r'0x[0-9a-fA-F]+|\b\d+\b', re.sub(r'/\*.*?\*/|//[^\n]*', '', t[b:t.index('};', b)], flags=re.S))]
    return lambda k: 2 if (g[k * 36] | g[k * 36 + 1] << 8) & 4 else 1


def covered(spans, total):
    n = end = 0
    for s, e in sorted(spans):
        if e > end:
            n += e - max(s, end)
            end = e
    return n / total


def fm(notes):
    """each note's length as the firmware plays it: 18 voices, the longest free taken first, else the oldest note's"""
    two = double()
    ev = []
    for i, (p, t, n, q, v) in enumerate(notes):
        ev += [(t, 1, i), (t + n, 0, i)]
    vo, age, out = [[None, 0] for _ in range(18)], 0, {}
    for t, on, i in sorted(ev):
        p, _, n, q, _ = notes[i]
        if on:
            for _ in range(two(128 + q - 35 if p.kind == 'drums' else a.INSTRUMENTS[p.play])):
                age += 1
                free = [x for x in vo if x[0] is None]
                x = min(free or vo, key=lambda x: x[1])
                if x[0] is not None:
                    out.setdefault(x[0], t)         # (its note has lost a voice)
                x[0], x[1] = i, age
        else:
            for x in vo:
                if x[0] == i:
                    x[0] = None
            out.setdefault(i, t)
    return [(p, t, max(0, out[i] - t), q, v) for i, (p, t, n, q, v) in enumerate(notes)]


def report(song, st, notes, bars):
    total = bars * st['meter'] * a.TPB
    intro = int(song['intro'])
    size = len(song['bars']) * st['meter'] * a.TPB
    print('%-9s %6s %7s %8s %9s   %s' % ('part', 'notes', 'a bar', 'sounding', 'cut by FM', 'same as the chorus before'))
    cut = fm(notes)
    for p in st['parts']:
        q = [x for x in notes if x[0] is p]
        lost = [y for x, y in zip(notes, cut) if x[0] is p and y[2] < 0.9 * x[2]]
        ch = []
        for c in range(int(song['choruses'])):
            at = intro * st['meter'] * a.TPB + c * size
            ch.append({(round((t - at) / a.TPB * 4), k) for _, t, _, k, _ in q if at - 30 <= t < at + size - 30})
        same = ['%3d%%' % (100 * len(x & y) / max(1, len(x | y))) for x, y in zip(ch, ch[1:])]
        print('%-9s %6d %7.1f %7d%% %8d%%   %s' % (p.name, len(q), len(q) / bars, 100 * covered([(t, t + n) for _, t, n, _, _ in q], total) if p.kind != 'drums' else 0,
                                           100 * len(lost) / max(1, len(q)), ' '.join(same)))
    pitched = [x for x in notes if x[0].kind != 'drums']
    print('pitched notes sounding at once, on average: %.1f' % (sum(n for _, _, n, _, _ in pitched) / total))


if __name__ == '__main__':
    opt = dict(zip([x[2:] for x in sys.argv[2::2]], sys.argv[3::2]))
    song = a.read_song(sys.argv[1])
    st = a.read_style(os.path.join(a.STYLES, (opt.get('style') or song['style']) + '.txt'))
    report(song, st, *a.arrange(song, st, opt.get('level', 'normal'), opt.get('take', song['take'])))
