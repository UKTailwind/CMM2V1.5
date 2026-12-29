"""pclview.py FILE [FOLDER]: a PCL job taken apart strictly: only the commands that printer.app has reason to send are known, and each must be
where HP's PCL 5 manual allows it. Each page is drawn as the printer would, and as a PNG in FOLDER if that is given."""
import re, sys
import numpy as np


def pages(d):
    """facts, and [each page's dots: 1 black, the whole sheet]"""
    f, out, i = {'pjl': 0, 'sides': 0}, [], 0
    m = re.match(rb'\x1b%-12345X@PJL\r\n@PJL SET RESOLUTION=(\d+)\r\n@PJL ENTER LANGUAGE=PCL\r\n', d)
    if m:
        f['pjl'], i = int(m[1]), m.end()
    assert d[i:i + 2] == b'\x1bE', 'no reset first'
    i += 2
    sheet = seed = None                             # (sheet: this page's; seed: the printer's last row, None: raster mode is off)
    res, unit, y, method, x0, seen = 75, 300, None, 0, None, set()
    while True:
        if d[i:i + 1] == b'\f':
            assert seed is None, 'a page ended in raster mode'
            out.append(sheet if sheet is not None else blank(f))
            sheet = None
            i += 1
            continue
        if d[i:i + 2] == b'\x1bE':
            i += 2
            assert sheet is None, 'a reset in a page'
            assert d[i:] == (b'\x1b%-12345X' if f['pjl'] else b''), d[i:i + 20]
            f['dpi'] = res
            return f, out
        m = re.match(rb'\x1b([*&(])([a-z])((?:-?\d+[a-z])*-?\d*[A-Z])', d[i:i + 80])
        assert m, 'not a command at %d: %r' % (i, d[i:i + 20])
        i += m.end()
        parts = re.findall(rb'(-?\d*)([A-Za-z])', m[3])
        for k, (v, c) in enumerate(parts):
            c = (m[1] + m[2] + c.upper()).decode()
            v = int(v or 0)
            if c in ('&lA', '&lO', '&lS', '&lE', '&lL', '&uD'):
                assert not out and sheet is None and c not in seen, c + ' out of place'
                seen.add(c)
                if c == '&lA':
                    f['paper'] = {26: 'a4', 2: 'letter'}[v]
                elif c == '&lS':
                    f['sides'] = v
                    assert v in (0, 1, 2)
                elif c == '&uD':
                    unit = v
                else:
                    assert v == 0, (c, v)
            elif c == '*pX':
                assert v == 0
                x0 = 0
            elif c == '*pY':
                assert v == 0 and seed is None
                y = 0
            elif c == '*tR':
                assert v in (75, 100, 150, 200, 300, 600) and seed is None and (v <= 300 or f['pjl'] == 600)
                res = v
            elif c == '*rA':
                assert v == 1 and seed is None and y == 0 and x0 == 0 and {'&lA', '&lO', '&lS', '&lE', '&lL'} <= seen
                f['dpi'] = res
                sheet = blank(f)
                left = (71 if f['paper'] == 'a4' else 75) * res // 300
                width = sheet.shape[1] - 2 * left
                n = (width + 7) // 8
                seed = bytearray(n)
            elif c == '*rB':
                assert seed is not None
                seed = None
            elif c == '*bM':
                assert seed is not None and v in (2, 3)
                method = v
            elif c == '*bY':
                assert seed is not None and v > 0
                y += v
                seed = bytearray(n)
            elif c == '*bW':
                assert seed is not None and k == len(parts) - 1 and 0 <= v <= 32767
                q = d[i:i + v]
                assert len(q) == v
                i += v
                row, j = (bytearray(), 0) if method == 2 else (bytearray(seed), 0)
                if method == 2:
                    while j < v:
                        c1 = q[j]
                        assert c1 != 128
                        if c1 > 128:
                            row += bytes([q[j + 1]]) * (257 - c1)
                            j += 2
                        else:
                            assert j + 2 + c1 <= v
                            row += q[j + 1:j + 2 + c1]
                            j += 2 + c1
                    assert len(row) <= n, 'a row of %d bytes' % len(row)
                    row += bytes(n - len(row))
                else:
                    x = 0
                    while j < v:
                        c1, o = (q[j] >> 5) + 1, q[j] & 31
                        j += 1
                        if o == 31:
                            while True:
                                o += q[j]
                                j += 1
                                if q[j - 1] != 255:
                                    break
                        x += o
                        assert x + c1 <= n and j + c1 <= v
                        row[x:x + c1] = q[j:j + c1]
                        x += c1
                        j += c1
                seed = row
                a = np.unpackbits(np.frombuffer(bytes(row), np.uint8))
                assert not a[width:].any(), 'dots past the side'
                assert y < sheet.shape[0], 'a row past the end'
                sheet[y, left:left + width] = a[:width]
                y += 1
            else:
                raise AssertionError('command %s%d' % (c, v))


def blank(f):
    r = f['dpi']
    w, h = {'a4': (21000, 29700), 'letter': (21590, 27940)}[f['paper']]
    return np.zeros((h * r // 2540, w * r // 2540), np.uint8)


if __name__ == '__main__':
    f, p = pages(open(sys.argv[1], 'rb').read())
    print(f)
    for k, a in enumerate(p):
        e = f['dpi'] // 6
        y, x = np.where(a.any(1))[0], np.where(a.any(0))[0]
        print('page %d: %d black dots%s' % (k + 1, a.sum(), ', from %d,%d to %d,%d' % (x[0], y[0], x[-1], y[-1]) if len(y) else ''),
              '' if not len(y) or (y[0] >= e and x[0] >= e and y[-1] < a.shape[0] - e and x[-1] < a.shape[1] - e) else 'OUTSIDE WHAT A LASERJET CAN PRINT')
        if len(sys.argv) > 2:
            from PIL import Image
            Image.fromarray(255 - a * 255).save('%s/page%d.png' % (sys.argv[2], k + 1))
