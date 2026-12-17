"""arrange.py: a song and a style made into a MIDI file, on the PC. It tries the style language of
docs/Orchestra_Styles.md before the CMM2's program is written in C, whose notes will be compared with this one's.
MIT License, as cmm2img.h.

    python arrange.py SONG.txt [OUT.mid] [--style NAME] [--take N] [--level simple|normal|busy]
    python arrange.py --check STYLE.txt ...          a style file read, its mistakes named by line

The MIDI file plays on the CMM2 (PLAY MIDIFILE, on the FM synthesiser) and on any PC."""
import math, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
STYLES = os.path.join(os.path.dirname(HERE), 'styles')
TPB = 480                                           # ticks a beat
SECTIONS = ('intro', 'A', 'B', 'C', 'D', 'fill', 'ending')
LEVELS = ('simple', 'normal', 'busy')
DRUMS = dict(kick=36, rim=37, snare=38, clap=39, hat=42, pedal=44, open=46, lowtom=45, midtom=47, hightom=50, crash=49,
             ride=51, bell=53, tambourine=54, cowbell=56, hibongo=60, lobongo=61, hiconga=63, loconga=64, shaker=70, cabasa=69,
             claves=75, triangle=81)
INSTRUMENTS = {'piano': 0, 'electric-piano': 4, 'organ': 16, 'accordion': 21, 'nylon-guitar': 24, 'steel-guitar': 25,
               'jazz-guitar': 26, 'clean-guitar': 27, 'rock-guitar': 29, 'upright-bass': 32, 'finger-bass': 33,
               'pick-bass': 34, 'slap-bass': 36, 'violin': 40, 'warm-strings': 48, 'choir': 52, 'trumpet': 56,
               'brass': 61, 'alto-sax': 65, 'tenor-sax': 66, 'clarinet': 71, 'flute': 73, 'vibraphone': 11}
KITS = {'standard': 0, 'rock': 16, 'electronic': 24, 'jazz': 32, 'brush': 40}
LOUD = {'o': 58, 'x': 84, 'X': 112, 'n': 84}
# chord kinds: semitones above the root. The names are what is typed; the first of each set is what is shown
KINDS = {}
for names, tones in (
        (' maj', (0, 4, 7)), ('m min -', (0, 3, 7)), ('7', (0, 4, 7, 10)), ('maj7 M7', (0, 4, 7, 11)), ('m7 min7 -7', (0, 3, 7, 10)),
        ('6', (0, 4, 7, 9)), ('m6', (0, 3, 7, 9)), ('9', (0, 4, 7, 10, 14)), ('maj9', (0, 4, 7, 11, 14)), ('m9', (0, 3, 7, 10, 14)),
        ('11', (0, 5, 7, 10, 14)), ('13', (0, 4, 7, 10, 21)), ('69', (0, 4, 7, 9, 14)), ('add9', (0, 4, 7, 14)),
        ('sus4 sus', (0, 5, 7)), ('sus2', (0, 2, 7)), ('7sus4 7sus', (0, 5, 7, 10)), ('9sus4', (0, 5, 7, 10, 14)),
        ('dim', (0, 3, 6)), ('dim7', (0, 3, 6, 9)), ('m7b5', (0, 3, 6, 10)), ('aug +', (0, 4, 8)), ('7#5 aug7', (0, 4, 8, 10)),
        ('7b5', (0, 4, 6, 10)), ('7b9', (0, 4, 7, 10, 13)), ('7#9', (0, 4, 7, 10, 15)), ('mmaj7', (0, 3, 7, 11)), ('5', (0, 7))):
    for n in names.split(' '):
        KINDS[n] = tones
NOTES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


class Mistake(Exception):
    pass


class Rnd:
    """the player's whims: a generator simple enough that src/music.c makes the very same numbers"""
    def __init__(self, text):
        self.s = 2166136261
        for b in text.encode('latin-1', 'replace'):
            self.s = ((self.s ^ b) * 16777619) & 0xFFFFFFFF
        self.s = self.s or 1

    def random(self):
        x = self.s
        x ^= (x << 13) & 0xFFFFFFFF
        x ^= x >> 17
        x ^= (x << 5) & 0xFFFFFFFF
        self.s = x
        return (x >> 8) / 16777216.0

    def gauss(self, sd):
        return sd * 1.4142135623730951 * (sum(self.random() for _ in range(6)) - 3)

    def choice(self, weights):
        x = self.random() * sum(weights)
        for i, w in enumerate(weights):
            x -= w
            if x < 0:
                return i
        return len(weights) - 1


def lines(path):
    """the file's lines with their numbers, comments (from ') and blank ones left out"""
    with open(path, encoding='utf-8') as f:
        for n, s in enumerate(f, 1):
            s = s.split("'", 1)[0].rstrip()
            if s.strip():
                yield n, s


def pitch(s):
    """E1 or F#2 or Bb3 as a MIDI number (C4 is 60)"""
    m = re.fullmatch(r'([A-G])([#b]?)(-?\d)', s)
    if not m:
        raise Mistake('"%s" is not a note such as E1' % s)
    return NOTES[m[1]] + {'#': 1, 'b': -1, '': 0}[m[2]] + 12 * (int(m[3]) + 1)


class Chord:
    def __init__(self, text):
        m = re.fullmatch(r'(<?)([A-G])([#b]?)([^/!_]*)(?:/([A-G])([#b]?))?([!_]?)', text)
        if not m or m[4] not in KINDS:
            raise Mistake('"%s" is not a chord it knows' % text)
        acc = {'#': 1, 'b': -1, '': 0}
        self.text, self.early, self.accent = text, bool(m[1]), m[7]
        self.root = (NOTES[m[2]] + acc[m[3]]) % 12
        self.tones = KINDS[m[4]]
        self.bass = (NOTES[m[5]] + acc[m[6]]) % 12 if m[5] else self.root

    def degree(self, d):
        """degree 1-8 in semitones above the root: the chord's own third, fifth and seventh"""
        near = {3: (3, 4, 5, 2), 5: (7, 6, 8), 7: (10, 11, 9)}
        if d in near:
            for t in near[d]:
                if t in self.tones:
                    return t
        minor = 3 in self.tones
        return {1: 0, 2: 2, 3: 4, 4: 5, 5: 7, 6: 8 if 6 in self.tones else 9, 7: 10 if minor else 9, 8: 12}[d]


# ---- a style file ----
class Part:
    def __init__(self, name, kind):
        self.name, self.kind = name, kind
        self.play, self.low, self.high = None, None, None
        self.voices, self.volume, self.loose, self.vary, self.strum = 4, 80, 0, 0, 0
        self.hold = self.legato = self.power = False
        self.pan, self.level = 0, None
        self.patterns = []


class Pattern:
    def __init__(self, section, line):
        self.section, self.line = section, line
        self.weight, self.level, self.every, self.chorus, self.first = 1, None, 0, None, False
        self.rows, self.bars = {}, 0


def read_style(path):
    st = dict(style=os.path.basename(path), meter=4, tempo=(60, 200, 120), grid=8, swing=50, build=0, parts=[], line=1)
    part = pat = None

    def number(words, k, lo, hi):
        if k >= len(words) or not words[k].isdigit() or not lo <= int(words[k]) <= hi:
            raise Mistake('%s needs a number from %d to %d' % (words[k - 1], lo, hi))
        return int(words[k])

    n = 1
    try:
        for n, s in lines(path):
            w = s.split()
            key = w[0]
            if '|' in s:                            # a row of a pattern
                if pat is None:
                    raise Mistake('a row of cells with no section above it (A, B, fill...)')
                name, _, cells = s.strip().partition('|')
                name = name.strip()
                bars = [b.replace(' ', '') for b in cells.split('|') if b.strip()]
                for k, b in enumerate(bars):
                    if len(b) != st['grid']:
                        raise Mistake('bar %d of "%s" has %d cells, not %d' % (k + 1, name, len(b), st['grid']))
                allowed = {'drums': '.oxX', 'line': '.-12345678abcdefgn>', 'chords': '.-oxXn'}[part.kind]
                if name != 'loud' and part.kind != 'drums' and name != {'line': 'notes', 'chords': 'hits'}[part.kind]:
                    raise Mistake('"%s" is not a row of a %s part' % (name, part.kind))
                if part.kind == 'drums' and name not in DRUMS:
                    raise Mistake('no drum is called "%s"; there are %s' % (name, ', '.join(DRUMS)))
                bad = set(''.join(bars)) - set('.123456789' if name == 'loud' else allowed)
                if bad:
                    raise Mistake('"%s" cannot be a cell of "%s"' % (sorted(bad)[0], name))
                if pat.bars and pat.bars != len(bars):
                    raise Mistake('"%s" has %d bars where the rows above have %d' % (name, len(bars), pat.bars))
                pat.bars = len(bars)
                pat.rows[name] = ''.join(bars)
            elif key == 'part':
                if len(w) < 3 or w[2] not in ('drums', 'line', 'chords'):
                    raise Mistake('part needs a name and a kind: drums, line or chords')
                part, pat = Part(w[1], w[2]), None
                st['parts'].append(part)
                k = 3
                while k < len(w):
                    o = w[k]
                    v = w[k + 1] if k + 1 < len(w) else ''
                    if o in ('hold', 'legato', 'power'):
                        part.hold, part.legato = part.hold or o != 'power', part.legato or o == 'legato'
                        part.power = part.power or o == 'power'
                        k += 1
                        continue
                    if o in ('play', 'kit'):
                        if v not in (KITS if o == 'kit' else INSTRUMENTS):
                            raise Mistake('no %s is called "%s"' % ('kit' if o == 'kit' else 'instrument', v))
                        part.play = v
                    elif o == 'range':
                        a, _, b = v.partition('-')
                        part.low, part.high = pitch(a), pitch(b)
                        if part.high - part.low < 12:
                            raise Mistake('a range must be an octave or more')
                    elif o == 'voices': part.voices = number(w, k + 1, 1, 6)
                    elif o == 'volume': part.volume = number(w, k + 1, 0, 100)
                    elif o == 'loose': part.loose = number(w, k + 1, 0, 30)
                    elif o == 'vary': part.vary = number(w, k + 1, 0, 10)
                    elif o == 'pan':
                        if not re.fullmatch(r'-?\d+', v) or abs(int(v)) > 100:
                            raise Mistake('pan is from -100 (left) to 100 (right)')
                        part.pan = int(v)
                    elif o == 'strum': part.strum = number(w, k + 1, 0, 60)
                    else:
                        raise Mistake('part does not know "%s"' % o)
                    k += 2
                if part.play is None:
                    raise Mistake('the part needs %s' % ('a kit' if part.kind == 'drums' else 'play and an instrument'))
                if part.kind != 'drums' and part.low is None:
                    raise Mistake('the part needs a range, such as range E1-G2')
            elif key in SECTIONS:
                if part is None:
                    raise Mistake('a section with no part above it')
                pat = Pattern(key, n)
                part.patterns.append(pat)
                k = 1
                while k < len(w):
                    if w[k] in LEVELS:
                        pat.level = w[k]
                        k += 1
                    elif w[k] == 'first':
                        pat.first = True
                        k += 1
                    elif w[k] == 'chorus':
                        m = re.fullmatch(r'(\d+)(\+?)|last', w[k + 1] if k + 1 < len(w) else '')
                        if not m:
                            raise Mistake('chorus is written: chorus 2, chorus 2+ or chorus last')
                        pat.chorus = 'last' if m[0] == 'last' else (int(m[1]), 99 if m[2] else int(m[1]))
                        k += 2
                    elif w[k] in ('weight', 'every'):
                        setattr(pat, w[k], number(w, k + 1, 1, 16))
                        k += 2
                    else:
                        raise Mistake('a section does not know "%s"' % w[k])
            elif key == 'style': st['style'] = s.split(None, 1)[1]
            elif key == 'meter':
                if len(w) != 2 or w[1] not in ('4/4', '3/4'):
                    raise Mistake('meter is 4/4 or 3/4')
                st['meter'] = int(w[1][0])
            elif key == 'tempo':
                m = re.fullmatch(r'tempo\s+(\d+)-(\d+)\s+usual\s+(\d+)', s.strip())
                if not m:
                    raise Mistake('tempo is written: tempo 100-160 usual 128')
                st['tempo'] = tuple(int(x) for x in m.groups())
            elif key == 'grid': st['grid'] = number(w, 1, 3, 48)
            elif key == 'swing': st['swing'] = number(w, 1, 50, 75)
            elif key == 'build': st['build'] = number(w, 1, 0, 50)
            else:
                raise Mistake('"%s" is not a word it knows' % key)
        for p in st['parts']:
            if not p.patterns:
                raise Mistake('part %s has no patterns' % p.name)
            for q in p.patterns:
                n = q.line
                if not q.bars:
                    raise Mistake('section %s of part %s has no rows' % (q.section, p.name))
                if q.section == 'fill' and q.bars != 1:
                    raise Mistake('a fill is one bar')
        if st['grid'] % st['meter']:
            raise Mistake('grid %d does not divide into %d beats' % (st['grid'], st['meter']))
    except Mistake as e:
        raise Mistake('%s, line %d: %s' % (os.path.basename(path), n, e))
    return st


# ---- a song file ----
def read_song(path, beats=4):
    song = dict(title='', key='C', tempo=None, style='bossa', meter='4/4', choruses=1, intro=0, ending='on', take='1', melody='flute 90', mix=[], bars=[], tune=[])
    section, n, tunebar, tied = 'A', 1, 0, None
    try:
        for n, s in lines(path):
            if '|' in s:
                head, _, rest = s.strip().partition('|')
                if head.strip() == 'tune':          # a bar at a time: E5:3/2 F5:1/2 r:1 G5:1~ (~: it goes on)
                    for b in rest.rstrip().removesuffix('|').split('|'):
                        at = 0
                        for w in b.split():
                            more, w = w.endswith('~'), w.rstrip('~')
                            p, _, l = w.partition(':')
                            a, _, d = (l or '1').partition('/')
                            u = int(a) * 24 // int(d or 1)
                            if p != 'r':
                                if tied and tied[2] == pitch(p):
                                    tied[1] += u
                                else:
                                    tied = [tunebar * beats * 24 + at, u, pitch(p)]
                                    song['tune'].append(tied)
                            tied = tied if more and p != 'r' else None
                            at += u
                        if at > beats * 24:
                            raise Mistake("the tune's bar %d does not add up" % (tunebar + 1))
                        tunebar += 1
                    continue
                if head.strip():
                    section = head.strip()
                    if section not in ('A', 'B', 'C', 'D'):
                        raise Mistake('a section is A, B, C or D')
                for b in rest.split('|'):
                    w = b.split()
                    if not w:
                        continue
                    if beats % len(w):
                        raise Mistake('%d chords do not divide a bar of %d beats' % (len(w), beats))
                    bar = [None] * beats
                    for k, c in enumerate(w):
                        if c != '.':
                            bar[k * beats // len(w)] = 'rest' if c == 'rest' else Chord(c)
                    song['bars'].append((section, bool(head.strip()) and not any(x[2] == n for x in song['bars']), n, bar))
            else:
                k, v = (s.strip().split(None, 1) + [''])[:2]
                if k == 'mix':
                    song['mix'].append(v.split())
                    continue
                if k not in song or k in ('bars', 'tune'):
                    raise Mistake('"%s" is not a word it knows' % k)
                if k == 'meter':
                    if v not in ('4/4', '3/4') or song['bars'] or song['tune']:
                        raise Mistake('meter is 4/4 or 3/4, above the bars')
                    beats = int(v[0])
                song[k] = v
    except Mistake as e:
        raise Mistake('%s, line %d: %s' % (os.path.basename(path), n, e))
    need = max([-(-(at + u) // (beats * 24)) for at, u, _ in song['tune']], default=0)
    while len(song['bars']) < need:                 # (the tune may go on after the chords, or have none)
        song['bars'].append((section, False, 0, [None] * beats))
    return song


# ---- the band ----
def settle(song, st):
    """the song's own settings of its style's players: mix piano 60 busy play organ; mix strings off"""
    for m in song['mix']:
        for p in [p for p in st['parts'] if p.name == m[0]]:
            for k, w in enumerate(m[1:], 1):
                if w.isdigit(): p.volume = int(w)
                elif w in LEVELS: p.level = w
                elif w == 'off': st['parts'].remove(p)
                elif m[k - 1] == 'play': p.play = w[4:] if w.startswith('kit-') else w


def voicing(ch, part, last, rootless, drift=0, chance=None):
    """the notes of a chords part: of every close position in its range, the one nearest the last one. drift moves the
    middle it keeps to, in semitones; chance (a random source) lets a nearly as good one be taken"""
    if part.power:                                  # (the root, the fifth and the octave, whatever the chord)
        low = part.low + (ch.root - part.low) % 12
        return [q for q in (low, low + next((t for t in (7, 6, 8) if t in ch.tones), 7), low + 12) if q <= part.high]
    tones = list(ch.tones)
    if len(tones) > part.voices and rootless:
        tones.remove(0)                             # (the bass has the root)
    if len(tones) > part.voices and 7 in tones:
        tones.remove(7)                             # (then the fifth: it says least)
    tones = tones[:part.voices]
    pcs = sorted({(ch.root + t) % 12 for t in tones})
    mid = (part.low + part.high) / 2 + drift
    best = None
    for low in range(part.low, part.high + 1):
        if low % 12 not in pcs:
            continue
        v, p = [], low
        while len(v) < max(len(pcs), min(part.voices, 4)):
            if p % 12 in pcs:
                v.append(p)
            p += 1
        if v[-1] > part.high:
            break
        cost = 0.4 * abs(sum(v) / len(v) - mid)
        if last:
            cost += (sum(min(abs(a - b) for b in last) for a in v) + abs(v[-1] - last[-1])) / len(v)
        if chance:
            cost += chance.random() * part.vary / 5
        if best is None or cost < best[0]:
            best = (cost, v)
    if best is None:
        raise Mistake('the range of part %s is too small for %s' % (part.name, ch.text))
    return best[1]


def fold(p, part):
    while p < part.low: p += 12
    while p > part.high: p -= 12
    return p


def varied(part, row, cells, rnd, grid):
    """a pattern's row with small changes, as a player makes them: how many is the part's vary, 0 to 10"""
    v = part.vary / 10
    out = list(cells)
    for i, c in enumerate(cells):
        x, first = rnd.random(), i % grid == 0
        if part.kind == 'drums':
            if row in ('kick', 'rim', 'crash', 'claves'):
                continue                            # (what the rhythm hangs on stays)
            if c == 'o' and x < 0.25 * v: out[i] = '.' if x < 0.1 * v else 'x'
            elif c == 'x' and x < 0.12 * v: out[i] = 'o'
            elif c == '.' and x < 0.10 * v and (i == 0 or cells[i - 1] == '.'): out[i] = 'o'
        elif part.kind == 'chords':
            if c in 'ox' and not first and x < 0.15 * v: out[i] = '.'
            elif c == 'x' and x > 1 - 0.25 * v: out[i] = 'o'
            elif c == '.' and x < 0.12 * v and (i + 1 == len(cells) or cells[i + 1] in '.-'): out[i] = 'o'
        else:
            if c == '5' and x < 0.3 * v: out[i] = 'e'
            elif c == 'e' and x < 0.3 * v: out[i] = '5'
            elif c == '1' and not first and x < 0.2 * v: out[i] = '8'
            elif c == '-' and i % grid == grid - 1 and part.low < 45 and x < 0.4 * v: out[i] = '>'
    return ''.join(out)


def arrange(song, st, level='normal', take=1, tune=False):
    """(part, start tick, length, note, loudness) for the whole song, and the number of bars"""
    beats = st['meter']
    if song['meter'] != '%d/4' % beats:
        raise Mistake('the song is in %s and the style in %d/4' % (song['meter'], beats))
    tempo = int(song['tempo'] or st['tempo'][2])
    ms = tempo * TPB / 60000                        # ticks in a millisecond
    order = []                                      # each bar: section, place in it, last before a change, chords, chorus
    once = [(sec, bar) for sec, _, _, bar in song['bars']]
    marks = [m for _, m, _, _ in song['bars']]
    intro, choruses = min(int(song['intro']), len(once)), int(song['choruses'])
    for k in range(intro):
        order.append(('intro', k, k == intro - 1, once[len(once) - intro + k][1], 1))
    for c in range(1, choruses + 1):
        at = 0
        for k, (sec, bar) in enumerate(once):
            if marks[k] or k == 0:
                at = 0
            order.append((sec, at, k + 1 == len(once) or marks[k + 1], bar, c))
            at += 1
    if song['ending'] == 'on':
        order.append(('ending', 0, False, [Chord(song['key'])] + [None] * (beats - 1), choruses))
    total = len(order) * beats
    chord, begin, now, since = [], [], None, 0      # the chord of every beat, and the beat it came in on
    if intro and once[-intro][1][0] is None:        # (an intro that starts in the middle of a chord plays it)
        now = next((b for _, bar in reversed(once[:-intro]) for b in reversed(bar) if b is not None), None)
    for _, _, _, bar, _ in order:
        for b in bar:
            if b is not None:
                now, since = b, len(chord)
            chord.append(now)
            begin.append(since)

    def lasts(b):
        n = b + 1
        while n < total and begin[n] == b:
            n += 1
        return n - b

    def at(tick, ahead=0):
        """the chord at a tick (ahead 1: at the beat after it), and the tick it ends; from half a beat before, if it
        comes early"""
        b = min(tick // TPB + ahead, total - 1)
        if not ahead and b + 1 < total and begin[b + 1] == b + 1 and tick % TPB >= TPB // 2:
            if isinstance(chord[b + 1], Chord) and chord[b + 1].early:
                b += 1
        end = begin[b] + lasts(begin[b])
        early = end < total and isinstance(chord[end], Chord) and chord[end].early
        return chord[b], end * TPB - (TPB // 2 if early else 0)

    def swung(tick):
        """swing moves the second half of each beat later"""
        b, r = divmod(tick, TPB)
        half, s = TPB / 2, st['swing'] / 100 * TPB
        return b * TPB + (r * s / half if r < half else s + (r - half) * (TPB - s) / half)

    out = []
    bass = any(p.kind == 'line' and p.low < 45 for p in st['parts'])
    whole = level
    for p in st['parts']:
        level = p.level or whole
        rnd = Rnd('%s/%s/%s' % (take, p.name, song['title']))   # (each part its own: one changed, the rest stay)
        hand = Rnd('%s/%s/hand' % (take, p.name))   # (and its unevenness)
        grid = st['grid']
        cell = beats * TPB // grid
        groups = []                                 # what is struck together: [tick, end, the chord's end, notes, loudness]
        pat, rows, left, off, last, whose, drift = None, {}, 0, 0, None, None, 0

        def choices(name, place, chorus):
            """the patterns for a section here: one that names this bar, this level or this chorus goes before one that
            does not"""
            c = [q for q in p.patterns if q.section == name and (place == 0 or not q.first) and (not q.every or (place + 1) % q.every == 0) and
                 (q.level or 'normal') in (level, 'normal') and
                 (not q.chorus or (chorus == choruses if q.chorus == 'last' else q.chorus[0] <= chorus <= q.chorus[1]))]
            if level != 'normal':
                c = [q for q in c if q.level == level] or c
            for key in ('first', 'every', 'chorus'):
                c = [q for q in c if getattr(q, key)] or c
            return c

        for k, (sec, place, change, _, chorus) in enumerate(order):
            if place % 4 == 0:                      # each four bars the hands move a little, and up as the song goes on
                drift = (rnd.random() * 8 - 4 + 2 * (chorus - 1)) * p.vary / 10
            fills = choices('fill', place, chorus) if change else []
            have = fills
            if not fills and (left <= 0 or place == 0):
                have = choices(sec, place, chorus)
                if not have and sec != 'A' and sec != 'ending' and not any(q.section == sec for q in p.patterns):
                    have = choices('A', place, chorus)
            if fills or left <= 0 or place == 0:
                old = pat
                pat = have[rnd.choice([q.weight / (3 if q is old and len(have) > 1 else 1) for q in have])] if have else None
                rows = {row: varied(p, row, cells, rnd, grid) if row != 'loud' else cells for row, cells in pat.rows.items()} if pat else {}
                left, off = (pat.bars if pat else 1), 0
            left -= 1
            start = k * beats * TPB
            grow = st['build'] / 100 * ((chorus - 1) / (choruses - 1) - 0.5) if choruses > 1 else 0
            for row, cells in rows.items():
                if row == 'loud':
                    continue
                cells = cells[off * grid:]          # (a note may be held into the pattern's next bar)
                loud = rows.get('loud', '')[off * grid:]
                i = 0
                while i < grid:
                    c, first = cells[i], i
                    i += 1
                    if c in '.-':
                        continue
                    while i < len(cells) and cells[i] == '-':
                        i += 1
                    t = start + first * cell
                    ch, ends = at(t)
                    if c == 'n' or c == '>':
                        ch, ends = (at(t, 1)[0], t + cell) if c == '>' else at(t, 1)
                    if not isinstance(ch, Chord) or ch.accent:
                        continue                    # (a rest; or a stop or a hold: all together, below)
                    vel = LOUD.get(c, 84)
                    if loud and loud[first].isdigit():
                        vel = 20 + 11 * int(loud[first])
                    vel *= 1 + grow
                    if p.kind != 'drums' and first == 0:
                        vel += 4
                    vel += p.vary * 0.8 * math.sin(math.pi * (place % 4 + first / grid) / 4)   # (four bars swell and fall)
                    if p.kind == 'drums':
                        notes = [DRUMS[row]]
                    elif p.kind == 'chords':
                        if whose is not ch or rnd.random() < 0.035 * p.vary:
                            last = voicing(ch, p, last, bass, drift, rnd)
                            whose = ch
                        notes = last
                    else:
                        if c in 'n>':
                            goal = fold(p.low + (ch.bass - p.low) % 12, p)
                            up = (last and last[0] <= goal and goal - 1 >= p.low) or goal + 1 > p.high
                            notes = [goal if c == 'n' else goal - 1 if up else goal + 1]
                        else:
                            d = int(c) if c.isdigit() else 'abcdefg'.index(c) + 1     # (a-g: an octave lower)
                            base, step = p.low + (ch.root - p.low) % 12, ch.degree(d)
                            if d in (1, 8) and ch.bass != ch.root:     # (C/E: its root is E, for the bass)
                                base, step = p.low + (ch.bass - p.low) % 12, 12 * (d == 8)
                            notes = [fold(base + step - (12 if c.isalpha() else 0), p)]
                        last = notes
                    groups.append([t, start + i * cell, ends, notes, vel])
            for b in range(k * beats, (k + 1) * beats):   # a stop or a hold: one hit by the whole band
                ch = chord[b]
                if not pat or begin[b] != b or not isinstance(ch, Chord) or not ch.accent:
                    continue
                end = (b + lasts(b)) * TPB if ch.accent == '_' else b * TPB + TPB // 3
                if p.kind == 'drums':
                    notes = [DRUMS['kick'], DRUMS['crash' if ch.accent == '_' else 'snare']]
                elif p.kind == 'line':
                    notes = last = [fold(p.low + (ch.bass - p.low) % 12, p)]
                else:
                    notes = last = voicing(ch, p, last, bass)
                    whose = ch
                groups.append([b * TPB, end, end, notes, 108])
            off += 1
            if fills:
                left = 0                            # (after a fill a pattern is chosen again)
        # the groups' lengths: to the next one for hold, never past it, and not into another chord
        groups.sort(key=lambda g: g[0])
        sounding = {}                               # (legato: the notes held over from the last group)
        for i, (t, end, ends, notes, vel) in enumerate(groups):
            nxt = groups[i + 1][0] if i + 1 < len(groups) else len(order) * beats * TPB
            if p.kind == 'drums':
                t1 = t + cell // 2
            else:
                t1 = min(nxt, ends) if p.hold else min(end, nxt, ends)
            t0, t1 = swung(t), swung(t1)
            length = t1 - t0 if p.hold else (t1 - t0) * 0.96
            t0 += hand.gauss(p.loose * 0.8) * ms
            vel += hand.gauss(p.loose)
            keep = {}
            for j, q in enumerate(notes):
                if p.legato and q in sounding and abs(out[sounding[q]][1] + out[sounding[q]][2] - t0) < TPB // 4:
                    o = out[sounding[q]]
                    out[sounding[q]] = (p, o[1], int(t0 + length - o[1]), q, o[4])
                    keep[q] = sounding[q]
                    continue
                up = t % (beats * TPB // 2) != 0    # (a strum: up the strings on the beat, down off it)
                late = p.strum * ms * ((len(notes) - 1 - j) if up else j) / max(1, len(notes) - 1)
                out.append((p, max(0, int(t0 + late)), max(30, int(length - late)), q, int(max(1, min(127, vel)))))
                keep[q] = len(out) - 1
            sounding = keep
    if tune and song['tune']:                       # the melody, each time through: a player of its own, after the style's
        who, _, loud = song['melody'].partition(' ')
        p = Part('melody', 'line')
        p.play, p.volume, p.low, p.high = who, int(loud or 80), 60, 127
        st['parts'] = [x for x in st['parts'] if x.name != 'melody'] + [p]
        size = beats * 24
        for k, (sec, _, _, bar, chorus) in enumerate(order):
            if sec in ('intro', 'ending'):
                continue
            b = (k - intro) % len(once)
            for at, n, q in song['tune']:
                if b * size <= at < (b + 1) * size:
                    t0, t1 = swung(k * beats * TPB + (at - b * size) * 20), swung(k * beats * TPB + (at - b * size + n) * 20)
                    out.append((p, int(t0), int((t1 - t0) * 0.97), q, 92))
    return out, len(order)


# ---- the MIDI file ----
def varlen(n):
    b = [n & 0x7F]
    while n > 0x7F:
        n >>= 7
        b.insert(0, n & 0x7F | 0x80)
    return bytes(b)


def midi_file(path, song, st, notes, tempo):
    def track(ev):
        data, now = b'', 0
        for t, _, e in sorted(ev, key=lambda x: (x[0], x[1])):
            data += varlen(t - now) + e
            now = t
        data += b'\x00\xff\x2f\x00'
        return b'MTrk' + struct.pack('>I', len(data)) + data

    name = lambda s: b'\xff\x03' + varlen(len(s)) + s.encode('latin-1', 'replace')
    tracks = [track([(0, 0, name(song['title'])), (0, 1, b'\xff\x51\x03' + struct.pack('>I', 60000000 // tempo)[1:]),
                     (0, 1, b'\xff\x58\x04' + bytes((st['meter'], 2, 24, 8)))])]
    for k, p in enumerate(st['parts']):
        ch = 9 if p.kind == 'drums' else k if k < 9 else k + 1
        prog = KITS[p.play] if p.kind == 'drums' else INSTRUMENTS[p.play]
        ev = [(0, 0, name(p.name)), (0, 1, bytes((0xC0 | ch, prog))), (0, 1, bytes((0xB0 | ch, 7, 100 if p.kind == 'drums' else p.volume * 127 // 100))),
              (0, 1, bytes((0xB0 | ch, 10, 64 if p.kind == 'drums' else 64 + int(p.pan * 63 / 100)))),
              (0, 1, bytes((0xB0 | ch, 91, 0 if p.kind == 'drums' or p.kind == 'line' and p.low < 45 else 64)))]
        mine, later = sorted((x for x in notes if x[0] is p), key=lambda x: x[1]), {}
        for k in range(len(mine) - 1, -1, -1):      # (a note ends before it is struck again: its end would stop the new one)
            _, t, n, note, vel = mine[k]
            mine[k] = (p, t, max(1, min(n, later.get(note, 1 << 30) - t - 1)), note, vel)
            later[note] = t
        for q, t, n, note, vel in mine:
            if q is p:
                if p.kind == 'drums':               # (two drums parts share the channel: the volume is in the notes)
                    vel = max(1, min(127, vel * p.volume // 80))
                ev.append((t, 3, bytes((0x90 | ch, note, vel))))
                ev.append((t + n, 2, bytes((0x80 | ch, note, 0))))
        tracks.append(track(ev))
    with open(path, 'wb') as f:
        f.write(b'MThd' + struct.pack('>IHHH', 6, 1, len(tracks), TPB) + b''.join(tracks))


def main():
    a = sys.argv[1:]
    try:
        if a and a[0] == '--check':
            for f in a[1:]:
                st = read_style(f)
                print('%s: %s, %d parts, %d patterns' % (os.path.basename(f), st['style'], len(st['parts']),
                                                          sum(len(p.patterns) for p in st['parts'])))
            return 0
        opt = {}
        while any(x.startswith('--') for x in a):
            k = next(i for i, x in enumerate(a) if x.startswith('--'))
            opt[a[k][2:]] = a[k + 1]
            del a[k:k + 2]
        if not a:
            sys.exit(__doc__)
        song = read_song(a[0])
        st = read_style(os.path.join(STYLES, (opt.get('style') or song['style']) + '.txt'))
        settle(song, st)
        notes, bars = arrange(song, st, opt.get('level', 'normal'), opt.get('take', song['take']), True)
        out = a[1] if len(a) > 1 else os.path.splitext(a[0])[0] + '.mid'
        midi_file(out, song, st, notes, int(song['tempo'] or st['tempo'][2]))
        ends = sorted([(t, 1) for _, t, n, _, _ in notes] + [(t + n, -1) for _, t, n, _, _ in notes])
        now = most = 0
        for _, d in ends:
            now += d
            most = max(most, now)
        print('%s: %d bars, %d notes, at most %d at once' % (out, bars, len(notes), most))
        for p in st['parts']:
            q = [x[3] for x in notes if x[0] is p]
            print('  %-8s %4d notes, %d to %d' % (p.name, len(q), min(q, default=0), max(q, default=0)))
    except (Mistake, OSError) as e:
        sys.exit(str(e))


if __name__ == '__main__':
    main()
