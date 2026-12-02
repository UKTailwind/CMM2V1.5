"""make.py: builds apps/hexen/out/hexen.app, Hexen for the CMM2 (hexen_cmm2.c). frank-idtech1 (rh1tech's port of the four idTech 1
games, Chocolate Doom's, to the RP2350) is fetched the first time into apps/hexen/frank-idtech1 (git ignores it), at the commit below, and
its Hexen (src/hexen) is built with the files of src/common it needs, alone: without hexen_prefix.h, which names its symbols apart from
the other three games' in frank-idtech1's one binary, and without that binary's game selector (doomgeneric.c, game_dispatch.c), whose
part is in hexen_cmm2.c. Its board's files are replaced by hexen_cmm2.c, the front end of apps/heretic and apps/doom, and common's
standard i_system.c, m_misc.c and w_file_stdc.c (the card's files are the C library's here; patches/ brings i_system.c's
prototypes up to its header, as frank-idtech1 does not build it, and has m_misc.c's M_MakeDirectory make the directory, which
it left to the board: the configuration's and saved games' idtech1/), with stub/ (a Pico header and
psram_malloc, for the two files of the game that name them). The program is GPL-2.0, as frank-idtech1 is: its source must go with any
copy given out (frank-idtech1's, at that commit, and this directory). The game's data is not part of it: hexen.wad.

    python apps/hexen/make.py
then put out/hexen.app beside the WAD (A:/hexen) and, at the CMM2's prompt: CHDIR "A:/hexen": RUN "hexen.app"
"""
import glob, hashlib, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(HERE, 'frank-idtech1')
URL = 'https://github.com/rh1tech/frank-idtech1.git'
COMMIT = '28fae56ccac86b66e648f66f7fa0b05f788927c6'   # 28 Nov 2026, version 2.00
# of src/common/*.c, what Hexen does not use here: frank-idtech1's CMakeLists.txt leaves out the same (other platforms' sound, music,
# files and network), but for i_system.c, m_misc.c and w_file_stdc.c, which its board's files replace there and are used here; and
# its game selector, doomgeneric.c and game_dispatch.c; and i_glob.c, whose directory listing is FatFs's there (hexen_cmm2.c has
# Chocolate Doom's stubs for a system without one: no autoload directories)
LEAVE_COMMON = re.compile(r'^(doomgeneric(_\w+)?|game_dispatch|i_main|d_dedicated|z_native|w_file_posix|w_file_win32|i_sdl\w*|'
                          r'i_allegro\w*|i_pcsound|i_musicpack|i_oplmusic|i_winmusic|i_flmusic|i_scale|i_videohr|i_joystick|'
                          r'i_input_stubs|midifile|net_dedicated|net_server|net_client|i_glob)\.c$')
LEAVE_GAME = re.compile(r'^(hexen_icon)\.c$')


def patch():
    """the patches applied to the commit's files, once: again (from the commit) only when they change"""
    patches = sorted(glob.glob(os.path.join(HERE, 'patches', '*.patch')))
    want = hashlib.sha1(b''.join(open(p, 'rb').read() for p in patches)).hexdigest()
    stamp = os.path.join(SRC, '.cmm2-patches')
    if os.path.exists(stamp) and open(stamp).read().strip() == want:
        return
    subprocess.run(['git', '-C', SRC, 'checkout', '-q', '--', '.'], check=True)
    for p in patches:
        subprocess.run(['git', '-C', SRC, 'apply', p], check=True)
    open(stamp, 'w').write(want + '\n')


def main():
    if not os.path.isdir(SRC):
        subprocess.run(['git', 'clone', '-q', URL, SRC], check=True)
        subprocess.run(['git', '-C', SRC, 'checkout', '-q', COMMIT], check=True)
    head = subprocess.run(['git', '-C', SRC, 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
    if head != COMMIT:
        sys.exit('%s is at %s, not %s' % (SRC, head, COMMIT))
    patch()
    os.makedirs(os.path.join(HERE, 'out'), exist_ok=True)
    game = os.path.join(SRC, 'src', 'hexen')
    common = os.path.join(SRC, 'src', 'common')
    srcs = [f for f in sorted(glob.glob(os.path.join(game, '*.c'))) if not LEAVE_GAME.match(os.path.basename(f))]
    srcs += [f for f in sorted(glob.glob(os.path.join(common, '*.c'))) if not LEAVE_COMMON.match(os.path.basename(f))]
    srcs.append(os.path.join(HERE, 'hexen_cmm2.c'))
    flags = ['-DHEXEN=1', '-DGAME_HEXEN=1', '-DCMAP256', '-DDOOMGENERIC_RESX=320', '-DDOOMGENERIC_RESY=240', '-DFEATURE_SOUND',
             '-DUSE_PICO_SOUND', '-DNUM_SOUND_CHANNELS=16', '-DNO_USE_LIBSAMPLERATE', '-DNO_USE_TIMIDITY', '-DNO_USE_GUS',
             '-DNO_USE_MUSIC_PACKS', '-w']
    cmd = [sys.executable, '-I', os.path.join(REPO, 'tools', 'sdk', 'build.py'), os.path.join(HERE, 'out', 'hexen.app')]
    cmd += srcs + ['--api', '8', '--vram', '--stack', '0x20000', '--heap', str(2560 << 10), '-I', game, '-I', common,
                   '-I', os.path.join(SRC, 'src'), '-I', os.path.join(HERE, 'stub')]
    cmd += ['--cflag=' + f for f in flags]
    sys.exit(subprocess.run(cmd).returncode)


if __name__ == '__main__':
    main()
