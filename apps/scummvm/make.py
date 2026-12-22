"""make.py: builds apps/scummvm/out/scummvm.app, ScummVM for the CMM2 from frank-quest (rh1tech's port of Cabal,
a fork of ScummVM, to the RP2350), which is fetched the first time into apps/scummvm/frank-quest (git ignores it) at
the commit below. Its engines (AGI, SCI, SCUMM v1-v7, GOB, KYRA), ScummVM's core and its own main loop are built
from the source lists in its CMakeLists.txt, unaltered but for the files in overlay/. What touches the RP2350 is
replaced by a file of the same path in overlay/ (the display, input, sound, files and the PSRAM heap, on the loader's services), and stub/ holds the few Pico
SDK headers the engines include. Its selector and welcome screen are there too, with one game added (dgc64: Another DG
Game, a public-domain SCI fan game shipped as an example) and a game named after RUN's comma started at once. The
program is GPL-2.0-or-later, as ScummVM is: its source must go with any copy given out (frank-quest's, at that commit,
and this directory).

The sound stream's fill, which runs ScummVM's mixer, is an interrupt and may call no service, so two more
overlay files keep the speech off the SD card while it plays (the PicoMite's fix, 23 Nov 2026): audio/decoders/
voc.cpp reads each VOC stream (the talkies' MONSTER.SOU, Kyrandia's speech) into memory when it is made, and
frank_quest_fs.c refuses a file call made in an interrupt, counts it, and reports the count on the next call.

Three files of engines/scumm are for Full Throttle, which wants more memory than there is (the PicoMite's fix, 17 Dec
2026): resource.cpp keeps its resources within the heap, and sound.cpp and imuse_digi/dimuse_sndmgr.cpp play its long
tunes from the card. And frank_quest_new.cpp ends the program, with a message, when new has no memory left: it hung.
More of the PicoMite's (22 Dec 2026): resource.cpp (and resource.h) discards old resources to keep some of the heap free,
and when malloc or new finds no room (psram_allocator.c); imuse_digi/dimuse.cpp limits how much of a tune is queued;
smush/smush_player.cpp plays the videos whose pictures aren't compressed (codec 20), which some copies of the game have,
the motorcycle race's among them; and an engine's error() is said on the screen before the program ends.

overlay/scummvm_fixes.patch holds later fixes of ScummVM's to the SCUMM engine, whose source here is of November 2015.

Built --vram, so that a G1 runs it too (3 Nov 2026): a G1 loads it at 0xD0000000 into one area, as a G2's 8 MB, of
its display memory and the heap's bottom (about 7 MB at the prompt). A G2 loads it into its 8 MB as before.

    python apps/scummvm/make.py [-j JOBS]
then put out/scummvm.app in A:/quest, the games in A:/quest/<dir>/ (Kyrandia also needs frank-quest's
dists/engine-data/KYRA.DAT in its directory), and at the CMM2's prompt:
    CHDIR "A:/quest"
    RUN "scummvm.app"                    (or RUN "scummvm.app", dott: that folder's game at once)
"""
import os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(HERE, 'frank-quest')
URL = 'https://github.com/rh1tech/frank-quest.git'
COMMIT = '949301b'                                       # v1.00, 12 May 2026

# frank-quest's own files, and its drivers that are kept (the allocator, on the loader's heap)
MAIN = ['src/main.c', 'src/frank_quest_main.cpp', 'src/frank_quest_selector.cpp', 'src/frank_quest_welcome.cpp',
        'src/frank_quest_new.cpp', 'src/frank_quest_fs.c', 'src/frank_quest_sbrk.c', 'src/frank_quest_savemenu.cpp',
        'drivers/psram_allocator.c', 'drivers/dlmalloc_cmm2.c']
SETS = ['COMMON', 'GRAPHICS', 'GUI', 'VIDEO', 'IMAGE', 'AUDIO', 'BASE', 'ENGINE', 'AGI_ENGINE', 'GOB_ENGINE',
        'KYRA_ENGINE', 'SCI_ENGINE', 'SCUMM_ENGINE', 'SCUMM_7_8', 'BACKEND']
DEFINES = ['BOARD_M2', 'CPU_CLOCK_MHZ=480', 'CABAL_PSRAM_SIZE_BYTES=8388608', 'CABAL_VERSION="1.00-cmm2"',
           'CABAL_SCREEN_WIDTH=320', 'CABAL_SCREEN_HEIGHT=200', 'CABAL_HDMI_HEIGHT=240',
           'ENABLE_AGI=1', 'ENABLE_GOB=1', 'ENABLE_SCI=1', 'ENABLE_KYRA=1', 'ENABLE_SCUMM=1', 'ENABLE_SCUMM_7_8=1',
           'CABAL_LOW_MEMORY=1', 'PICO_MALLOC_PANIC=0', 'SKIP_PICO_MALLOC=1', 'PICO_ON_DEVICE=1', '__RP2350__=1',
           'CABAL_HAVE_STDINT_H=1', 'DISABLE_GUI=1', 'DISABLE_DEFAULT_AUDIOCD_MANAGER=1', 'CABAL_MINIMAL_AUDIO=1',
           'USE_I2S_AUDIO=1', 'CMM2=1',
           'NDEBUG']                                     # (frank-quest's builds are the Pico SDK's Release: no asserts)


def sources():
    """the files frank-quest's CMakeLists.txt names in its *_SOURCES sets (one a line, comments after #)"""
    lists, cur = {}, None
    for line in open(os.path.join(SRC, 'CMakeLists.txt')):
        m = re.match(r'\s*set\((\w+)_SOURCES\s*$', line)
        if m:
            cur = lists.setdefault(m.group(1), [])
            continue
        if cur is not None:
            if line.strip() == ')':
                cur = None
                continue
            w = line.split('#', 1)[0].strip()
            if w.endswith(('.c', '.cpp')):
                cur.append(w)
    missing = [s for s in SETS if s not in lists]
    if missing:
        sys.exit('CMakeLists.txt has no %s' % ', '.join(missing))
    return MAIN + [f for s in SETS for f in lists[s]]


def patched(out):
    """overlay/scummvm_fixes.patch, applied to copies of frank-quest's files in out/patched; a file is only written when it
    changes, so that a build compiles no more than it must"""
    patch, dest = os.path.join(HERE, 'overlay', 'scummvm_fixes.patch'), os.path.join(out, 'patched')
    names = re.findall(r'^\+\+\+ b/(\S+)', open(patch, encoding='latin-1').read(), re.M)
    with tempfile.TemporaryDirectory() as tmp:
        for f in names:
            os.makedirs(os.path.dirname(os.path.join(tmp, f)), exist_ok=True)
            shutil.copyfile(os.path.join(SRC, f), os.path.join(tmp, f))
        subprocess.run(['git', '-c', 'core.autocrlf=false', 'apply', '--whitespace=nowarn', patch], cwd=tmp, check=True)
        for f in names:
            new, to = open(os.path.join(tmp, f), 'rb').read(), os.path.join(dest, f)
            if new == open(os.path.join(SRC, f), 'rb').read():
                sys.exit('scummvm_fixes.patch did not change ' + f)
            if not os.path.exists(to) or open(to, 'rb').read() != new:
                os.makedirs(os.path.dirname(to), exist_ok=True)
                open(to, 'wb').write(new)
    return dest, names


def main():
    if not os.path.isdir(SRC):
        subprocess.run(['git', 'clone', '-q', URL, SRC], check=True)
        subprocess.run(['git', '-C', SRC, 'checkout', '-q', COMMIT], check=True)
    head = subprocess.run(['git', '-C', SRC, 'rev-parse', '--short=7', 'HEAD'], capture_output=True, text=True).stdout
    if head.strip() != COMMIT:
        sys.exit('%s is at %s, not %s' % (SRC, head.strip(), COMMIT))
    out = os.path.join(HERE, 'out')
    os.makedirs(out, exist_ok=True)
    fixed, names = patched(out)
    files, seen = [], set()
    for f in sources():
        if f in seen:
            continue
        seen.add(f)
        o = os.path.join(HERE, 'overlay', f)
        files.append(o if os.path.exists(o) else os.path.join(fixed if f in names else SRC, f))
    listfile = os.path.join(out, 'sources.txt')
    open(listfile, 'w').write('\n'.join(files) + '\n')
    inc = [os.path.join(HERE, 'overlay', 'src'), os.path.join(HERE, 'overlay', 'drivers'),
           os.path.join(HERE, 'overlay', 'src', 'engines'), os.path.join(fixed, 'src', 'engines'),
           os.path.join(SRC, 'src'),
           os.path.join(SRC, 'src', 'engines'), os.path.join(SRC, 'drivers'), os.path.join(HERE, 'stub')]
    cmd = [sys.executable, '-I', os.path.join(REPO, 'tools', 'sdk', 'build.py'), os.path.join(out, 'scummvm.app'),
           '--sources', listfile, '--api', '8', '--stack', '0x10000', '--vram']
    for i in inc:
        cmd += ['-I', i]
    cmd += ['--cflag=-D' + d for d in DEFINES] + ['--cflag=-w']
    cmd += ['--ldflag=-Wl,--wrap=' + f for f in ('malloc', 'calloc', 'realloc', 'free')]
    cmd += sys.argv[1:]
    sys.exit(subprocess.run(cmd).returncode)


if __name__ == '__main__':
    main()
