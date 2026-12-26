"""make.py [data] [pc] [test] [cmm2]: builds Plumb, a puzzle game on Quake's renderer (README.md).

    python apps/plumb/make.py data     out/pak0.pak: the rooms compiled and lit, the pictures and sounds made (needs Visual C++)
    python apps/plumb/make.py pc       out/pc/plumb.exe, to try it in a window (run from out)
    python apps/plumb/make.py test     the bot plays every room on the PC
    python apps/plumb/make.py cmm2     out/plumb.app, for a Generation 2 or 3
With no words, all of them. On the board: plumb.app and pak0.pak in A:/plumb, then CHDIR "A:/plumb": RUN "plumb.app"
The engine is quakegeneric's, as apps/quake/make.py fetches it; the few changes Plumb needs are below, made on copies.
"""
import concurrent.futures, glob, os, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
QUAKE = os.path.join(REPO, 'apps', 'quake')
OUT = os.path.join(HERE, 'out')
ENGINE = os.path.join(OUT, 'engine')
FILES = '''r_aclip r_alias r_bsp r_draw r_edge r_efrag r_light r_main r_misc r_part r_sky r_sprite r_surf r_vars d_edge d_fill d_init
d_modech d_part d_polyse d_scan d_sky d_sprite d_surf d_vars d_zpoint nonintel model mathlib zone common crc'''.split()
SOUND = 'snd_dma snd_mem snd_mix'.split()
CHANGES = {                                             # file: [what was, what is, how many times]
    'r_misc.c': [('AngleVectors (r_refdef.viewangles, vpn, vright, vup);', '{ extern void PL_View (vec3_t, vec3_t, vec3_t); PL_View (vpn, vright, vup); }', 1)],
    'r_alias.c': [('AngleVectors (angles, alias_forward, alias_right, alias_up);', '{ extern void PL_EntAxes (vec3_t, vec3_t, vec3_t); PL_EntAxes (alias_forward, alias_right, alias_up); }', 1)],
    'r_main.c': [('j = R_LightPoint (currententity->origin);', '{ extern int PL_LightAt (vec3_t); j = PL_LightAt (currententity->origin); }', 2),
                 ('float		lightvec[3] = {-1, 0, 0};', 'extern vec3_t pl_lightvec; float *lightvec = pl_lightvec;', 2),
                 ('if (clmodel->firstmodelsurface != 0)', 'if (0)', 1)],   # (the lights are the room's: what moves has its own)
    'r_light.c': [('d_lightstylevalue[j] = 256;', '{ extern int pl_style[]; d_lightstylevalue[j] = pl_style[j]; }', 1)],
    'r_part.c': [('		case pt_slowgrav:\n			p->vel[2] -= grav;', '		case pt_slowgrav:\n			{ extern vec3_t pl_down; VectorMA (p->vel, grav, pl_down, p->vel); }', 1)],
    # a wall that a light or a shadow falls on is drawn again only when what falls on it changes, not every frame
    'd_surf.c': [('	if (cache && !cache->dlight && surface->dlightframe != r_framecount\n', '	int sig = pl_lightsig (surface);\n	if (cache && cache->dlight == sig\n', 1),
                 ('	if (surface->dlightframe == r_framecount)\n		cache->dlight = 1;\n	else\n		cache->dlight = 0;', '	cache->dlight = sig;', 1),
                 ('surfcache_t *D_CacheSurface (msurface_t *surface, int miplevel)\n', 'extern int pl_lightsig (msurface_t *s);\nsurfcache_t *D_CacheSurface (msurface_t *surface, int miplevel)\n', 1)],
    # the sky's dome is over the side that is open, not always overhead
    'd_sky.c': [('	end[2] *= 3;', '	{ extern int pl_sky; temp = end[pl_sky]; end[pl_sky] = end[2]; end[2] = temp * 3; }', 1)],
    # a light whose key is -1 takes light away: the shadow under a block
    'r_surf.c': [('					blocklights[t*smax + s] += (rad - dist)*256;', '''				{
					int add = (rad - dist)*256;
					if (cl_dlights[lnum].key >= 0)
						blocklights[t*smax + s] += add;
					else
						blocklights[t*smax + s] -= (add > (int)blocklights[t*smax + s]) ? blocklights[t*smax + s] : (unsigned)add;
				}''', 1)],
}


def run(cmd, **k):
    r = subprocess.run(cmd, **k)
    if r.returncode:
        sys.exit('failed: ' + ' '.join(str(c) for c in cmd)[:300])


def newer(out, *ins):
    return os.path.exists(out) and all(os.path.getmtime(i) <= os.path.getmtime(out) for i in ins)


def engine():
    """the engine's files, changed, in out/engine; where its headers are"""
    src = os.path.join(QUAKE, 'quakegeneric', 'source')
    if not os.path.exists(os.path.join(src, 'r_main.c')) or not os.path.exists(os.path.join(QUAKE, 'id', 'snd_dma.c')):
        run([sys.executable, os.path.join(QUAKE, 'make.py')])
    os.makedirs(ENGINE, exist_ok=True)
    out = []
    for n in FILES + SOUND:
        f = n + '.c'
        s = open(os.path.join(QUAKE, 'id', f) if n in SOUND else os.path.join(src, f), encoding='latin-1', newline='').read().replace('\r\n', '\n')
        s = s.replace('#ifdef _WIN32', '#ifdef WINQUAKE')       # (its own Windows code: main_pc.c has what is needed)
        for was, now, times in CHANGES.get(f, []):
            if s.count(was) != times:
                sys.exit('%s has "%s" %d times, not %d' % (f, was[:50], s.count(was), times))
            s = s.replace(was, now)
        p = os.path.join(ENGINE, f)
        if not os.path.exists(p) or open(p, encoding='latin-1', newline='').read() != s:
            open(p, 'w', encoding='latin-1', newline='').write(s)
        out.append(p)
    return out, src


def msvc(exe, srcs, flags, arch, incs=()):
    """a program for this PC, by Visual C++"""
    if newer(exe, __file__, *srcs, *glob.glob(os.path.join(HERE, 'src', '*.h')), *glob.glob(os.path.join(HERE, 'tools', '*.h'))):
        return exe
    where = os.path.join(os.environ.get('ProgramFiles(x86)', ''), 'Microsoft Visual Studio', 'Installer', 'vswhere.exe')
    if not os.path.exists(where):
        sys.exit('no Visual C++ on this PC')
    vs = subprocess.run([where, '-latest', '-products', '*', '-property', 'installationPath'], capture_output=True, text=True).stdout.strip()
    obj = exe + '.obj.d'
    os.makedirs(obj, exist_ok=True)
    rsp = os.path.join(obj, 'files.rsp')
    with open(rsp, 'w') as f:
        f.write('\n'.join(['/nologo /O2 /MP /D_CRT_SECURE_NO_WARNINGS'] + flags + ['/I"%s"' % i for i in incs] + ['/Fd"%s.pdb"' % exe[:-4], '/Fe:"%s"' % exe, '/Fo:"%s\\\\"' % obj] + ['"%s"' % s for s in srcs]))
    bat = os.path.join(obj, 'cl.bat')
    with open(bat, 'w') as f:
        f.write('@call "%s\\VC\\Auxiliary\\Build\\%s.bat" >nul\n@cl @"%s"\n' % (vs, arch, rsp))
    r = subprocess.run([bat], capture_output=True, text=True)
    said = '\n'.join(l for l in r.stdout.splitlines() if 'error' in l or 'warning' in l and '\\src\\' in l or 'unresolved' in l)
    if said or r.returncode:
        print(said or r.stdout + r.stderr)
    if r.returncode:
        sys.exit('failed: ' + os.path.basename(exe))
    return exe


def tool(name):
    srcs = [os.path.join(HERE, 'tools', name + '.cpp'), os.path.join(HERE, 'src', 'rules.c')]
    os.makedirs(os.path.join(OUT, 'pc'), exist_ok=True)
    return msvc(os.path.join(OUT, 'pc', name + '.exe'), srcs, ['/EHsc /std:c++17 /wd4996'], 'vcvars64')


def rooms():
    """levels/*.txt in order: 01_name.txt is maps/r01"""
    return sorted(f for f in glob.glob(os.path.join(HERE, 'levels', '[0-9]*.txt')))


def font():
    rows = open(os.path.join(HERE, 'tools', 'font.txt')).read().split('\n')
    glyphs = bytearray(95 * 8)
    for l in rows:
        if len(l) > 2 and l[1] == ' ':
            glyphs[(ord(l[0]) - 32) * 8:(ord(l[0]) - 32) * 8 + 8] = bytes(int(x, 16) for x in l[2:].split()).ljust(8, b'\0')
    return bytes(glyphs)


def data():
    sys.path.insert(0, os.path.join(HERE, 'tools'))
    import numpy as np
    import art, sounds
    maps = os.path.join(OUT, 'maps')
    os.makedirs(maps, exist_ok=True)
    tex = os.path.join(OUT, 'textures.bin')
    if not newer(tex, art.__file__):
        art.write_textures(tex)
    mapc = tool('mapc')
    jobs = [(os.path.join(HERE, 'levels', 'title.txt'), 'title')] + [(f, 'r%02d' % (i + 1)) for i, f in enumerate(rooms())]

    def one(j):
        o = [os.path.join(maps, j[1] + e) for e in ('.bsp', '.lvl')]
        if all(newer(x, j[0], tex, mapc) for x in o):
            return ''
        r = subprocess.run([mapc, tex, j[0]] + o, capture_output=True, text=True)
        if r.returncode:
            for x in o:
                if os.path.exists(x): os.remove(x)
            return 'FAILED ' + r.stdout + r.stderr
        return r.stdout
    with concurrent.futures.ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as ex:
        said = list(ex.map(one, jobs))
    print(''.join(said), end='')
    if any(s.startswith('FAILED') for s in said):
        sys.exit('data: failed')
    snd = os.path.join(OUT, 'sound.pkl')
    import pickle
    if newer(snd, sounds.__file__):
        wavs = pickle.load(open(snd, 'rb'))
    else:
        wavs = sounds.sounds()
        pickle.dump(wavs, open(snd, 'wb'))
    white = bytearray()
    for i in range(1, 9):                               # the picture going white
        f = i / 8
        c = art.PAL * (1 - f) + np.array([255, 250, 236]) * f
        white += (((art.lab(c)[:, None] - art.LAB[None]) ** 2).sum(-1)).argmin(1).astype(np.uint8).tobytes()
    files = {'gfx/palette.lmp': art.PAL.astype(np.uint8).tobytes(), 'gfx/colormap.lmp': art.colormap().tobytes(), 'gfx/font.lmp': font(), 'gfx/white.lmp': bytes(white),
             'progs/bob.mdl': art.bob(os.path.join(QUAKE, 'quakegeneric', 'source', 'anorms.h')),
             'maps/list.txt': ''.join('%s %d\n' % (j[1], struct.unpack_from('<h', open(os.path.join(maps, j[1] + '.lvl'), 'rb').read(), PAR)[0]) for j in jobs[1:]).encode()}
    for _, n in jobs:
        for e in ('.bsp', '.lvl'):
            files['maps/' + n + e] = open(os.path.join(maps, n + e), 'rb').read()
    for n, w in wavs.items():
        files['sound/%s.wav' % n] = w
    body, table = b'', b''
    for n, d in files.items():                          # Quake's own kind of file
        table += struct.pack('<56sii', n.encode(), 12 + len(body), len(d))
        body += d + bytes(-len(d) % 4)
    with open(os.path.join(OUT, 'pak0.pak'), 'wb') as f:
        f.write(struct.pack('<4sii', b'PACK', 12 + len(body), len(table)) + body + table)
    print('pak0.pak: %d rooms, %d KB' % (len(jobs) - 1, (12 + len(body) + len(table)) // 1024))


# where par is in a .lvl: after the magic, the title and the text comes the room (its last array, slide, is 512 bytes), then par
PAR = 4 + 32 + 160 + 4 + 4 + 4 + 8 + 16 + 512 + 6 * 512 + 512
OWN = ['rules.c', 'game.c', 'engine.c']


def pc():
    eng, inc = engine()
    os.makedirs(os.path.join(OUT, 'pc'), exist_ok=True)
    return msvc(os.path.join(OUT, 'pc', 'plumb.exe'), [os.path.join(HERE, 'src', f) for f in OWN + ['main_pc.c']] + eng,
                ['/w /Zi /fp:fast /DWIN32 /F4000000', '/std:c11'], 'vcvarsamd64_x86', [inc, os.path.join(HERE, 'src'), os.path.join(QUAKE, 'id')])


def test():
    """every room by the bot, several at a time, at three frame rates; and a monkey in each, who must never be where the rules say
    nobody can be"""
    exe = pc()
    n = len(rooms())
    k = min(n, 8)
    jobs = [['-auto', str(1 + n * i // k), str(n * (i + 1) // k), '-rate', r] for r in ('60', '25', '75') for i in range(k)]
    jobs += [['-monkey', str(i + 1), '1500', '-rate', r] for i in range(n) for r in ('60', '24')]
    with concurrent.futures.ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as ex:
        rs = list(ex.map(lambda j: subprocess.run([exe] + j, cwd=OUT, capture_output=True, text=True), jobs))
    bad = 0
    for j, r in zip(jobs, rs):
        bad += r.returncode != 0
        if r.returncode or (j[0] == '-auto' and j[4] == '60'):
            print(''.join(l + '\n' for l in (r.stdout + r.stderr).splitlines() if 'rooms,' not in l), end='')
    if bad:
        sys.exit('test: %d of %d runs failed' % (bad, len(jobs)))
    print('test: %d rooms, all done at 25, 60 and 75 frames a second; %d monkeys, none out of place' % (n, 2 * n))


def cmm2():
    eng, inc = engine()
    cmd = [sys.executable, '-I', os.path.join(REPO, 'tools', 'sdk', 'build.py'), os.path.join(OUT, 'plumb.app')]
    cmd += [os.path.join(HERE, 'src', f) for f in OWN + ['main_cmm2.c']] + eng
    cmd += ['--api', '16', '--g2', '--stack', '0x60000', '--heap', str(1 << 20), '-I', inc, '-I', os.path.join(HERE, 'src'), '-I', os.path.join(QUAKE, 'id')]
    cmd += ['--cflag=' + f for f in ('-w', '-fno-strict-aliasing', '-fno-short-enums')]
    cmd += ['--ldflag=-Wl,--wrap=S_ExtraUpdate', '--ldflag=-Wl,--no-enum-size-warning']
    run(cmd)


if __name__ == '__main__':
    todo = {'data': data, 'pc': pc, 'test': test, 'cmm2': cmm2}
    words = sys.argv[1:] or ['data', 'test', 'cmm2']
    for w in words:
        if w not in todo:
            sys.exit(__doc__)
        todo[w]()
