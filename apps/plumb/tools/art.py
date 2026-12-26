"""art.py: Plumb's pictures, made here from nothing but arithmetic: the palette and its shading, the textures, the sky and the
plumb bob. GPL-2.0 (LICENSE)"""
import math, re, struct
import numpy as np

S = 96                                                  # a texture's side: a cell's
# each ramp's darkest, middle and lightest colour
RAMPS = {
    'stone': ((26, 24, 26), (128, 120, 112), (232, 226, 212)),
    'slate': ((16, 20, 34), (78, 96, 128), (186, 206, 228)),
    'cream': ((44, 34, 30), (190, 170, 140), (255, 246, 222)),
    'terra': ((38, 14, 12), (170, 84, 58), (248, 188, 150)),
    'teal':  ((6, 26, 30), (44, 128, 128), (164, 230, 216)),
    'ochre': ((40, 24, 8), (184, 134, 58), (252, 224, 152)),
    'plum':  ((26, 12, 32), (120, 72, 124), (222, 180, 218)),
    'sage':  ((16, 26, 14), (98, 130, 80), (206, 226, 172)),
    'brass': ((36, 20, 4), (196, 142, 44), (255, 238, 160)),
    'iron':  ((10, 11, 15), (70, 74, 86), (178, 184, 196)),
    'cork':  ((30, 40, 54), (140, 178, 206), (244, 252, 255)),
    'dusk':  ((14, 10, 34), (110, 60, 108), (250, 166, 120)),
    'paper': ((20, 18, 22), (150, 146, 142), (255, 252, 242)),
    'wood':  ((24, 13, 8), (122, 78, 44), (222, 174, 112)),
}
NAMES = list(RAMPS)
# those that shine in the dark, from 224
GLOW = [(120, 62, 14), (176, 98, 24), (222, 140, 44), (244, 178, 78), (252, 206, 120), (255, 228, 164), (255, 242, 206), (255, 252, 238),
        (120, 78, 12), (190, 130, 24), (238, 186, 60), (255, 228, 130),
        (110, 20, 14), (196, 44, 30), (246, 96, 66), (255, 186, 150),          # a: red
        (10, 44, 120), (26, 96, 206), (84, 160, 252), (182, 220, 255),         # b: blue
        (12, 86, 30), (32, 156, 56), (96, 220, 104), (196, 252, 186),          # c: green
        (72, 20, 110), (136, 52, 190), (190, 116, 246), (230, 198, 255),       # d: violet
        (90, 92, 130), (150, 152, 190), (206, 208, 236), (255, 255, 255)]
LETTERS = {'a': 236, 'b': 240, 'c': 244, 'd': 248}


def palette():
    p = np.zeros((256, 3))
    for r, n in enumerate(NAMES):
        lo, mid, hi = (np.array(c, float) for c in RAMPS[n])
        for i in range(16):
            t = i / 15
            p[r * 16 + i] = lo + (mid - lo) * (t / 0.55) if t < 0.55 else mid + (hi - mid) * ((t - 0.55) / 0.45)
    p[224:256] = GLOW
    p[0] = 0
    return np.clip(p.round(), 0, 255)


PAL = palette()


def lab(c):
    c = np.clip(np.asarray(c, float) / 255, 0, 1)
    c = np.where(c > 0.04045, ((c + 0.055) / 1.055) ** 2.4, c / 12.92)
    m = np.array([[0.4124, 0.3576, 0.1805], [0.2126, 0.7152, 0.0722], [0.0193, 0.1192, 0.9505]])
    x = c @ m.T / np.array([0.9505, 1.0, 1.089])
    f = np.where(x > 0.008856, np.cbrt(x), 7.787 * x + 16 / 116)
    return np.stack([116 * f[..., 1] - 16, 500 * (f[..., 0] - f[..., 1]), 200 * (f[..., 1] - f[..., 2])], -1)


LAB = lab(PAL)


def colormap():
    """64 rows, the brightest first: each colour in that light. The dark is bluer and the bright is warmer"""
    out = np.zeros((64, 256), np.uint8)
    ramp = np.arange(224) // 16
    other = (ramp[:, None] != ramp[None, :]) * 5.0       # (its own ramp if that is nearly as good: no speckle)
    for r in range(64):
        f = (63 - r) / 63
        g = f * 1.62
        s = min(1.0, g / 0.75)
        s = s * s * (3 - 2 * s)
        tint = np.array([0.80, 0.90, 1.22]) * (1 - s) + np.array([1.03, 1.0, 0.95]) * s
        c = PAL[:224] * (0.035 + g) * tint
        c = np.where(c > 200, 200 + 55 * (1 - np.exp(-(c - 200) / 55)), c)
        l = lab(c)
        d = np.sqrt(((l[:, None] - LAB[None, :224]) ** 2).sum(-1)) + other
        d[:, 0] = 1e9                                    # (0 is the sky's hole, and black)
        out[r, :224] = d.argmin(1)
        out[r, 224:] = np.arange(224, 256)
    out[:, 0] = 0
    return out


# ---- textures, as heights and shades from 0 to 1 on a square that meets itself ----
def noise(seed, cells, size=S):
    g = np.random.default_rng(seed).random((cells, cells))
    x = np.arange(size) * cells / size
    i = x.astype(int)
    f = x - i
    f = f * f * (3 - 2 * f)
    a = g[i % cells][:, i % cells] * (1 - f)[None, :] + g[i % cells][:, (i + 1) % cells] * f[None, :]
    b = g[(i + 1) % cells][:, i % cells] * (1 - f)[None, :] + g[(i + 1) % cells][:, (i + 1) % cells] * f[None, :]
    return a * (1 - f)[:, None] + b * f[:, None]


def rough(seed, size=S):
    return noise(seed, 6, size) * 0.4 + noise(seed + 1, 12, size) * 0.3 + noise(seed + 2, 24, size) * 0.2 + noise(seed + 3, 48, size) * 0.1


def carve(h, shade, strength=1.6):
    """light from the top left on the heights h"""
    dx = np.roll(h, 1, 1) - np.roll(h, -1, 1)
    dy = np.roll(h, 1, 0) - np.roll(h, -1, 0)
    return np.clip(shade - (dx + dy) * strength * 0.25, 0, 1)


def blocks(seed, w, h, shift, gap=1.6, bevel=3.0):
    """courses of blocks: their heights, and a shade for each"""
    y, x = np.mgrid[0:S, 0:S] + 0.5
    row = (y // h).astype(int)
    xs = (x + row * shift) % S
    col = (xs // w).astype(int)
    rnd = np.random.default_rng(seed).random((64, 64))
    ex = np.minimum(xs % w, w - xs % w)
    ey = np.minimum(y % h, h - y % h)
    e = np.minimum(ex, ey)
    return np.clip((e - gap) / bevel, 0, 1), rnd[row, col]


def toramp(shade, name, lo=2, hi=13):
    return (NAMES.index(name) * 16 + np.clip((lo + shade * (hi - lo)).round(), 1, 15)).astype(np.uint8)


def shape(letter, x, y, r):
    """a pad's sign, about 0, 0: how far inside it a point is"""
    if letter == 'a':
        return r - np.hypot(x, y)
    if letter == 'b':
        return np.minimum(r * 0.62 - y, (y + r * 1.15) * 0.5 - np.abs(x) * 0.87)
    if letter == 'c':
        return r * 0.86 - np.maximum(np.abs(x), np.abs(y))
    return (r * 1.15 - np.abs(x) - np.abs(y)) * 0.75


def ring(d, w):
    return np.abs(d) < w


XX, YY = np.meshgrid(np.arange(S) + 0.5 - S / 2, np.arange(S) + 0.5 - S / 2)
EDGE = np.minimum(S / 2 - np.abs(XX), S / 2 - np.abs(YY))


def wall(seed, name, w, h, shift, lo, hi, wobble=0.35):
    e, tone = blocks(seed, w, h, shift)
    n = rough(seed + 10)
    return toramp(carve(e * 0.8 + n * wobble, 0.10 + 0.5 * e + (tone - 0.5) * 0.16 + (n - 0.5) * 0.5), name, lo, hi)


def dressed(seed, name, lo, hi):
    """one whole block with a sunk border: what stands inside the room"""
    n = rough(seed + 20)
    e = np.clip((EDGE - 1) / 3, 0, 1)
    sunk = np.clip(np.abs(EDGE - 12) / 2.2, 0, 1)
    return toramp(carve(e * 0.9 * (0.55 + 0.45 * sunk) + n * 0.25, 0.14 + 0.42 * e * (0.7 + 0.3 * sunk) + (n - 0.5) * 0.45), name, lo, hi)


def brass():
    r = np.hypot(XX, YY)
    n = rough(77)
    h = np.clip((EDGE - 8) / 3, 0, 1) - 0.6 * np.clip(1 - np.abs(EDGE - 15) / 1.6, 0, 1)
    h = h + 0.5 * np.clip((30 - r) / 2, 0, 1) - 0.5 * np.clip((25 - r) / 2, 0, 1)
    brushed = noise(78, 48)[:, :1] * 0.10 + n * 0.14
    t = toramp(carve(h, 0.45 + brushed + (np.abs(XX + YY) % 48 < 24) * 0.02, 2.2), 'brass', 2, 14)
    # a hand's-breadth sign: a bob over a line, four ways round, that shines
    for ax, ay in ((XX, YY), (YY, XX)):
        for s in (1, -1):
            tip = (np.abs(ax) < np.clip((22 - ay * s) * 0.42, 0, 5)) & (ay * s > 6) & (ay * s < 22)
            t[tip] = 226 + 8
            t[(np.abs(ax) < 0.9) & (ay * s >= 0) & (ay * s < 7)] = 233
    t[ring(r - 27.5, 1.2)] = 234
    t[ring(r - 27.5, 0.6)] = 235
    for sx in (1, -1):
        for sy in (1, -1):
            rivet = np.hypot(XX - sx * 33, YY - sy * 33)
            t[rivet < 3] = toramp(np.clip(0.75 - (XX + YY - 33 * (sx + sy)) * 0.09, 0, 1), 'brass', 3, 15)[rivet < 3]
    return t


def pad(letter, lit):
    base = LETTERS[letter]
    n = rough(90)
    d = shape(letter, XX, YY + (2 if letter == 'b' else 0), 21)
    h = np.clip((EDGE - 14) / 3, 0, 1) - 0.7 * np.clip((d + 4) / 2, 0, 1)
    t = toramp(carve(h, 0.42 + (n - 0.5) * 0.4, 2.0), 'iron', 3, 14)
    t[d > 0] = base + (2 if lit else 0)
    t[(d > 0) & (d < 2.5)] = base + (3 if lit else 1)
    if lit:
        t[(d > 7)] = base + 3
        t[(d > -6) & (d < -4.4)] = base + 2
    return t


def gate(letter, lit):
    base = LETTERS[letter]
    n = rough(95)
    bars = np.minimum(np.abs((XX + 48) % 24 - 12), np.abs((YY + 48) % 24 - 12))
    solid = (np.abs((XX + 48) % 24 - 12) < 4.5) | (np.abs((YY + 48) % 24 - 12) < 4.5) | (EDGE < 7)
    h = np.where(solid, np.clip((5 - bars) / 2.5, 0.3, 1), 0) + (EDGE < 7) * 0.4
    t = toramp(np.where(solid, carve(h, 0.45 + (n - 0.5) * 0.3, 1.8), 0.03), 'iron', 1, 14)
    d = shape(letter, XX, YY + (2 if letter == 'b' else 0), 17)
    plate = np.hypot(XX, YY) < 27
    t[plate] = toramp(carve(np.clip((27 - np.hypot(XX, YY)) / 3, 0, 1), 0.3 + (n - 0.5) * 0.3, 2), 'iron', 2, 12)[plate]
    t[d > 0] = base + (2 if lit else 1)
    t[(d > 0) & (d < 2)] = base + (3 if lit else 2)
    return t


def stone():
    n = rough(40)
    e = np.clip((EDGE - 1.5) / 5, 0, 1)
    r = np.hypot(XX, YY)
    groove = np.clip(1 - np.abs(EDGE - 14) / 1.8, 0, 1) + np.clip(1 - np.abs(r - 18) / 1.8, 0, 1)
    chips = np.clip((noise(41, 24) - 0.78) * 5, 0, 1)
    return toramp(carve(e - groove * 0.7 - chips * 0.4 + n * 0.3, 0.22 + 0.34 * e + (n - 0.5) * 0.55 - groove * 0.14, 1.9), 'stone', 2, 14)


def cork():
    """a pale crate tied with cord, a feather-light thing: it falls up"""
    n = rough(50)
    planks = np.abs((YY + 48) % 19.2 - 9.6)
    e = np.clip((EDGE - 1.5) / 4, 0, 1)
    h = np.clip((9 - planks) / 1.5, 0, 1) * 0.6 + e * 0.5
    t = toramp(carve(h + n * 0.2, 0.38 + 0.24 * e + (n - 0.5) * 0.4, 1.7), 'cork', 3, 15)
    frame = EDGE < 11
    t[frame] = toramp(carve(np.clip((11 - EDGE) / 2, 0, 1) * np.clip(EDGE / 2.5, 0, 1) + n * 0.2, 0.62 + (n - 0.5) * 0.3, 1.8), 'cork', 3, 15)[frame]
    r, a = np.hypot(XX, YY), np.arctan2(YY, XX)
    star = r < 13 + 9 * np.abs(np.cos(a * 4)) ** 3
    t[star] = toramp(np.clip(0.95 - r / 60, 0, 1), 'paper', 4, 15)[star]
    t[(r < 5)] = toramp(np.full((S, S), 0.45), 'cork', 3, 15)[r < 5]
    return t


def lamp():
    r = np.maximum(np.abs(XX), np.abs(YY))
    t = np.full((S, S), 224 + 6, np.uint8)
    t[r > 14] = 224 + 5
    t[r > 18] = 224 + 4
    t[r > 21] = 224 + 3
    t[(np.abs(XX) < 1.2) | (np.abs(YY) < 1.2)] = 224 + 2
    t[r < 9] = 224 + 7
    return t


def glow():
    n = rough(60)
    v = np.clip(0.75 + (n - 0.5) * 1.1, 0, 1)
    dots = (np.arange(S)[:, None] * 5 + np.arange(S)[None, :] * 3) % 4 / 4 - 0.4
    return (224 + np.clip((3.6 + v * 3.6 + dots).round(), 3, 7)).astype(np.uint8)


def sky():
    """the right half: dusk, with stars; the left half: cloud with holes (0) through which it is seen"""
    size = 128
    y, x = np.mgrid[0:size, 0:size]
    rng = np.random.default_rng(5)
    def big(seed):
        return (noise(seed, 4, size) * 0.5 + noise(seed + 1, 8, size) * 0.3 + noise(seed + 2, 16, size) * 0.2)
    dith = ((x * 5 + y * 3) % 8) / 8 - 0.45
    back = (NAMES.index('dusk') * 16 + np.clip((1.0 + big(70) * 7.0 + dith).round(), 0, 15)).astype(np.uint8)
    for i in range(120):
        a, b = rng.integers(0, size, 2)
        back[a, b] = 252 + rng.integers(0, 4)
    c = big(80)
    cloud = np.where(c > 0.52, NAMES.index('dusk') * 16 + np.clip((4 + (c - 0.52) * 38 + dith).round(), 0, 14), 0).astype(np.uint8)
    return np.concatenate([cloud, back], 1)


def textures():
    t = {
        # by the way each faces, so a wall is always known by its colour, whichever way is down
        'w0': wall(100, 'terra', 48, 24, 24, 2, 13), 'p0': dressed(101, 'terra', 3, 14),
        'w1': wall(110, 'teal', 48, 24, 24, 2, 13), 'p1': dressed(111, 'teal', 3, 14),
        'w2': wall(120, 'ochre', 32, 32, 16, 2, 13), 'p2': dressed(121, 'ochre', 3, 14),
        'w3': wall(130, 'plum', 32, 32, 16, 2, 13), 'p3': dressed(131, 'plum', 3, 14),
        'w4': wall(140, 'slate', 48, 48, 0, 2, 13, 0.2), 'p4': dressed(141, 'slate', 3, 14),
        'w5': wall(150, 'cream', 96, 16, 48, 3, 13, 0.25), 'p5': dressed(151, 'cream', 3, 13),
        'brass': brass(), 'brassedge': toramp(0.5 + (rough(79) - 0.5) * 0.4, 'brass', 2, 13),
        'lamp': lamp(), 'glow': glow(), 'stone': stone(), 'cork': cork(),
        'frame': toramp(np.clip(0.62 + (rough(61) - 0.5) * 0.5, 0, 1), 'paper', 3, 15),
        'iron': toramp(np.clip(0.55 + (rough(62) - 0.5) * 0.7, 0, 1), 'iron', 2, 14),
        'letter': toramp(np.clip(0.5 + (rough(63) - 0.5) * 0.5, 0, 1), 'stone', 3, 14),
        'lettertop': toramp(np.clip(0.6 + (rough(64) - 0.5) * 0.5, 0, 1), 'brass', 3, 14),
        'grass': toramp(np.clip(0.5 + (rough(65) - 0.5) * 0.9, 0, 1), 'sage', 2, 14),
        'sky1': sky(),
    }
    for l in 'abcd':
        t['+0pad' + l], t['+apad' + l] = pad(l, 0), pad(l, 1)
        t['+0gate' + l], t['+agate' + l] = gate(l, 0), gate(l, 1)
    return t


def nearest(rgb, last=224):
    l = lab(rgb)
    d = ((l[..., None, :] - LAB[None, None, 1:last]) ** 2).sum(-1)
    return (d.argmin(-1) + 1).astype(np.uint8)


def mips(t, name):
    out, cur = [t], t
    for m in range(1, 4):
        if name.startswith('sky'):
            cur = cur[::2, ::2]
        else:
            a = np.stack([cur[0::2, 0::2], cur[1::2, 0::2], cur[0::2, 1::2], cur[1::2, 1::2]])
            shine = (a >= 224).sum(0) >= 2
            cur2 = nearest(PAL[a].mean(0))
            cur = np.where(shine, a.max(0), cur2).astype(np.uint8)
        out.append(cur)
    return b''.join(x.tobytes() for x in out)


def write_textures(path):
    ts = textures()
    with open(path, 'wb') as f:
        f.write(struct.pack('<I', len(ts)))
        for n, t in ts.items():
            f.write(struct.pack('<16sII', n.encode(), t.shape[1], t.shape[0]) + mips(t, n))
    return ts


# ---- the plumb bob: turned about its string, which it hangs from at 0 ----
def bob(anorms):
    text = open(anorms).read()
    normals = np.array([[float(v) for v in m] for m in re.findall(r'\{\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?\s*\}', text)])
    assert len(normals) == 162
    n = 10
    # height, radius, and the skin's row for each ring: string, cap, body, tip
    prof = [(0, 0.10, 2), (-13, 0.10, 6), (-13.0, 0.55, 10), (-13.8, 0.75, 13), (-14.0, 0.42, 16), (-14.6, 0.42, 18), (-15.0, 1.35, 22),
            (-15.9, 1.75, 28), (-17.2, 1.62, 36), (-18.8, 1.0, 44), (-19.6, 0.55, 50), (-19.7, 0.5, 52), (-21.2, 0.02, 62)]
    verts, sts, norm, tris = [], [], [], []
    for i, (z, r, t) in enumerate(prof):
        z0, r0 = prof[max(0, i - 1)][:2]
        z1, r1 = prof[min(len(prof) - 1, i + 1)][:2]
        slope = math.atan2(r0 - r1, z0 - z1 or 1e-6)      # how far the side leans up
        for k in range(n + 1):
            a = 2 * math.pi * k / n
            verts.append((r * math.cos(a), r * math.sin(a), z))
            norm.append((math.cos(a) * math.cos(slope), math.sin(a) * math.cos(slope), -math.sin(slope)))
            sts.append((k * 60 // n + 1, t))
    for i in range(len(prof) - 1):
        for k in range(n):
            a, b = i * (n + 1) + k, (i + 1) * (n + 1) + k
            tris += [(a, b, a + 1), (a + 1, b, b + 1)]
    v = np.array(verts)
    lo, hi = v.min(0), v.max(0)
    sc = (hi - lo) / 255
    q = ((v - lo) / sc).round().astype(int)
    sw, sh = 64, 64
    y, x = np.mgrid[0:sh, 0:sw]
    n1 = rough(200)[:sh, :sw]
    skin = toramp(np.clip(0.62 + (n1 - 0.5) * 0.4, 0, 1), 'brass', 3, 15)
    skin[:9] = toramp(np.clip(0.75 + 0.2 * (((x + y) % 4) < 2), 0, 1), 'paper', 3, 14)[:9]
    skin[26:30] = toramp(np.full((sh, sw), 0.25), 'brass', 3, 15)[26:30]
    skin[51:] = toramp(np.clip(0.7 + (n1 - 0.5) * 0.4, 0, 1), 'iron', 3, 15)[51:]
    out = struct.pack('<4si3f3ff3f8if', b'IDPO', 6, *sc, *lo, float(np.abs(v).max()), 0, 0, 0, 1, sw, sh, len(verts), len(tris), 1, 0, 0, 1.0)
    out += struct.pack('<i', 0) + skin.tobytes()
    for s, t in sts:
        out += struct.pack('<3i', 0, s, t)
    for t in tris:
        out += struct.pack('<4i', 1, *t)
    out += struct.pack('<i', 0) + bytes((0, 0, 0, 0, 255, 255, 255, 0)) + b'hang'.ljust(16, b'\0')
    for p, m in zip(q, norm):
        out += bytes([*p, int((normals @ np.array(m)).argmax())])
    return out


if __name__ == '__main__':                              # a sheet of them all, to look at
    import sys
    from PIL import Image
    ts = textures()
    sheet = np.zeros((100 * 5, 100 * 8, 3), np.uint8)
    for i, (n, t) in enumerate(ts.items()):
        if i >= 40: break
        y, x = i // 8 * 100, i % 8 * 100
        sheet[y:y + 96, x:x + 96] = PAL[t[:96, :96]]
    cm = colormap()
    Image.fromarray(sheet).resize((1600, 1000), 0).save(sys.argv[1])
    Image.fromarray(PAL[cm].astype(np.uint8)).resize((1024, 512), 0).save(sys.argv[2])
