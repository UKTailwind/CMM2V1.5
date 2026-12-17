#!/bin/sh
# make_host.sh: the player and its mixer built for the PC (in WSL or any Linux), into out/play. With
# CHECK="-g -fsanitize=address,undefined" in the environment its memory use is checked as it runs (and ASAN_OPTIONS=detect_leaks=0)
cd "$(dirname "$0")/.." && gcc -O2 -Wall -Wextra -DHOST $CHECK -o out/play src/play.c src/sampler.c src/music.c -lm
