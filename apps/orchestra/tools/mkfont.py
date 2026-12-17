"""mkfont.py: src/fontdata.c, the program's three sizes of type, drawn from DejaVu Sans Condensed Bold (its licence, Bitstream
Vera's, lets them be used and given away in a program). MIT License, as cmm2img.h.
    python tools/mkfont.py ../browser/src/dejavu-fonts-ttf-2.37/ttf/DejaVuSansCondensed-Bold.ttf
and, with -vga after it, src/fontdata_vga.c, the smaller ones for a PicoMite's 640 x 480."""
import os, sys
from PIL import Image, ImageDraw, ImageFont

NAME, SIZES = ('fontdata_vga.c', (9, 12, 19)) if '-vga' in sys.argv else ('fontdata.c', (13, 17, 28))
EXTRA = '♭♯▶◀▶▲▼■✔'        # gfx.h's FLAT to TICK
out = ['/* ' + NAME + ': made by tools/mkfont.py from DejaVu Sans Condensed Bold. Copyright (c) 2003 by Bitstream, Inc. All Rights',
       '   Reserved; DejaVu changes are in public domain. Its licence allows it in a program: apps/orchestra/FONT-LICENCE.txt */', '#include "gfx.h"']
for name, size in zip(('small', 'mid', 'big'), SIZES):
    f = ImageFont.truetype(sys.argv[1], size)
    plain = ImageFont.truetype(sys.argv[1].replace('-Bold', ''), size) if name == 'small' else f
    up, down = plain.getmetrics()
    glyphs, bits = [], []
    for ch in [chr(c) for c in range(32, 127)] + [' '] + list(EXTRA):
        x0, y0, x1, y1 = plain.getbbox(ch)
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        at = len(bits)
        if w and h:
            im = Image.new('L', (w, h), 0)
            ImageDraw.Draw(im).text((-x0, -y0), ch, 255, font=plain)
            v = [min(15, (p + 8) // 17) for p in im.tobytes()] + [0]
            bits += [v[i] | v[i + 1] << 4 for i in range(0, w * h, 2)]
        glyphs.append('{%d,%d,%d,%d,%d,%d}' % (round(plain.getlength(ch)), max(0, x0), y0, w, h, at))
    out.append('static const uint8_t bits_%s[] = {%s};' % (name, ','.join(map(str, bits))))
    out.append('static const glyph_t glyphs_%s[] = {%s};' % (name, ','.join(glyphs)))
    out.append('const font_t font_%s = {%d, %d, glyphs_%s, bits_%s};' % (name, up + down, up, name, name))
    print(name, up + down, 'high,', len(glyphs), 'glyphs,', len(bits), 'bytes')
lines = []
for l in out:                                       # (lines of a sensible length)
    while len(l) > 118:
        k = l.rfind(',', 0, 118) + 1
        if k <= 0:
            break
        lines.append(l[:k])
        l = l[k:]
    lines.append(l)
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', NAME), 'w', newline='\n').write('\n'.join(lines) + '\n')
