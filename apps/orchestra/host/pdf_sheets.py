"""pdf_sheets.py PDF OUT [PAGES]: its pages, eight to a sheet (OUT_0.png...), to be looked over."""
import sys
import fitz
from PIL import Image
d = fitz.open(sys.argv[1])
per = int(sys.argv[3]) if len(sys.argv) > 3 else 8
for k in range(0, len(d), per):
    ims = []
    for p in range(k, min(k + per, len(d))):
        x = d[p].get_pixmap(dpi=88)
        ims.append(Image.frombytes('RGB', (x.width, x.height), x.samples))
    w, h = ims[0].size
    o = Image.new('RGB', (w * (per // 2), h * 2), (120, 120, 120))
    for i, im in enumerate(ims):
        o.paste(im, (i % (per // 2) * w, i // (per // 2) * h))
    o.save('%s_%d.png' % (sys.argv[2], k // per))
print(len(d), 'pages')
