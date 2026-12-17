#!/bin/sh
# make_ui.sh: the whole program built for the PC with a scripted finger (host/plat_host.c), its memory checked: into out/ui_test,
# and into out/ui_test_vga with the PicoMite's lettering, for 640 x 480
cd "$(dirname "$0")/.." || exit 1
for v in "" _vga; do
    gcc -O1 -g -Wall -Wextra -fsanitize=address,undefined -Wl,--wrap=smp_note_on,--wrap=smp_note_off,--wrap=smp_mix,--wrap=malloc,--wrap=free -o out/ui_test$v host/plat_host.c src/ui.c src/band.c src/export.c src/mod.c src/gfx.c src/fontdata$v.c src/music.c src/sampler.c -lm || exit 1
done
