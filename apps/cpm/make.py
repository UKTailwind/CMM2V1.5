"""make.py: builds apps/cpm/out/cpm.app, CP/M 2.2 for the Colour Maximite 2 (every generation): RunCPM (MIT License,
Copyright (c) 2017 Mockba the Borg: a Z80 and CP/M's BDOS in C, the drives folders on the card) with apps/vt100's
terminal (libvterm and the Spleen fonts) on the screen. A user's request; Peter, 5 December 2026: "go ahead with
apps/cpm, include the drive A programs".

RunCPM is fetched the first time, at the commit below, into apps/cpm/RunCPM (git ignores it), and its files are built
as they are: cpm_cmm2.c includes RunCPM's main.c, with this folder's abstraction_cmm2.h as the host layer (the one file
RunCPM's main.c says a platform supplies). The terminal's sources and fonts are apps/vt100's, made by its make.py, as
zeptoforth's are.

Services version 19 (ftruncate, for SUBMIT's $$$.SUB): 7.00.00RC6 and V8.

    python apps/cpm/make.py

makes out/cpm.app, and out/cpm/ as it goes into the programs zip:
    cpm/cpm.app
    cpm/A/0/...       RunCPM's drive A (its DISK/A0.zip): CP/M 2.2's tools, MBASIC, assemblers, editors, ZEXDOC
    licences/RunCPM-LICENSE.txt, libvterm-LICENSE.txt, spleen-LICENSE.txt
then at the prompt:
    RUN "A:/cpm/cpm.app"
"""
import importlib.util, os, shutil, subprocess, sys, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(HERE, 'RunCPM')
OUT = os.path.join(HERE, 'out')
URL = 'https://github.com/MockbaTheBorg/RunCPM.git'
COMMIT = '12fc57a1784b8fc97dae30eb5dffedccf098bbd5'        # (20 October 2026, version 6.9)


def vt100():
    """apps/vt100's make.py: libvterm and Spleen fetched, libvterm patched, the fonts made"""
    spec = importlib.util.spec_from_file_location('vt100_make', os.path.join(REPO, 'apps', 'vt100', 'make.py'))
    vt = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(vt)
    vt.fetch(vt.VTERM, vt.VTERM_URL, vt.VTERM_COMMIT)
    vt.fetch(vt.SPLEEN, vt.SPLEEN_URL, vt.SPLEEN_COMMIT)
    vt.patch()
    os.makedirs(vt.OUT, exist_ok=True)
    vt.make_fonts()
    return vt


def build(vt):
    sources = [os.path.join(HERE, 'cpm_cmm2.c')] + [s for s in vt.sources() if not s.endswith('vt100.c')]
    cmd = [sys.executable, '-I', os.path.join(REPO, 'tools', 'sdk', 'build.py'), os.path.join(OUT, 'cpm.app')] + sources + \
          ['--api', '19', '-I', HERE, '-I', os.path.join(SRC, 'RunCPM'), '-I', os.path.join(REPO, 'apps', 'vt100'),
           '-I', os.path.join(vt.VTERM, 'include'), '-I', os.path.join(vt.VTERM, 'src'),
           '--cflag=-O3', '--cflag=-DRUNVT_EMBED', '--cflag=-DCCP_INTERNAL',
           '--cflag=-Wno-unused-function', '--cflag=-Wno-unused-variable', '--cflag=-Wno-unused-but-set-variable']
    cmd += ['--cflag=' + a for a in sys.argv[1:] if a.startswith('-')]
    if subprocess.run(cmd).returncode:
        sys.exit(1)


def stage(vt):
    """out/cpm/ as the programs zip has it"""
    z = os.path.join(OUT, 'cpm')                # (written over in place, not deleted and made again: Dropbox, syncing a
    drive = os.path.join(z, 'cpm', 'A', '0')    # folder just deleted, twice took the new files away with it)
    os.makedirs(drive, exist_ok=True)
    os.makedirs(os.path.join(z, 'licences'), exist_ok=True)
    shutil.copyfile(os.path.join(OUT, 'cpm.app'), os.path.join(z, 'cpm', 'cpm.app'))
    names = set()
    with zipfile.ZipFile(os.path.join(SRC, 'DISK', 'A0.zip')) as a:
        for e in a.infolist():
            if e.is_dir() or not e.filename.startswith('A/0/') or '/' in e.filename[4:]:
                continue
            names.add(e.filename[4:])
            open(os.path.join(drive, e.filename[4:]), 'wb').write(a.read(e))
    for f in os.listdir(drive):                 # (a file not in drive A any more)
        if f not in names:
            os.remove(os.path.join(drive, f))
    n = len(names)
    on_disk = len(os.listdir(drive))
    if on_disk != n:
        sys.exit('out/cpm/cpm/A/0 has %d files, not %d' % (on_disk, n))
    for src, name in ((os.path.join(SRC, 'LICENSE'), 'RunCPM-LICENSE.txt'),
                      (os.path.join(vt.VTERM, 'LICENSE'), 'libvterm-LICENSE.txt'),
                      (os.path.join(vt.SPLEEN, 'LICENSE'), 'spleen-LICENSE.txt')):
        shutil.copyfile(src, os.path.join(z, 'licences', name))
    print('out/cpm/: cpm/cpm.app, drive A (%d files in cpm/A/0), the licences' % n)


def main():
    if not os.path.isdir(SRC):                  # (that commit alone: a whole history will not unpack in a Dropbox folder)
        subprocess.run(['git', 'init', '-q', SRC], check=True)
        subprocess.run(['git', '-C', SRC, 'fetch', '-q', '--depth', '1', URL, COMMIT], check=True)
        subprocess.run(['git', '-C', SRC, 'checkout', '-q', 'FETCH_HEAD'], check=True)
    head = subprocess.run(['git', '-C', SRC, 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
    if head != COMMIT:
        sys.exit('%s is at %s, not %s' % (SRC, head, COMMIT))
    vt = vt100()
    os.makedirs(OUT, exist_ok=True)
    build(vt)
    stage(vt)


if __name__ == '__main__':
    main()
