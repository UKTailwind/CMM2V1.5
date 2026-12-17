"""manual_shots.py: the pictures of The Maximite Orchestra's manual (docs/orchestra/images), taken from the program itself on the
PC (out/ui_test: the same screens, pixel for pixel, as a Colour Maximite 2's) and, on some, numbers for the text to refer to.
Run it again when a screen changes, then guide.py orchestra. With the word pico: the PicoMite's, 640 x 480 in its sixteen colours, into
docs/orchestra/pico/images (and then guide.py orchestra-pico). MIT License, as cmm2img.h."""
import os, re, shutil, subprocess, sys, time
from PIL import Image, ImageDraw, ImageFont
from ui_test import run, APP, UNIX

PICO = 'pico' in sys.argv
OUT = os.path.join(APP, '..', '..', 'docs', 'orchestra', *(['pico'] if PICO else []), 'images')
CARD, DRIVE = ('out/app_g1', 'B:') if PICO else ('out/app', 'A:')
TTF = os.path.join(APP, '..', 'browser', 'src', 'dejavu-fonts-ttf-2.37', 'ttf')
font = lambda size, bold=True: ImageFont.truetype(os.path.join(TTF, 'DejaVuSans%s.ttf' % ('-Bold' if bold else '')), size)
mono = lambda size: ImageFont.truetype(os.path.join(TTF, 'DejaVuSansMono.ttf'), size)
P = lambda *a: os.path.join(APP, *a)


def sixteen(im):
    """a picture in the colours that plat_pico.c shows it in"""
    import numpy as np
    c = open(P('src', 'plat_pico.c'), encoding='utf-8').read()
    ink = [int(x, 16) for x in re.findall(r'0x([0-9A-F]{6})', re.search(r'ink\[16\] = \{(.*?)\}', c, re.S)[1])]
    also = {int(a, 16): int(b) for a, b in re.findall(r'\{0x([0-9A-F]{6}), (\d+)\}', c)}
    assert len(ink) == 16 and len(also) == 3

    def lab(v):
        u = np.array([[x >> 16, x >> 8 & 255, x & 255] for x in v]) / 255
        u = np.where(u > .04045, ((u + .055) / 1.055) ** 2.4, u / 12.92)
        x = u @ np.array([[.4124, .2126, .0193], [.3576, .7152, .1192], [.1805, .0722, .9505]]) / np.array([.9505, 1, 1.089])
        f = np.where(x > .008856, np.cbrt(x), 7.787 * x + .13793)
        return np.stack([116 * f[:, 1] - 16, 500 * (f[:, 0] - f[:, 1]), 200 * (f[:, 1] - f[:, 2])], 1)
    a = np.asarray(im).astype(int)
    had, at = np.unique(a[..., 0] << 16 | a[..., 1] << 8 | a[..., 2], return_inverse=True)
    best = ((lab(had)[:, None] - lab(ink)[None]) ** 2).sum(2).argmin(1)
    shown = np.array([ink[also.get(int(h), b)] for h, b in zip(had, best)])[at].reshape(a.shape[:2])
    return Image.fromarray(np.stack([shown >> 16, shown >> 8 & 255, shown & 255], 2).astype('uint8'))


def go(song, script, shots, text=None):
    """the program started on a song, worked by a script; its pictures (name: numbers to put on it) into the manual"""
    if text:
        open(P(CARD, 'songs', song + '.txt'), 'w').write(text)
    open(P(CARD, 'orchestra.ini'), 'w').write('song %s\ntouch 1.00000 0.00 1.00000 0.00\n' % song)
    code, out = run('wait 7000\n' + script, card=DRIVE + '/orchestra/', cd='/tmp/cmm2card', vga=PICO)     # (the folder as it is on a card: it is shown)
    assert code == 0 and 'what is' not in out, (song, code, out)
    for name, marks in shots.items():
        im = Image.open(P('out', name + '.png')).convert('RGB')
        if PICO:
            im = sixteen(im)
        d = ImageDraw.Draw(im)
        for n, (x, y) in enumerate(marks, 1):           # (placed in the program's own 1280 x 720)
            x, y, r, f = x * im.width / 1280, y * im.height / 720, 10 if PICO else 14, font(11 if PICO else 15)
            d.ellipse((x - r, y - r, x + r, y + r), fill=(255, 255, 255), outline=(200, 30, 30), width=2 if PICO else 3)
            t = str(n)
            d.text((x - d.textlength(t, f) / 2, y - (7 if PICO else 9)), t, (200, 30, 30), f)
        im.quantize(256, dither=Image.Dither.NONE).save(os.path.join(OUT, name + '.png'), optimize=True)
        for tries in range(20):                         # (Dropbox may be reading it)
            try:
                os.remove(P('out', name + '.png'))
                break
            except PermissionError:
                time.sleep(0.5)


def shot(name):
    return 'shot out/%s.ppm\n' % name


tab = {'chords': 'tap @820,34\n', 'melody': 'tap @949,34\n', 'band': 'tap @1078,34\n', 'song': 'tap @1207,34\n'}
PLAY = 'tap @60,684\n'


def pictures():
    rag = 'maximite_rag'
    # the four screens, with their numbers
    go('summer', PLAY + 'wait 17500\n' + shot('chords'), {'chords': [(30, 144), (590, 92), (358, 92), (940, 168), (488, 372), (1262, 436), (864, 524), (1264, 584), (1066, 524), (1262, 524), (150, 662), (905, 650)]})
    go(rag, tab['melody'] + PLAY + 'wait 34000\n' + shot('melody'), {'melody': [(600, 90), (330, 240), (500, 360), (674, 362), (900, 362), (1226, 362), (640, 560), (250, 602), (488, 602), (746, 602), (1024, 602), (1264, 602)]})
    go(rag, tab['band'] + PLAY + 'wait 16000\n' + shot('band'), {'band': [(296, 188), (317, 96), (317, 150), (317, 320), (317, 496), (317, 554), (317, 612), (1222, 612)]})
    go(rag, tab['song'] + PLAY + 'wait 45000\n' + shot('song'), {'song': [(640, 82), (404, 250), (404, 392), (404, 598), (846, 250), (846, 322), (846, 392), (846, 462), (846, 598), (1262, 264), (1262, 358), (1262, 452)]})
    go('summer', PLAY + 'wait 17500\n' + shot('cover'), {'cover': []})
    # a first song
    new = tab['song'] + 'tap @110,392\nwait 200\n'
    pad = lambda i: 'tap @%d,470\nwait 300\n' % (8 + i * 181 + 86)
    four = pad(0) + pad(5) + pad(3) + pad(4)
    go('summer', new + four + shot('first_chords') + PLAY + 'wait 7600\n' + shot('first_play'), {'first_chords': [], 'first_play': []})
    # the chords screen's windows
    go('summer', 'tap @970,546\nwait 200\ntap @600,196\ntap @478,286\nwait 100\n' + shot('any_chord') + 'tap @1120,586\nwait 200\npress @130,260\nmove @500,262\nmove @1100,262\nlift\nwait 200\n' + shot('bars_picked'),
       {'any_chord': [], 'bars_picked': []})
    go('summer', 'tap @1170,546\nwait 200\n' + shot('suggest') + 'tap @340,34\nwait 200\n' + shot('key') + 'tap @960,532\nwait 200\ntap @460,34\nwait 200\n' + shot('tempo'), {'suggest': [], 'key': [], 'tempo': []})
    # the tune's
    go('summer', tab['melody'] + 'tap @388,394\n' + ''.join('tap %d 470\nwait 200\n' % (6 + w * 67 + 33) for w in (4, 5, 7, 8)) + 'press 60 200\nmove 80 203\nmove 100 203\nlift\nwait 100\n' + shot('pick_notes') + 'tap @674,394\nwait 100\n' + shot('triplet'),
       {'pick_notes': [], 'triplet': []})
    go('susanna', tab['melody'] + 'tap @629,616\nwait 300\n' + shot('find_chords'), {'find_chords': []})
    # the band's
    go('summer', tab['band'] + PLAY + 'wait 5000\ntap @150,308\nwait 60\n' + shot('style_coming') + 'wait 3000\n' + PLAY + 'wait 300\ntap @620,150\nwait 300\n' + shot('who_plays'), {'style_coming': [], 'who_plays': []})
    go('summer', tab['song'] + 'tap @1067,264\nwait 60\n' + shot('wav'), {'wav': []})
    go('summer', tab['song'] + 'tap @1067,452\nwait 300\n' + shot('mod'), {'mod': []})
    go('grace', PLAY + 'wait 9000\n' + shot('waltz'), {'waltz': []})
    go('twinkle', tab['song'] + 'tap @310,322\nwait 300\n' + shot('open_song'), {'open_song': []})
    # a mistake in a style
    s = open(P('styles/bossa.txt')).read().replace('    hat     | xoxo xoxo | xoxo xoxo |', '    hat     | xoxo xox | xoxo xoxo |', 1).replace('Bossa Nova', 'My Bossa')
    open(P(CARD, 'styles/mybossa.txt'), 'w').write(s)
    go('summer', tab['band'] + 'tap @150,309\nwait 300\n' + shot('mistake'), {'mistake': []})
    os.remove(P(CARD, 'styles/mybossa.txt'))
    go('twinkle', tab['song'] + 'tap @310,392\nwait 74000\n' + shot('demo'), {'demo': []})


def cells(d, x, y, w, h, n, per, title):
    """a ruled row of n cells, a heavier line at each beat"""
    for i in range(n + 1):
        d.line((x + i * w, y, x + i * w, y + h), fill=(90, 90, 90) if i % per == 0 else (200, 200, 200), width=3 if i % per == 0 else 1)
    d.line((x, y, x + n * w, y), fill=(90, 90, 90), width=1)
    d.line((x, y + h, x + n * w, y + h), fill=(90, 90, 90), width=1)
    d.text((x - 130, y + h / 2 - 12), title, (0, 0, 0), mono(20))


def drawings():
    # how the rows of a pattern are read
    im = Image.new('RGB', (1500, 430), (255, 255, 255))
    d = ImageDraw.Draw(im)
    rows = [('hat', 'xoxoxoxo'), ('kick', '..x...x.'), ('rim', '..x...x.'), ('notes', '1-.13-5-'), ('hits', '.x.x.x.x')]
    for b in range(4):
        d.text((150 + b * 320 + 4, 14), 'beat %d' % (b + 1), (200, 30, 30), font(22))
        d.text((150 + b * 320 + 164, 14), 'and', (150, 150, 150), font(20, False))
    for r, (name, row) in enumerate(rows):
        y = 56 + r * 72
        cells(d, 150, y, 160, 56, 8, 2, name)
        for i, c in enumerate(row):
            x = 150 + i * 160
            if c in 'xo':
                g = 10 if c == 'x' else 20
                d.rounded_rectangle((x + 6, y + g, x + (60 if name != 'hits' else 100), y + 56 - g), 6, fill=(47, 111, 179) if c == 'x' else (150, 186, 224))
            elif c.isdigit():
                e = i + 1
                while e < 8 and row[e] == '-':
                    e += 1
                d.rounded_rectangle((x + 6, y + 10, 150 + e * 160 - 8, y + 46), 6, fill=(47, 125, 79))
                d.text((x + 18, y + 14), c, (255, 255, 255), font(22))
            d.text((x + 132, y + 28), c, (120, 120, 120), mono(20))
    im.save(os.path.join(OUT, 'reading.png'), optimize=True)
    # where the four cells of a beat fall with and without swing
    im = Image.new('RGB', (1500, 250), (255, 255, 255))
    d = ImageDraw.Draw(im)
    for r, (what, s) in enumerate((('swing 50', .5), ('swing 67', 2 / 3))):
        y = 40 + r * 110
        d.text((10, y + 16), what, (0, 0, 0), mono(22))
        for b in range(2):
            x = 170 + b * 650
            d.rectangle((x, y, x + 640, y + 60), outline=(90, 90, 90), width=2)
            d.text((x + 4, y - 30), 'beat %d' % (b + 1), (200, 30, 30), font(20))
            for i in range(4):
                f = i / 4
                f = f * s / .5 if f < .5 else s + (f - .5) * (1 - s) / .5
                d.rounded_rectangle((x + f * 640 + 3, y + 8, x + f * 640 + 60, y + 52), 6, fill=(47, 111, 179) if i % 2 == 0 else (150, 186, 224))
                d.text((x + f * 640 + 20, y + 16), str(i + 1), (255, 255, 255), font(20))
    im.save(os.path.join(OUT, 'swing.png'), optimize=True)


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    ini = open(P(CARD, 'orchestra.ini')).read()
    for what in ('songs', 'styles'):                    # (the card as it is given out)
        for f in os.listdir(P(CARD, what)): os.remove(P(CARD, what, f))
        for f in os.listdir(P(what)): shutil.copy(P(what, f), P(CARD, what, f))
    shutil.copy(P('demo.txt'), P(CARD, 'demo.txt'))
    subprocess.run(['wsl.exe', '-d', 'Ubuntu', '-e', 'sh', '-c', 'rm -rf /tmp/cmm2card; mkdir -p "/tmp/cmm2card/%s"; ln -s %s/out /tmp/cmm2card/out; ln -s %s/%s "/tmp/cmm2card/%s/orchestra"' % (DRIVE, UNIX, UNIX, CARD, DRIVE)], check=True)
    try:
        pictures()
    finally:
        open(P(CARD, 'orchestra.ini'), 'w').write(ini)
    if not PICO:
        drawings()
    print(len(os.listdir(OUT)), 'pictures in', os.path.normpath(OUT))
