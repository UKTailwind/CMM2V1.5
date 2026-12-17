"""monkey.py [RUNS] [vga]: a finger, a mouse and a keyboard gone mad, on the program on the PC with its memory checked: it must never
crash, whatever is pressed. vga: the PicoMite's 640 x 480, and its memory. MIT License, as cmm2img.h."""
import os, random, shutil, sys, tempfile
from ui_test import run, APP

# a card of its own, as it saves songs and lines up the touch screen anywhere
vga = 'vga' in sys.argv
bad, card = 0, tempfile.mkdtemp()
shutil.copytree(os.path.join(APP, 'out/app_g1' if vga else 'out/app'), card, dirs_exist_ok=True)
unix = '/mnt/' + card[0].lower() + card[2:].replace('\\', '/') + '/'
for n in range(int(sys.argv[1]) if len(sys.argv) > 1 else 6):
    r = random.Random(n)
    s = ['wait 300'] if n % 2 else ['wait 6500']
    if n % 4:                                       # (each of the four screens in its turn)
        s.append('tap %d 28' % (0, 760, 862, 965)[n % 4])
    for _ in range(1500):
        x, y, k = r.randrange(0, 1024) & ~1, r.randrange(0, 600), r.random()
        if x > 940 and y > 540:                     # (not Quit)
            continue
        if k < 0.70: s.append('tap %d %d' % (x, y))
        elif k < 0.78: s += ['press %d %d' % (x, 60 + y % 240), 'move %d %d' % (r.randrange(1024), 60 + r.randrange(240)), 'move %d %d' % (r.randrange(1024), r.randrange(600)), 'lift']
        elif k < 0.82: s += ['mouse %d %d %d' % (x, y, r.choice((1, 2))), 'mouse %d %d 0' % (x, y)]
        elif k < 0.85: s.append('wheel %d' % r.choice((-1, 1)))
        elif k < 0.93: s += ['type ' + r.choice(('Dm7', 'F#9', 'Bb', 'rest', 'C/E', 'q', 'Ab13', 'cde.fgt3ab', 'rj1g2a5')), 'key 13']
        elif k < 0.96: s.append('key %d' % r.choice((27, 32, 8, 0x80, 0x81, 0x82, 0x83, 26, 25)))
        else: s.append('wait %d' % r.choice((50, 400, 2500)))
    s += ['shot out/monkey%d.ppm' % n, 'stats']
    code, out = run('\n'.join(s) + '\n', unix, vga=vga, ROOM=(0, 4600 if vga else 6600)[n % 2])
    code = code or 99 * ('runtime error' in out)     # (what the sanitizer says, it says and goes on)
    print(n, 'code', code, out.strip()[-700:] if code else out.strip().splitlines()[-1:])
    bad += code != 0
shutil.rmtree(card, ignore_errors=True)
sys.exit(bad != 0)
