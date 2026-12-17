"""make_zip.py cmm2|pico [--out FILE.zip]: The Maximite Orchestra as it is given out: CMM2_Maximite_Orchestra.zip or PicoMite_Maximite_Orchestra.zip, in the
repository's root (or in FILE.zip, for the programs zips, whose tools/make_programs_zip.py takes the folder from it), to be unzipped to the
root of an SD card. Everything is in one folder, orchestra. Run make.py, mkinst.py (both sets)
and tools/manual/guide.py orchestra with word.ps1 first (for the PicoMite host/pico_text.py and guide.py orchestra-pico): it stops if
anything is older than what it is made from. MIT License, as cmm2img.h."""
import glob, os, sys, time, zipfile

APP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(APP))
DOCS = os.path.join(ROOT, 'docs', 'orchestra')
P = lambda *a: os.path.join(APP, *a)
KIND = sys.argv[1] if sys.argv[1:2] in (['cmm2'], ['pico']) and sys.argv[2:3] in ([], ['--out']) and len(sys.argv) in (2, 4) else sys.exit(__doc__)
if KIND == 'cmm2':
    OUT, PROGRAM, README = os.path.join(ROOT, 'CMM2_Maximite_Orchestra.zip'), P('out', 'orchestra.app'), P('release', 'README.txt')
    INST, MANUAL = ['inst', 'inst_g1'], os.path.join(DOCS, 'The_Maximite_Orchestra_User_Manual.pdf')
else:
    OUT, PROGRAM, README = os.path.join(ROOT, 'PicoMite_Maximite_Orchestra.zip'), P('out', 'pico', 'orchestra.app'), P('release', 'README_PicoMite.txt')
    INST, MANUAL, DOCS = ['inst_g1'], os.path.join(DOCS, 'pico', 'The_Maximite_Orchestra_PicoMite_User_Manual.pdf'), os.path.join(DOCS, 'pico')

if len(sys.argv) == 4:
    OUT = sys.argv[3]


def newest(*patterns):
    return max(os.path.getmtime(f) for p in patterns for f in glob.glob(p))


def main():
    if newest(P('src', '*')) > os.path.getmtime(PROGRAM):
        sys.exit('the program is older than its source: run make.py')
    if newest(os.path.join(DOCS, 'text', '*.md'), os.path.join(DOCS, 'images', '*')) > os.path.getmtime(MANUAL):
        sys.exit('the manual is older than its text: run guide.py and word.ps1')
    files = [(PROGRAM, 'orchestra.app'), (P('demo.txt'), 'demo.txt'), (README, 'README.txt'),
             (MANUAL, os.path.basename(MANUAL))]
    for here, there, ext, count in (*(('out/' + i, i, '.ins', 28) for i in INST), ('styles', 'styles', '.txt', None),
                                    ('songs', 'songs', '.txt', None), ('release/licences', 'licences', '.txt', 3)):
        f = sorted(glob.glob(P(*here.split('/'), '*' + ext)))
        if not f or count and len(f) != count:
            sys.exit('%s has %d files' % (here, len(f)))
        files += [(x, there + '/' + os.path.basename(x)) for x in f]
    with zipfile.ZipFile(OUT, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for here, there in files:
            data = open(here, 'rb').read()
            if there.endswith('.txt'):                  # (for Windows' Notepad and MMBasic's EDIT alike)
                data = data.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
            i = zipfile.ZipInfo('orchestra/' + there, time.localtime(os.path.getmtime(here))[:6])
            i.compress_type, i.external_attr = zipfile.ZIP_DEFLATED, 0o644 << 16
            z.writestr(i, data, compresslevel=9)
    print('%s: %d files, %.1f MB, %.1f MB unzipped' % (OUT, len(files), os.path.getsize(OUT) / 1e6, sum(i.file_size for i in zipfile.ZipFile(OUT).infolist()) / 1e6))


if __name__ == '__main__':
    main()
