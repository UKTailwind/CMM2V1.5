"""make.py: builds apps/electron/out/electron.app, the Acorn Electron for the CMM2, from esp32electron, Robert Lucencic's Electron for the
ESP32-S3 and ESP32-P4, and the 6502 of its esp32emu, each fetched the first time into apps/electron (git ignores them) at the commits below,
patches/*.patch applied to the source each is named for. Its Electron (components/electron: the ULA's registers and timing, the cassette, the
Plus 1's cartridges, the Plus 3's and the ACP DFS's discs) is built as it is, but for its video.c; electron_cmm2.c is the rest on the loader's
services: the picture, the sound, the keyboard, the menu and main. From the PicoMite's apps/electron (15 Dec 2026): patches/ are its files as they
are there, and electron_cmm2.c is its electron_pico.c changed where the CMM2 differs (Peter, 15 Dec 2026). Gzipped UEF tapes are unpacked by
miniz (apps/zip's copy, which its make.py fetches).

esp32electron and esp32emu are MIT (Robert Lucencic), miniz is MIT, and so is this directory's code. No Electron ROM comes with it: put
os_basic.ic2 (or os and basic.rom), and adfs.rom, dfs.rom and plus1.rom for the discs and the Plus 1, in its folder.

Built --vram, so that a G1 runs it too: MODE 1's page, 800 x 600 in 8 bits, fits a G1's internal RAM.

    python apps/electron/make.py
then put out/electron.app in A:/electron with the ROMs, and at the CMM2's prompt:
    CHDIR "A:/electron"
    RUN "electron.app"                          or RUN "electron.app", -stats for the fields a second every 5 s
"""
import glob, hashlib, importlib.util, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
ELK = os.path.join(HERE, 'esp32electron')
EMU = os.path.join(HERE, 'esp32emu')
SOURCES = [(ELK, 'https://github.com/rlucencic/esp32electron.git', '57163e8ead0901cee8b3cb92526756ab38286fcf'),   # 2 Dec 2026
           (EMU, 'https://github.com/rlucencic/esp32emu.git', '935d5563ca59289a10d4e0ff135993ed6cfe2a8f')]        # 14 Dec 2026
MINIZ = os.path.join(REPO, 'apps', 'zip', 'miniz')
STACK = 0x10000

CORE = ['elk', 'ula', 'sound', 'keyboard', 'tape', 'uef', 'plus1', 'plus3']       # (video.c is electron_cmm2.c's)
# PICOMITE: the patches' (miniz in place of zlib); M6502_SLOW_PAGES: the 6502's 1 MHz pages, which the Electron needs; M6502_COMPACT: 15 KB of 6502 in place of 220, which
# the processor's 16 KB of instruction cache holds better (72% of the time to spare in place of 56, a G3); EMUDBG_OFF: no network
# debugger; miniz as the zip programs have it (apps/zip/miniz_cfg.h)
DEFINES = ['PICOMITE', 'M6502_SLOW_PAGES', 'M6502_COMPACT', 'EMUDBG_OFF', 'MINIZ_NO_STDIO', 'MINIZ_NO_TIME', 'MINIZ_NO_ZLIB_COMPATIBLE_NAMES',
           'MINIZ_NO_ARCHIVE_APIS', 'MINIZ_LITTLE_ENDIAN=1', 'MINIZ_HAS_64BIT_REGISTERS=0', 'MINIZ_USE_UNALIGNED_LOADS_AND_STORES=0',
           'STACK_BYTES=%d' % STACK]


def fetch():
    """each source at its commit: that commit alone"""
    for d, url, commit in SOURCES:
        if not os.path.isdir(d):
            subprocess.run(['git', 'init', '-q', d], check=True)
            subprocess.run(['git', '-C', d, 'fetch', '-q', '--depth', '1', url, commit], check=True)
            subprocess.run(['git', '-C', d, 'checkout', '-q', 'FETCH_HEAD'], check=True)
        head = subprocess.run(['git', '-C', d, 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
        if head != commit:                      # (first: in a folder with a broken .git, git -C falls through to the firmware's repository)
            sys.exit('%s is at %s, not %s' % (d, head, commit))
    if not os.path.exists(os.path.join(MINIZ, 'miniz.c')):
        spec = importlib.util.spec_from_file_location('zip_make', os.path.join(REPO, 'apps', 'zip', 'make.py'))
        m = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(m)
        m.fetch()


def patch():
    """the patches applied to each source's files, once: again (from the commit) only when they change"""
    for d, _, _ in SOURCES:
        patches = sorted(glob.glob(os.path.join(HERE, 'patches', os.path.basename(d) + '-*.patch')))
        want = hashlib.sha1(b''.join(open(p, 'rb').read() for p in patches)).hexdigest()
        stamp = os.path.join(d, '.pm-patches')
        if os.path.exists(stamp) and open(stamp).read().strip() == want:
            continue
        subprocess.run(['git', '-C', d, 'checkout', '-q', '--', '.'], check=True)
        for p in patches:
            subprocess.run(['git', '-C', d, 'apply', p], check=True)
        open(stamp, 'w').write(want + '\n')


def main():
    fetch()
    patch()
    out = os.path.join(HERE, 'out')
    os.makedirs(out, exist_ok=True)
    core = os.path.join(ELK, 'components', 'electron')
    srcs = [os.path.join(core, f + '.c') for f in CORE]
    srcs += [os.path.join(EMU, 'components', 'm6502', 'm6502.c'), os.path.join(MINIZ, 'miniz.c'), os.path.join(HERE, 'electron_cmm2.c')]
    listfile = os.path.join(out, 'sources.txt')
    open(listfile, 'w').write('\n'.join(s.replace('\\', '/') for s in srcs) + '\n')
    cmd = [sys.executable, '-I', os.path.join(REPO, 'tools', 'sdk', 'build.py'), os.path.join(out, 'electron.app'),
           '--sources', listfile, '--api', '13', '--vram', '--stack', hex(STACK), '--heap', str(2 << 20)]
    for d in (HERE, core, os.path.join(core, 'include'), os.path.join(EMU, 'components', 'm6502', 'include'),
              os.path.join(EMU, 'components', 'emudbg', 'include'), MINIZ):
        cmd += ['-I', d]
    cmd += ['--cflag=-D' + d for d in DEFINES]
    cmd += ['--cflag=' + a for a in sys.argv[1:] if a.startswith('-')]
    sys.exit(subprocess.run(cmd).returncode)


if __name__ == '__main__':
    main()
