"""make.py [cmm2] [pico]: The Maximite Orchestra's programs, from the one source in src/ (docs/Orchestra_Plan.md):
    python apps/orchestra/make.py cmm2     out/orchestra.app for the Colour Maximite 2, and out/play.app, the mixer's test player
    python apps/orchestra/make.py pico     out/pico/orchestra.app for a PicoMite with HDMI and PSRAM (the Pico Computer 3), by the
                                           PicoMite's tools/sdk: its repository's folder in PICO_REPO, else ../../PicoMite/PicoMite
With no words, both (and the CMM2's alone where there is no PicoMite repository). A .app is for one machine: the other's loader
refuses it. On the card it goes in a folder, with styles/, songs/ and the instruments beside it: inst/ (or inst_g1/, the smaller
ones, which the PicoMite uses). The instruments are made by tools/mkinst.py from MuseScore_General.sf2, which is fetched by hand
into soundfont/ (206 MB):
    https://ftp.osuosl.org/pub/musescore/soundfont/MuseScore_General/MuseScore_General.sf2
MIT License, as cmm2img.h."""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
PICO = os.environ.get('PICO_REPO') or os.path.normpath(os.path.join(REPO, '..', '..', 'PicoMite', 'PicoMite'))
src = lambda n: os.path.join(HERE, 'src', n)
PROGRAM = ['main.c', 'ui.c', 'band.c', 'export.c', 'mod.c', 'gfx.c', 'music.c', 'sampler.c', 'plat_both.c']
WARN = ['--cflag=-O2', '--cflag=-Wall', '--cflag=-Wextra']


def build(repo, app, sources, *flags):
    os.makedirs(os.path.dirname(app), exist_ok=True)
    r = subprocess.run([sys.executable, '-I', os.path.join(repo, 'tools', 'sdk', 'build.py'), app] + [src(n) for n in sources] + list(flags) + WARN).returncode
    if r:
        sys.exit(r)


def cmm2():
    build(REPO, os.path.join(HERE, 'out', 'orchestra.app'), PROGRAM + ['plat_cmm2.c', 'fontdata.c'], '--api', '25', '--heap', '3000000')
    build(REPO, os.path.join(HERE, 'out', 'play.app'), ['play.c', 'sampler.c', 'music.c'], '--api', '11', '--heap', '3000000')


def pico():                                     # (the mixer's code in the SRAM: sampler.c says why)
    build(PICO, os.path.join(HERE, 'out', 'pico', 'orchestra.app'), PROGRAM + ['plat_pico.c', 'fontdata_vga.c'], '--api', '1', '--psram',
          '--heap', '3000000', '--cflag=-DORCH_PICO', '--sram', src('sampler.c'))


if __name__ == '__main__':
    words = sys.argv[1:] or ['cmm2'] + (['pico'] if os.path.isdir(PICO) else [])
    for w in words:
        {'cmm2': cmm2, 'pico': pico}.get(w, lambda: sys.exit(__doc__))()
