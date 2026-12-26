"""find.py [SEED] [SECONDS] [NAME ...]: the level finder run over the recipes below, several at once, into out/found/NAME-SEED.txt.
What is worth keeping is copied into levels by hand, with a title and a line or two. GPL-2.0 (LICENSE)"""
import concurrent.futures, os, subprocess, sys
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, HERE)
RECIPES = {                                             # size, turns, what is in it
    'walls3': '4 4 3 3 boxes=4 brass=5', 'walls5': '4 4 4 5 boxes=5 brass=7',
    'stone3': '4 3 3 3 boxes=2 brass=5 stones=1 pads=1', 'stone5': '4 4 4 5 boxes=4 brass=6 stones=1 pads=1', 'stone6': '4 4 4 6 boxes=4 brass=7 stones=2 pads=1',
    'collar4': '4 4 3 4 boxes=3 brass=6 stones=1 pads=1 collars=1', 'collar7': '4 4 4 7 boxes=4 brass=7 stones=1 pads=1 collars=2',
    'cork4': '4 4 3 4 boxes=3 brass=6 corks=1 pads=1', 'cork7': '4 4 4 7 boxes=4 brass=8 stones=1 corks=1 pads=1',
    'sky4': '4 4 4 4 boxes=5 brass=7 sky=3', 'sky6': '5 4 4 6 boxes=4 brass=8 stones=1 pads=1 sky=0',
    'two8': '5 4 4 8 boxes=4 brass=8 stones=2 pads=2', 'twice8': '5 4 4 8 boxes=4 brass=8 stones=2 pads=1 twice=1',
    'both9': '5 5 4 9 boxes=5 brass=9 stones=1 corks=1 pads=2', 'mix10': '5 5 4 10 boxes=5 brass=9 stones=2 corks=1 pads=2 collars=1',
    'high10': '4 4 5 10 boxes=5 brass=9 stones=1 corks=1 pads=2 sky=5', 'last12': '5 5 5 12 boxes=6 brass=10 stones=2 corks=1 pads=2 collars=2',
}


def main():
    import make
    exe = make.tool('gen')
    out = os.path.join(make.OUT, 'found')
    os.makedirs(out, exist_ok=True)
    seed = sys.argv[1] if len(sys.argv) > 1 else '1'
    secs = sys.argv[2] if len(sys.argv) > 2 else '20'
    names = sys.argv[3:] or list(RECIPES)
    k = 0x4000 if os.name == 'nt' else 0                # (below normal priority)

    def one(n):
        r = subprocess.run([exe, os.path.join(out, '%s-%s.txt' % (n, seed)), seed, secs] + RECIPES[n].split(), capture_output=True, text=True, creationflags=k)
        return '%-8s %s' % (n, (r.stdout + r.stderr).strip().split(': ', 1)[-1])
    with concurrent.futures.ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as ex:
        for s in ex.map(one, names):
            print(s, flush=True)


if __name__ == '__main__':
    main()
