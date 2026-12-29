"""make.py: builds ttf.mod, the TrueType fonts behind LOAD FONT, TEXT, FONT and PRINT (Peter, 29 December 2026), from ttf_mod.c and
FreeType, with the web browser's copy of it and its settings (apps/browser: src/freetype-2.15.0, which its make.py names with a SHA-256
and fetches the first time, and port/freetype).

    python apps/ttf/make.py             out/ttf.mod, and out/ttf/ as it goes into the programs zip: the module, four of the DejaVu
                                        fonts, the demo, the licences
    python apps/ttf/make.py test        ttf_mod.c on this PC (Linux, or Windows with WSL) with the address and undefined-behaviour
                                        checks: host/check.c. out/cases.png is what it drew
then, with out/ttf on the card as A:/ttf, in a program:
    LOAD FONT "A:/ttf/DejaVuSans.ttf", 10, 20
    TEXT 0, 0, "Hello", "LT", 10
test/ holds the tests that run on a board (put.py sends files to its A:/ttf by TFTP, runs.py runs them): ttftest.bas and ttftest2.bas
check themselves, in the mode given (RUN "A:/ttf/ttftest.bas", 1,16), turns.bas compares every alignment and turn with a built in
font's, and ttftest3.bas, ttfgui.bas and depths.bas save pictures to look at. ttf_guide.md is the user's guide.
"""
import importlib.util, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(HERE, 'out')
BROWSER = os.path.join(REPO, 'apps', 'browser')
HEAP = 256 << 10                                # FreeType (72 to 170 KB) and the kept letters (96 KB and a text's)
STACK = 0x8000                                  # (17.8 KB used on a G3; and the interrupts', which use the stack there is)
SOURCES = ['src/base/ftsystem.c', 'src/base/ftinit.c', 'src/base/ftdebug.c', 'src/base/ftbase.c', 'src/base/ftbitmap.c',
           'src/truetype/truetype.c', 'src/sfnt/sfnt.c', 'src/smooth/smooth.c']
FONTS = ['DejaVuSans.ttf', 'DejaVuSans-Bold.ttf', 'DejaVuSansMono.ttf', 'DejaVuSerif.ttf']


def browser():
    """the browser's make.py, for what it fetches"""
    spec = importlib.util.spec_from_file_location('browser_make', os.path.join(BROWSER, 'make.py'))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    if not os.path.isdir(m.FT) or not os.path.isdir(m.DEJAVU):
        os.makedirs(m.SRC, exist_ok=True)
        m.fetch_archives()
    return m


def wsl(p):
    return '/mnt/' + p[0].lower() + p[2:].replace('\\', '/') if os.name == 'nt' else p


def test(b):
    p = [os.path.join(HERE, 'host', 'check.c')] + [os.path.join(b.FT, f) for f in SOURCES]
    exe = '/tmp/ttf_check'
    cmd = ['gcc', '-O1', '-g', '-w', '-fsanitize=address,undefined', '-fno-sanitize=alignment,shift', '-DFT2_BUILD_LIBRARY',
           '-DFT_CONFIG_OPTIONS_H=<ftoption_cmm2.h>', '-DFT_CONFIG_MODULES_H=<ftmodule_cmm2.h>'] + \
          ['-I' + wsl(d) for d in (os.path.join(REPO, 'Inc'), os.path.join(BROWSER, 'port', 'freetype'), os.path.join(b.FT, 'include'))] + \
          [wsl(x) for x in p] + ['-o', exe, '-lm']
    pre = ['wsl', '-e'] if os.name == 'nt' else []
    if subprocess.run(pre + cmd).returncode:
        sys.exit('check.c did not compile')
    r = subprocess.run(pre + [exe, wsl(os.path.join(b.DEJAVU, 'ttf'))], cwd=OUT).returncode
    raw = os.path.join(OUT, 'cases.rgb')
    if os.path.exists(raw):
        try:
            from PIL import Image
            Image.frombytes('RGB', (800, 960), open(raw, 'rb').read()).save(os.path.join(OUT, 'cases.png'))
        except ImportError:
            pass
        os.remove(raw)
    sys.exit(r)


def main():
    os.makedirs(OUT, exist_ok=True)
    b = browser()
    if sys.argv[1:] == ['test']:
        test(b)
    mod = os.path.join(OUT, 'ttf.mod')
    r = subprocess.run([sys.executable, '-I', os.path.join(REPO, 'tools', 'sdk', 'build.py'), mod, os.path.join(HERE, 'ttf_mod.c')] +
                       [os.path.join(b.FT, f) for f in SOURCES] +
                       ['--module', '--stack', hex(STACK), '--heap', str(HEAP), '--no-printf-float', '--cflag=-DFT2_BUILD_LIBRARY'] +
                       ['--cflag=' + f for f in b.FT_FLAGS if f.startswith('-D')] + ['-I', os.path.join(REPO, 'Inc')] +
                       sum((['-I', f[2:]] for f in b.FT_FLAGS if f.startswith('-I')), []) +
                       sys.argv[1:])
    if r.returncode:
        sys.exit(r.returncode)
    card = os.path.join(OUT, 'ttf')
    shutil.rmtree(card, ignore_errors=True)
    os.makedirs(card)
    shutil.copy(mod, card)
    for f in FONTS:
        shutil.copy(os.path.join(b.DEJAVU, 'ttf', f), card)
    shutil.copy(os.path.join(HERE, 'ttfdemo.bas'), card)
    shutil.copy(os.path.join(b.DEJAVU, 'LICENSE'), os.path.join(card, 'LICENSE-DejaVu.txt'))
    shutil.copy(os.path.join(b.FT, 'docs', 'FTL.TXT'), os.path.join(card, 'LICENSE-FreeType.txt'))


main()
