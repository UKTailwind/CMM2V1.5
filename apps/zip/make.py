"""make.py: builds apps/zip/out: zip.app, unzip.app, gzip.app and tar.app, the archive programs for the Colour
Maximite 2 (every generation), on miniz. The PicoMite's apps/zip (its fefefda, 3 December 2026), ported: arc.c, gz.c,
the four mains and miniz_cfg.h are the PicoMite's, byte for byte; only this file is the CMM2's (Peter, 3 December 2026:
"Picomite has just implemented a zip app(s) ... port to the CMM2").

miniz (MIT: richgel999/miniz, deflate and inflate, and the zip format with zip64) is fetched the first time, as its
release's amalgamated files (miniz.c, miniz.h), into apps/zip/miniz (git ignores it), the zip's SHA-256 checked, and
built as released with miniz_cfg.h's settings (no stdio: the programs read and write through the SDK's POSIX calls).
The front ends are this folder's: arc.c (shared: messages, Ctrl-C, paths, wildcards, the walk through folders),
gz.c (gzip's format as a stream, for gzip.app and tar.app's z), and one main for each program.

They use the services' micros, poll and con_getc and the SDK's POSIX calls; getcwd is the services' version 10, so
--api 10.

    python apps/zip/make.py

makes out/*.app, and out/zip/ as it goes into the programs zip:
    zip/zip.app, zip/unzip.app, zip/gzip.app, zip/tar.app
    licences/miniz-LICENSE.txt
then, at the prompt (RUN's arguments as typed on the CMM2):
    RUN "A:/zip/zip.app", -r A:/backup.zip A:/games/*
    RUN "A:/zip/unzip.app", -l A:/backup.zip
    RUN "A:/zip/tar.app", -xzvf A:/project.tar.gz -C A:/project
    RUN "A:/zip/gzip.app", -d A:/log.txt.gz
"""
import hashlib, io, os, shutil, subprocess, sys, urllib.request, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(HERE, 'miniz')
OUT = os.path.join(HERE, 'out')
URL = 'https://github.com/richgel999/miniz/releases/download/3.1.2/miniz-3.1.2.zip'
SHA256 = 'f0446d863f9c19926ad9483c523fdc42e42b8d4a6a431d27e09d49c79a140d9a'
FILES = ('miniz.c', 'miniz.h', 'LICENSE')

PROGRAMS = {                                    # name: (its own sources, the least heap it can run with)
    'zip':   (['zip_main.c'], 1 << 20),         # (tdefl's 320 KB, the lists of files and entries)
    'unzip': (['unzip_main.c'], 256 << 10),
    'gzip':  (['gzip_main.c', 'gz.c'], 1 << 20),
    'tar':   (['tar_main.c', 'gz.c'], 1 << 20),
}


def fetch():
    """miniz.c, miniz.h and its LICENSE from the release's zip, once"""
    if all(os.path.exists(os.path.join(SRC, f)) for f in FILES):
        return
    data = urllib.request.urlopen(URL, timeout=120).read()
    got = hashlib.sha256(data).hexdigest()
    if got != SHA256:
        sys.exit('%s: SHA-256 %s, not %s' % (URL, got, SHA256))
    os.makedirs(SRC, exist_ok=True)
    z = zipfile.ZipFile(io.BytesIO(data))
    for f in FILES:
        open(os.path.join(SRC, f), 'wb').write(z.read(f))


def build(name, srcs, heap):
    cmd = [sys.executable, '-I', os.path.join(REPO, 'tools', 'sdk', 'build.py'), os.path.join(OUT, name + '.app')]
    cmd += [os.path.join(HERE, s) for s in srcs + ['arc.c']] + [os.path.join(SRC, 'miniz.c')]
    cmd += ['--api', '10', '--heap', str(heap), '--no-printf-float', '-I', SRC, '-I', HERE,
            '--cflag=-include' + os.path.join(HERE, 'miniz_cfg.h')]
    cmd += ['--cflag=' + a for a in sys.argv[1:] if a.startswith('-')]
    if subprocess.run(cmd).returncode:
        sys.exit(1)


def main():
    fetch()
    os.makedirs(OUT, exist_ok=True)
    for name, (srcs, heap) in PROGRAMS.items():
        build(name, srcs, heap)
    z = os.path.join(OUT, 'zip')                # as the programs zip has them
    for d in ('zip', 'licences'):
        os.makedirs(os.path.join(z, d), exist_ok=True)
    for name in PROGRAMS:
        shutil.copyfile(os.path.join(OUT, name + '.app'), os.path.join(z, 'zip', name + '.app'))
    shutil.copyfile(os.path.join(SRC, 'LICENSE'), os.path.join(z, 'licences', 'miniz-LICENSE.txt'))
    print('out/zip/: zip, unzip, gzip and tar, and miniz\'s licence')


if __name__ == '__main__':
    main()
