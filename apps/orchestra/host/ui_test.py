"""ui_test.py SCRIPT.txt ...: the program on the PC (out/ui_test, host/make_ui.sh) worked by a script; its pictures made into
PNGs. In the scripts a place can be written as 1280 x 720's, @X,Y, as ui.c's are. MIT License, as cmm2img.h."""
import os, re, subprocess, sys
from PIL import Image

APP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UNIX = '/mnt/' + APP[0].lower() + APP[2:].replace('\\', '/')


def run(script, card='out/app/', cd=UNIX, vga=False, **env):
    """vga: as on a PicoMite, at 640 x 480 (the script's places are still 1024 x 600's, or @)"""
    script = re.sub(r'@(\d+),(\d+)', lambda m: '%d %d' % (int(m[1]) * 1024 // 1280, int(m[2]) * 600 // 720), script)
    if vga:
        script = re.sub(r'^(tap|press|move|mouse) (\d+) (\d+)', lambda m: '%s %d %d' % (m[1], int(m[2]) * 640 // 1024, int(m[3]) * 480 // 600), script, flags=re.M)
        env = {'SIZE': '640x480', 'G1': 1, **env}
    p = subprocess.run(['wsl.exe', '-d', 'Ubuntu', '--cd', cd, '-e', 'env', 'ASAN_OPTIONS=detect_leaks=0', *('%s=%s' % x for x in env.items()), './out/ui_test' + '_vga' * vga, card], input=script.encode(), capture_output=True)
    out = p.stdout.decode('latin-1') + p.stderr.decode('latin-1')
    for f in re.findall(r'^shot (\S+)', script, re.M):
        f = os.path.join(APP, f)
        if os.path.exists(f):
            Image.open(f).save(os.path.splitext(f)[0] + '.png')
            try:
                os.remove(f)
            except PermissionError:                 # (Dropbox is reading it: it can stay)
                pass
    return p.returncode, out


if __name__ == '__main__':
    for s in sys.argv[1:]:
        print(s, *run(open(s).read()))
