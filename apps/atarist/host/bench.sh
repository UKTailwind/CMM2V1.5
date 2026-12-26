#!/bin/bash
# host/bench.sh: st_cmm2.c, the CMM2's speed test, built on the PC with the options make.py gives it and run on EmuTOS
# (apps/atarist/dl): the checksums of its pictures, which the CMM2's are to equal. Linux or WSL, gcc; its files in ~/st_bench.
#     bash apps/atarist/host/bench.sh
A=$(cd "$(dirname "$0")/.." && pwd); B=$HOME/st_bench; mkdir -p "$B/o"; cd "$B" || exit 1
S=$A/esp32ste/components/atari_st; C=$A/esp32emu/components; M=$C/musashi
F="-O2 -std=gnu11 -w -DM68K_PREFETCH -DM68K_BUS_SLOTS -DM68K_DIVIDE_TIMING -DM68K_FAULT_ADDRESS -DEMUDBG_OFF -DM68K_INDEX_TABLE -DM68K_FETCH_WINDOW -DST_DISKS_IN_RAM -DHOST_BENCH -D_GNU_SOURCE
   -I$S/include -I$S -I$M -I$M/musashi -I$M/generated -I$C/emudbg/include -I$C/diskspace/include -I$C/z8530/include -I$C/am7990/include"
src=""
for f in fdc floppy acsi ahdi psg acia tos_patch gemdos audio blitter mega_rtc scc vme; do src="$src $S/$f.c"; done
src="$src $M/musashi/m68kcpu.c $M/generated/m68kops.c $M/musashi/softfloat/softfloat.c $C/diskspace/fat.c $C/z8530/z8530.c $C/am7990/am7990.c $A/st_core.c $A/st_sound.c $A/st_cmm2.c"
# (only what is older than its source or any header is compiled again: a bench.sh changed, everything)
new=$(find "$A" -name '*.h' -newer st_bench 2>/dev/null | head -1); [ "$A/host/bench.sh" -nt st_bench ] && new=all
for f in $src; do o="o/$(basename "$f" .c).o"; { [ -n "$new" ] || [ ! -f "$o" ] || [ "$f" -nt "$o" ] || { [ "$(basename "$f")" = st_core.c ] && [ -n "$(find "$S" -name '*.c' -newer "$o" | head -1)" ]; }; } && { rm -f "$o"; gcc $F -c "$f" -o "$o" & } done; wait
gcc o/*.o -lm -o st_bench || exit 1
[ "$1" = build ] && exit 0
T=$A/dl/emutos-192k-1.4/etos192uk.img
python3 -I "$A/host/demand.py" demand > /dev/null
one() {     # the case's number, its options
    n=$1; shift
    ./st_bench "$T" "$@" > a$n.txt; ./st_bench "$T" "$@" > b$n.txt
    echo "EmuTOS $*: $(grep picture a$n.txt), again $(grep picture b$n.txt); $(tail -2 a$n.txt | head -1)" > r$n.txt
}
one 1 -frames 1500 & one 2 -frames 1500 -mono & i=3
for k in regs sprites lines spectrum bars; do one $i -frames 900 demand/$k.st & i=$((i + 1)); done
wait; cat r[1-7].txt
