"""rasview.py FILE [FOLDER]: an AirPrint job's file (.urf or .pwg) taken apart strictly: each page's sizes said, and the page as a PNG in
FOLDER, as a person would see it (backs turned round again). Exits with 1 if anything is not as the format has it."""
import struct, sys, os


def pages(d):
    """[(facts, rows of the page as bytes)]"""
    out = []
    urf = d[:8] == b'UNIRAST\0'
    if urf:
        count, = struct.unpack('>I', d[8:12])
        i = 12
    else:
        assert d[:4] == b'RaS2', 'neither URF nor PWG raster: %r' % d[:8]
        i = 4
    while i < len(d):
        f = {'format': 'urf' if urf else 'pwg'}
        if urf:
            h = d[i:i + 32]
            assert len(h) == 32
            bits, space, duplex, quality, f['media'], f['slot'] = h[:6]
            f['width'], f['height'], f['dpi'] = struct.unpack('>III', h[12:24])
            assert (bits, space) in ((8, 0), (24, 1)) and duplex in (1, 2, 3) and quality in (3, 4, 5) and h[6:12] == bytes(6) and h[24:] == bytes(8), h.hex()
            f['sides'] = {1: 'one', 2: 'short', 3: 'long'}[duplex]
            i += 32
        else:
            h = d[i:i + 1796]
            assert len(h) == 1796 and h[:10] == b'PwgRaster\0'
            g = lambda o: struct.unpack('>i', h[o:o + 4])[0]
            f['width'], f['height'], bits, f['dpi'] = g(372), g(376), g(388), g(276)
            assert g(280) == f['dpi'] and g(384) == 8 and g(392) == f['width'] * bits // 8 and g(396) == 0 and g(400) == {8: 18, 24: 19}[bits] and g(420) == bits // 8
            assert abs(g(352) * f['dpi'] / 72 - f['width']) < f['dpi'] / 72 and abs(g(356) * f['dpi'] / 72 - f['height']) < f['dpi'] / 72
            assert g(272) in (0, 1) and g(368) in (0, 1)
            f['sides'] = ('short' if g(368) else 'long') if g(272) else 'one'
            f['cross'], f['feed'], count, f['name'] = g(456), g(460), g(452), h[1732:].rstrip(b'\0').decode()
            used = [(0, 10), (272, 284), (340, 344), (352, 360), (368, 380), (384, 396), (400, 404), (420, 424), (452, 464), (484, 488), (1732, 1796)]
            for a, b in zip([0] + [y for x, y in used], [x for x, y in used] + [1796]):
                assert h[a:b] == bytes(b - a), 'something at %d to %d' % (a, b)
            i += 1796
        n, W = bits // 8, f['width'] * bits // 8
        f['colour'], rows = n == 3, []
        while len(rows) < f['height']:
            again = d[i] + 1
            i += 1
            r = []
            size = 0
            while size < W:
                c = d[i]
                i += 1
                assert c != 128, 'a code of 128'
                if c < 128:
                    r.append(d[i:i + n] * (c + 1))
                    i += n
                else:
                    r.append(d[i:i + (257 - c) * n])
                    i += (257 - c) * n
                size += len(r[-1])
            assert size == W, 'a row of %d bytes, not %d' % (size, W)
            rows += [b''.join(r)] * again
        assert len(rows) == f['height'], 'too many rows'
        out.append((f, rows))
    assert i == len(d) and count == len(out), '%d pages, said to be %d' % (len(out), count)
    return out


def upright(k, f, rows, back):
    """page k (from 0) as it is seen when the printer (back: 1 to 4) has turned the paper"""
    if k % 2 == 0 or f['sides'] == 'one':
        return rows
    long = f['sides'] == 'long'
    feed = -1 if (back in (2, 3) and long) or (back == 4 and not long) else 1
    cross = -1 if (back == 3 and long) or (back in (2, 4) and not long) else 1
    if f['format'] == 'pwg':
        assert (f['cross'], f['feed']) == (cross, feed), (f['cross'], f['feed'])
    if feed < 0:
        rows = rows[::-1]
    if cross < 0:
        n = 3 if f['colour'] else 1
        m = {}
        for r in rows:
            if r not in m:
                m[r] = b''.join(r[x:x + n] for x in range(len(r) - n, -1, -n)) if n == 3 else r[::-1]
        rows = [m[r] for r in rows]
    return rows


if __name__ == '__main__':
    p = pages(open(sys.argv[1], 'rb').read())
    for k, (f, rows) in enumerate(p):
        print('page %d:' % (k + 1), ', '.join('%s %s' % x for x in f.items()))
        if len(sys.argv) > 2:
            from PIL import Image
            back = int(sys.argv[3]) if len(sys.argv) > 3 else 1
            Image.frombytes('RGB' if f['colour'] else 'L', (f['width'], f['height']), b''.join(upright(k, f, rows, back))).save(
                os.path.join(sys.argv[2], 'page%d.png' % (k + 1)))
