"""profile.py: names the addresses a profiling build of the speed test printed (st_cmm2.c, ST_PROFILE).

    python -I apps/atarist/host/profile.py LOG ELF NM [functions]

LOG is the console's text, with one or more runs (each "#name" line, then "samples n" and the addresses); ELF the build's
out/atarist.elf; NM arm-none-eabi-nm. Prints each run's functions by their share of the samples. MIT License, as esp32ste."""
import bisect, collections, re, subprocess, sys

log, elf, nm = sys.argv[1:4]
top = int(sys.argv[4]) if len(sys.argv) > 4 else 30
syms = sorted((int(a, 16) & ~1, n) for a, t, n in (l.split() for l in subprocess.run([nm, elf], capture_output=True, text=True).stdout.splitlines()
              if len(l.split()) == 3) if t in 'tTwW' and not n.startswith('$'))
at = [a for a, n in syms]
text = open(log, encoding='latin1').read().replace('\r', '')
for run in re.split(r'\n(?=#)', text):
    m = re.search(r'samples (\d+)\n([0-9a-f \n]*)', run)
    if not m:
        continue
    c = collections.Counter()
    pcs = [int(x, 16) for x in m.group(2).split()]
    for pc in pcs:
        i = bisect.bisect_right(at, pc) - 1
        name = syms[i][1] if i >= 0 and pc - at[i] < 0x8000 else '(firmware)'
        c['(68000 instructions)' if name.startswith('m68k_op_') else name] += 1
    print('== %s: %s samples' % (run.split('\n')[0].lstrip('#'), m.group(1)))
    print('; '.join('%.1f%% %s' % (100.0 * n / len(pcs), f) for f, n in c.most_common(top)))
