"""helpgen.py [--check]: HELP's topics (Inc/help.h, built into the firmware) from the manual's reference sections.

Every syntax line of docs/manual/ref/*.txt (reftext.py describes them) is a topic: each line of a cell, not only its
first, as a cell often has several commands (GIT CLONE, GIT PULL...). A line's name is the capital words it begins
with: "GIT CLONE", "MM.INFO(EXISTS FILE", "LEFT$(". The commands that an appendix lists, RAY's and TURTLE's, come
from its tables (CHAPTERS). HELP finds a topic by the start of its text; the editor's F11 by its name.

What the manual does not have as a syntax, such as the operators, is in help_extra.txt beside this file, one to a
line; "NAME => text" when the name is not what the text begins with, and "NOTE syntax => note" puts a note after
a topic of the manual's.

It ends with an error when a command or function of the firmware (Inc/allcommands.h) has no topic, so that a new one
cannot be forgotten: write it in the manual, then run this. --check writes nothing, and fails if help.h is not what
the manual gives now.

help.h's format is for size: a topic is the number of characters it begins with that are those of the one before it,
the length of its name, and the rest of its text (HelpNext() in Commands.c reads them, in order)."""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
REF = os.path.join(ROOT, 'docs', 'manual', 'ref')
OUT = os.path.join(ROOT, 'Inc', 'help.h')
EXTRA = os.path.join(HERE, 'help_extra.txt')
NAMES = ('commands', 'functions', 'options', 'variables', 'obsolete')
FOLD = {'\u2018': "'", '\u2019': "'", '\u201c': '"', '\u201d': '"', '\u2026': '...', '\u2013': '-', '\u2011': '-',
        '\u2212': '-', '\u00a0': ' ', '\u00b1': '+/-', '\u00b0': ' deg', '\u00b5': 'u', '\t': ' ', '\u00d7': 'x'}
# an appendix whose tables list a command's forms: what is put before a row's text, and which rows are syntaxes
CHAPTERS = (('36_appendix_g_turtle.md', 'TURTLE ', r'[A-Z]{2,}( |$)(?!Pattern)'),
            ('45_appendix_p_raycaster.md', '', r'RAY[ (]'))
# names in the firmware's tables that nobody types: tokens that stand for several functions, commands or variables
INTERNAL = ('BITBYTEFLAG', 'EOFLOCLOF', 'SCHANGE$', 'TOPBOTTOM', '~')
MAXTEXT = 254                                       # STRINGSIZE - 2 (Commands.c)


def fold(s):
    for a, b in FOLD.items():
        s = s.replace(a, b)
    bad = [c for c in s if not ' ' <= c <= '~']
    if bad:
        sys.exit('no ASCII for %r in %r: add it to FOLD' % (bad[0], s))
    return s


def heads(path):
    """The syntax lines of each entry: a list of lists."""
    out, on = [], False
    with open(path, encoding='utf-8') as f:
        for l in f.read().split('\n'):
            if l.startswith(('=== ', '=+= ')):
                on, l = True, l[4:]
                out.append([])
            elif l.startswith('---'):
                on = False
            if on and not l.startswith('# '):
                l = re.sub(r'^\s*\{[^}]*\}', '', l)          # the paragraph's attributes
                l = l.replace('\\n', '\n').replace('**', '\x01')
                out[-1].append(fold(re.sub(r'\\(.)', r'\1', l).replace('\n', '\x02')).replace('\x02', '\n')
                               if '\n' not in l and '\x01' not in l else l)
    return out


def tidy(s):
    s = re.sub(r'\s+', ' ', s).strip()
    s = re.sub(r'\(\s+', '(', s)
    return re.sub(r'\s+\)', ')', s)


def lines_of(entry):
    """An entry's syntaxes: its lines without the "or" between them, those that go on on the next line joined."""
    raw = []
    for l in entry:
        if '\x01' in l:                                     # a heading (**Matrix arithmetic**)
            continue
        l = re.sub(r'\\(.)', r'\1', l) if '\n' in l else l
        parts = l.split('\n')
        if len(parts) > 1 and not any(p.strip() == 'or' for p in parts) and \
                not all(re.match(r'\s*\w+[%!$] = ', p) for p in parts):
            parts = [' '.join(parts)]                       # one syntax on several lines (DO ... LOOP)
        raw += [tidy(fold(p)) for p in parts]
    out = []
    for l in raw:
        if l.startswith('Example'):                         # DIM's
            break
        if not l or l == 'or' or re.match("'[a-z]", l):       # ('decl' is..., the words of DIM's syntax)
            continue
        l = re.sub(r'^(<statements> )+', '', l)             # SELECT CASE's: CASE ELSE, END SELECT
        if out and out[-1].count('(') > out[-1].count(')') and l[0] in '[,)' or out and out[-1].endswith(','):
            out[-1] = tidy(out[-1] + ' ' + l)
        else:
            out.append(l)
    return out


def name_len(s):
    """The length of the name a syntax begins with; 0 when it is not a syntax."""
    m = re.match(r"[A-C]:|[A-Z][A-Z0-9_.]*[$%!]?(?=[ (,=]|$)|[A-Z]{3}\w*(?=[ (,=]|$)|[#*/?'@][A-Z/*]*|[-+<>=^\\&|]+", s)
    if not m:
        return 0
    n = m.end()
    if s[n:n + 1] == '(':
        n += 1
        m = re.match(r'\.?[A-Z][A-Z0-9_]*(?=[ ,)|]|$)', s[n:])
        if not m:
            return n
        n += m.end()
    while True:                                             # the words that go on in capitals
        m = re.match(r' [A-Z][A-Z0-9_]*(?=[ ,)=]|$)', s[n:])
        if not m or s[n + m.end():n + m.end() + 2] == ' |':
            return n
        n += m.end()


def manual():
    """[(name, text)] of the manual's syntaxes, and the lines that are none."""
    topics, other = [], []
    for sec in NAMES:
        for e in heads(os.path.join(REF, sec + '.txt')):
            for s in lines_of(e):
                m = re.match(r'\w+[%!$] = (MATH\(.*)', s)     # complex% = MATH(C_CPLX r!, i!)
                s = m[1] if m else s
                n = name_len(s)
                if n:
                    topics.append((s[:n], s))
                else:
                    other.append((sec, s))
    return topics + chapters(), other


def chapters():
    """The syntaxes that the reference sections leave to the tables of an appendix (CHAPTERS)."""
    topics = []
    for name, before, only in CHAPTERS:
        with open(os.path.join(ROOT, 'docs', 'manual', 'text', name), encoding='utf-8') as f:
            rows = re.findall(r'(?m)^\| (.+?) \| ', f.read())
        found = 0
        for c in rows:
            if not re.match(only, c):
                continue
            c = tidy(fold(re.sub(r'\\(.)', r'\1', c.replace('`', ''))))
            for s in re.split(r'(?<=\)), (?=RAY\()', c):    # RAY(MAPW), RAY(MAPH)
                s = before + s
                topics.append((s[:name_len(s)], s))
                found += 1
        if not found:
            sys.exit('no syntax found in the tables of ' + name)
    return topics


def extras():
    topics, notes = [], []
    with open(EXTRA, encoding='ascii') as f:
        for l in f.read().split('\n'):
            l = l.rstrip()
            if not l or l.startswith(';'):
                continue
            if l.startswith('NOTE '):
                notes.append(l[5:].split(' => ', 1))
            elif ' => ' in l:
                topics.append(tuple(l.split(' => ', 1)))
            else:
                topics.append((l[:name_len(l)], l))
    return topics, notes


def firmware():
    """The names in the firmware's tables: commands, functions and operators."""
    with open(os.path.join(ROOT, 'Inc', 'allcommands.h'), encoding='latin-1') as f:
        t = re.sub(r'//[^\n]*|/\*.*?\*/', '', f.read(), flags=re.S)
    return re.findall(r'\{\s*(?:\(\w+ \*\))?"((?:[^"\\]|\\.)+)"\s*,', t)


def build():
    topics, other = manual()
    more, notes = extras()
    for syn, note in notes:
        hit = [i for i, t in enumerate(topics) if t[1] == syn]
        if not hit:
            sys.exit('help_extra.txt: a note for "%s", which the manual does not have' % syn)
        for i in hit:
            topics[i] = (topics[i][0], topics[i][1] + '  ' + note)
    have = {n.upper() for n, _ in topics}
    for n, _ in more:
        if n.isalpha() and n.upper() in have:
            print('help_extra.txt: "%s" is in the manual now, and can go' % n)
    seen, out = set(), []
    for t in sorted(topics + more, key=lambda t: t[0].upper()):    # (stable: the manual's order in one name)
        if t not in seen:
            seen.add(t)
            out.append(t)
    return out, other


def write(topics):
    q = lambda s: s.replace('\\', '\\\\').replace('"', '\\"').replace('?', '\\?')
    rows, prev, size = [], '', 0
    for name, text in topics:
        whole = text if text.startswith(name) else name + '\x03' + text
        if len(whole) > MAXTEXT:
            sys.exit('%d characters, %d at most: %s' % (len(whole), MAXTEXT, whole))
        k = 0
        while k < min(len(prev), len(whole)) and prev[k] == whole[k]:
            k += 1
        rest = q(whole[k:]).replace('\x03', '\\003""')
        rows.append('"\\%03o\\%03o" "%s\\0"' % (k, len(name), rest))
        size += 3 + len(whole) - k
        prev = whole
    head = '''/* HELP's topics, made from the user manual by tools/manual/helpgen.py: do not change them here, but in the manual's
   reference text (docs/manual/ref) or, for what is not there, in tools/manual/help_extra.txt, and run it again.

   A topic: how many characters it begins with are those of the topic before it, the length of its name, and the rest
   of its text (HelpNext() in Commands.c). Where the name is not what the text begins with, the name and a \\003 come
   before it. A name of no length ends them. */
#ifndef __HELP_H
#define __HELP_H
'''
    body = 'static const char help_data[] =\n ' + '\n '.join(rows) + '\n "\\000\\000";\n#endif\n'
    return (head + body).replace('\n', '\r\n').encode('ascii'), size


def main():
    topics, other = build()
    names = [n.upper().rstrip('(') for n, _ in topics]
    miss = []
    for c in firmware():
        c = c.replace('\\\\', '\\').upper().rstrip('( ')
        if c and c not in INTERNAL and not any(n == c or n.startswith((c + ' ', c + '(')) for n in names):
            miss.append(c)
    data, size = write(topics)
    if '--list' in sys.argv:
        for n, t in topics:
            print('%-34s %s' % (n, t))
        for o in other:
            print('NOT A TOPIC: %s: %s' % o)
    print('%d topics, %d bytes' % (len(topics), size))
    if miss:
        sys.exit('no topic for: ' + ', '.join(miss))
    if '--check' in sys.argv:
        with open(OUT, 'rb') as f:
            if f.read() != data:
                sys.exit('Inc/help.h is not what the manual gives: run tools/manual/helpgen.py')
        return
    with open(OUT, 'wb') as f:
        f.write(data)


if __name__ == '__main__':
    main()
