"""make.py: builds apps/atarist/out/atarist.app, an Atari ST for the CMM2: the machine of esp32ste (Robert Lucencic's Atari ST,
Mega ST, STE and Mega STE for two ESP32 boards) and the 68000 (Musashi) of his esp32emu, each fetched the first time into this
folder (git ignores them) at the commits below, their patches (patches/esp32ste, patches/esp32emu) applied in order. The machine (components/atari_st:
the GLUE, MMU and Shifter, the MFP, the YM2149, the ACIAs and the keyboard's processor, the WD1772 and its DMA, the .ST, .MSA
and .STX disks) is built as it is but for those patches; st_core.c compiles its busiest files as one, and st_cmm2.c, st_play.c, st_576p.c,
st_sound.c and st_input.c are the rest, on the loader's services (docs/Atari_ST_Plan.md).

MIT, as esp32ste, esp32emu and Musashi are. No TOS comes with it: Atari's is the user's own; EmuTOS (GPL 2) is a separate file.

    python apps/atarist/make.py
then put out/atarist.app in A:/atarist with a 192 KB TOS (tos.img) and disk images, and at the CMM2's prompt:
    CHDIR "A:/atarist"
    RUN "atarist.app"
"""
import glob, hashlib, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
STE = os.path.join(HERE, 'esp32ste')
EMU = os.path.join(HERE, 'esp32emu')
REPOS = [(STE, 'https://github.com/rlucencic/esp32ste.git', '8efcf54422e5224d83ef322ff4d1bf38ded08cf2'),    # 25 Dec 2026
         (EMU, 'https://github.com/rlucencic/esp32emu.git', '65cac1dc5d80ca7957cc6888d185de599264dd48')]    # 23 Dec 2026
STACK = 0x10000

# the machine's files (its CMakeLists.txt's; tt.c, falcon*.c and the like are the TT's and Falcon's, left out)
# st_core.c has st, mem, io, mfp, video and buspos
MACHINE = ['fdc', 'floppy', 'acsi', 'ahdi', 'psg', 'acia', 'tos_patch', 'gemdos', 'audio', 'blitter', 'mega_rtc', 'scc', 'vme']
# the 68000's options, as esp32ste's own builds have them (its host/Makefile and sdkconfig.defaults); EMUDBG_OFF: no debugger
DEFINES = ['M68K_PREFETCH', 'M68K_BUS_SLOTS', 'M68K_DIVIDE_TIMING', 'M68K_FAULT_ADDRESS', 'EMUDBG_OFF', 'STACK_BYTES=%d' % STACK,
           'ST_DISKS_IN_RAM',                   # disk images in memory (patches/esp32ste/0002)
           'M68K_FETCH_WINDOW',                 # opcodes read inline from plain memory (the same patches' 0002)
           'M68K_INDEX_TABLE',                  # the opcode table small enough for the AXI RAM (patches/esp32emu/0001)
           # its big static tables kept out of it: a section name app.ld puts with the constants, but not in .axi
           'M68K_SLOW_CONST=__attribute__((section(".gnu.linkonce.r.m68ktables")))']
# into the processor's AXI RAM and ITCM, as the G3 timed them (docs/Atari_ST_Plan.md, stage 2; ST_AXI, ST_ITCM and ST_DEFINES in the
# environment for a trial, names by spaces). Only the 68000's loop is in the ITCM: the memory's and the line maker's functions there
# too were 3 to 8% slower, each call between the two through a veneer
AXI = ['m68kops', 'm68kcpu', 'st_core', 'psg', 'audio', 'blitter', 'acia', 'fdc', 'st_play', 'st_sound']
ITCM = ['m68kcpu:m68k_execute,m68ki_check_interrupts,m68ki_slot_lead']


def fetch():
    """each repository at its commit: that commit alone"""
    for d, url, commit in REPOS:
        if not os.path.isdir(d):
            subprocess.run(['git', 'init', '-q', d], check=True)
            subprocess.run(['git', '-C', d, 'fetch', '-q', '--depth', '1', url, commit], check=True)
            subprocess.run(['git', '-C', d, 'checkout', '-q', 'FETCH_HEAD'], check=True)
        head = subprocess.run(['git', '-C', d, 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
        if head != commit:                      # (first: in a folder with a broken .git, git -C falls through to the CMM2 repository)
            sys.exit('%s is at %s, not %s' % (d, head, commit))


def patch():
    """each repository's patches (patches/esp32ste, patches/esp32emu) applied to the commit's files, once: again (from the
    commit) only when they change"""
    for d, url, commit in REPOS:
        patches = sorted(glob.glob(os.path.join(HERE, 'patches', os.path.basename(d), '*.patch')))
        want = hashlib.sha1(b''.join(open(p, 'rb').read() for p in patches)).hexdigest() if patches else ''
        stamp = os.path.join(d, '.cmm2-patches')
        have = open(stamp).read().strip() if os.path.exists(stamp) else ''
        if have == want:
            continue
        subprocess.run(['git', '-C', d, 'checkout', '-q', '--', '.'], check=True)
        for p in patches:
            subprocess.run(['git', '-C', d, 'apply', '--whitespace=nowarn', p], check=True)
        open(stamp, 'w').write(want + '\n')


def main():
    fetch()
    patch()
    out = os.path.join(HERE, 'out')
    os.makedirs(out, exist_ok=True)
    st = os.path.join(STE, 'components', 'atari_st')
    comp = os.path.join(EMU, 'components')
    M = os.path.join(comp, 'musashi')
    srcs = [os.path.join(st, f + '.c') for f in MACHINE]
    srcs += [os.path.join(M, 'musashi', 'm68kcpu.c'), os.path.join(M, 'generated', 'm68kops.c'), os.path.join(M, 'musashi', 'softfloat', 'softfloat.c')]
    srcs += [os.path.join(comp, 'diskspace', 'fat.c'), os.path.join(comp, 'z8530', 'z8530.c'), os.path.join(comp, 'am7990', 'am7990.c')]
    srcs += [os.path.join(HERE, f) for f in ('st_core.c', 'st_play.c', 'st_576p.c', 'st_sound.c', 'st_input.c', 'st_cmm2.c')]
    listfile = os.path.join(out, 'sources.txt')
    open(listfile, 'w').write('\n'.join(s.replace('\\', '/') for s in srcs) + '\n')
    cmd = [sys.executable, '-I', os.path.join(REPO, 'tools', 'sdk', 'build.py'), os.path.join(out, 'atarist.app'),
           '--sources', listfile, '--api', '20', '--g2', '--stack', hex(STACK), '--heap', str(6 << 20)]
    for d in [os.path.join(st, 'include'), st, M, os.path.join(M, 'musashi'), os.path.join(M, 'generated')] + \
             [os.path.join(comp, c, 'include') for c in ('emudbg', 'diskspace', 'z8530', 'am7990')]:
        cmd += ['-I', d]
    cmd += ['--axi=' + n for n in os.environ.get('ST_AXI', ' '.join(AXI)).split()]
    cmd += ['--itcm=' + n for n in os.environ.get('ST_ITCM', ' '.join(ITCM)).split()]
    cmd += ['--cflag=-D' + d for d in DEFINES + os.environ.get('ST_DEFINES', '').split()]
    # (-fno-data-sections: a file's variables reached from one address, 4 to 18% faster)
    cmd += ['--cflag=-std=gnu11', '--cflag=-w', '--cflag=-O2', '--cflag=-fno-data-sections', '--cflag=-include', '--cflag=sys/types.h']   # (newlib's dirent.h: apps/msx)
    cmd += ['--cflag=' + a for a in sys.argv[1:] if a.startswith('-')]
    sys.exit(subprocess.run(cmd).returncode)


if __name__ == '__main__':
    main()
