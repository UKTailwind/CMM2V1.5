"""make_programs_zip.py PREVIOUS.zip VERSION [--file NAME=PATH ...] [--out FILE.zip]: the programs zip of a release.

    python tools/make_programs_zip.py CMM2_Programs_8.00.00RC4.zip 8.00.00RC5

PREVIOUS.zip is the last release's programs zip AS PUBLISHED: download it from GitHub, never use a local folder (Peter's own
games are in some of them). Everything in it is carried over as it is, but:
  - README.txt, which is docs/programs_zip/README.txt here: its first line names VERSION, and its list of folders is what the
    zip must hold. A folder it lists that is not there, or one that it does not list, stops the build: a new program goes in
    both, and none is left out;
  - GETTING_STARTED.txt beside it, and roms.bas, which fetches the emulators' ROMs (the PicoMite's zip takes it from here too);
  - orchestra/, The Maximite Orchestra, made afresh each time by apps/orchestra/tools/make_zip.py, which stops if its program or
    its manual is older than its source;
  - each --file: NAME in the zip (cpm/cpm.app) taken from PATH, whether it is new or replaces one.
Every .app and .mod must be one for this machine (the other's have the same names). It makes CMM2_Programs_<version>.zip
in the repository's root, or FILE.zip, and says what differs from PREVIOUS.zip.
Then tools/zip_apps_check.py says whether each program is its newest build (docs/Release_Checklist.md, section 7).
MIT License."""
import argparse, copy, hashlib, os, re, subprocess, sys, tempfile, time, zipfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
README = os.path.join(REPO, 'docs', 'programs_zip', 'README.txt')
ORCHESTRA, KIND, WHERE = os.path.join(REPO, 'apps', 'orchestra'), 'cmm2', ''
NAME, DRIVE, MAGIC = 'CMM2_Programs_%s.zip', 'A:', b'CMM2IMG\0'

ROOT = ['docs/programs_zip/GETTING_STARTED.txt', 'docs/programs_zip/roms.bas']


def main():
    ap = argparse.ArgumentParser(usage=__doc__)
    ap.add_argument('previous')
    ap.add_argument('version')
    ap.add_argument('--file', action='append', default=[])
    ap.add_argument('--out')
    a = ap.parse_args()
    out = a.out or os.path.join(REPO, NAME % a.version)
    if os.path.abspath(out).lower() == os.path.abspath(a.previous).lower():
        sys.exit('the new zip would be written over the old one: give --out, or move the old one')
    old = zipfile.ZipFile(a.previous)
    print('from %s, sha256 %s' % (a.previous, hashlib.sha256(open(a.previous, 'rb').read()).hexdigest()))
    new = {}                                            # name: (its data, its date)
    readme = open(README, encoding='utf-8').read().replace('\r\n', '\n')
    if not readme.split('\n')[0].endswith('firmware ' + a.version):
        sys.exit('%s is not for %s: %s' % (README, a.version, readme.split('\n')[0]))
    new['README.txt'] = (readme.replace('\n', '\r\n').encode('utf-8'), time.localtime(os.path.getmtime(README))[:6])
    for f in ROOT:
        f = os.path.join(REPO, f)                       # (a full path stays as it is)
        data = open(f, encoding='utf-8').read().replace('\r\n', '\n').replace('\n', '\r\n').encode('utf-8')
        new[os.path.basename(f)] = (data, time.localtime(os.path.getmtime(f))[:6])
    for f in a.file:
        name, path = f.split('=', 1)
        new[name] = (open(path, 'rb').read(), time.localtime(os.path.getmtime(path))[:6])
    with tempfile.TemporaryDirectory() as tmp:          # the Orchestra, whole
        z = os.path.join(tmp, 'orchestra.zip')
        maker = os.path.join(ORCHESTRA, 'tools', 'make_zip.py')
        if not os.path.exists(maker):
            sys.exit('no %s%s' % (maker, WHERE))
        if subprocess.run([sys.executable, maker, KIND, '--out', z]).returncode:
            sys.exit('the Orchestra\'s zip was not made')
        with zipfile.ZipFile(z) as o:
            for i in o.infolist():
                new[i.filename] = (o.read(i), i.date_time)
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as w:
        for i in old.infolist():
            if i.filename.startswith('orchestra/') and i.filename not in new:
                continue                                # (a file the Orchestra no longer has)
            data, date = new.pop(i.filename, (None, None))
            if data is None or data == old.read(i):
                w.writestr(copy.copy(i), old.read(i), compresslevel=9)
            else:
                add(w, i.filename, data, date)
        for name, (data, date) in new.items():
            add(w, name, data, date)
    z = zipfile.ZipFile(out)
    bad = [] if z.testzip() is None else ['it is damaged']
    names = z.namelist()
    bad += ['%s is there twice' % n for n in {n.lower() for n in names} if sum(x.lower() == n for x in names) > 1]
    have = {n.split('/')[0].lower() for n in names if '/' in n}
    said = {f.lower() for f in re.findall(r'^  %s/([^/ ]+)/ ' % DRIVE, readme, re.M)}
    bad += ['%s/%s/ is in the README and not in the zip' % (DRIVE, f) for f in sorted(said - have)]
    bad += ['%s/ is in the zip and not in the README\'s list' % f for f in sorted(have - said)]
    bad += ['%s is not a program for this machine' % n for n in names if n.lower().endswith(('.app', '.mod')) and z.read(n)[:8] != MAGIC]
    if bad:
        z.close()
        os.remove(out)
        sys.exit('NOT MADE:\n  ' + '\n  '.join(bad))
    was = old.namelist()
    for what, l in (('new', [n for n in names if n not in was]), ('replaced', [n for n in names if n in was and z.read(n) != old.read(n)]), ('gone', [n for n in was if n not in names])):
        print('%-9s%s' % (what, ', '.join(l) if len(l) < 12 else '%d files, in %s' % (len(l), ', '.join(sorted({n.split('/')[0] for n in l})))))
    print('%s: %d files, %d folders, %.1f MB, sha256 %s' % (out, len(names), len(have), os.path.getsize(out) / 1e6, hashlib.sha256(open(out, 'rb').read()).hexdigest()))


def add(w, name, data, date):
    i = zipfile.ZipInfo(name, date)
    i.compress_type, i.external_attr = zipfile.ZIP_DEFLATED, 0o644 << 16
    w.writestr(i, data, compresslevel=9)


if __name__ == '__main__':
    main()
