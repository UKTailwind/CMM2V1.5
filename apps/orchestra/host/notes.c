/* notes.c: the notes the C arranger makes, printed for host/check_arrange.py: notes SONG.txt STYLE.txt LEVEL TAKE.
   MIT License, as cmm2img.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/music.h"
static char *load(const char *f) {
    FILE *h = fopen(f, "rb");
    char *p = calloc(1, 200000);
    if(h == NULL || fread(p, 1, 199999, h) == 0) exit(1);
    fclose(h);
    return p;
}
static void on(int part, int32_t t, int note, int vel) { printf("on %d %d %d %d\n", part, (int)t, note, vel); }
static void off(int part, int32_t t, int note) { printf("off %d %d %d\n", part, (int)t, note); }
int main(int argc, char **argv) {
    static song_t s, again;
    static style_t st;
    static arranger a;
    char error[100], *out = malloc(100000), *out2 = malloc(100000);
    if(argc < 5) return 1;
    if(style_read(&st, load(argv[2]), error)) { printf("error %s\n", error); return 0; }
    if(song_read(&s, load(argv[1]), error)) { printf("error %s\n", error); return 0; }
    if(atoi(argv[4]) > 0) s.take = atoi(argv[4]);
    song_write(&s, out, 100000);                        /* (written and read again, it must be the same song) */
    strcpy(out2, out);
    if(song_read(&again, out2, error)) { printf("error again: %s\n%s\n", error, out); return 0; }
    if(memcmp(&s, &again, sizeof(s))) { printf("error: not the same song after writing it\n%s\n", out); return 0; }
    a.song = &again; a.style = &st; a.on = on; a.off = off;
    for(int i = 0; i < MAXPARTS; i++) a.level[i] = !strcmp(argv[3], "simple") ? SIMPLE : !strcmp(argv[3], "busy") ? BUSY : NORMAL;
    arr_order(&a, -1);
    arr_start(&a);
    for(int k = 0; k < a.nsteps; k++) arr_bar(&a, k);
    arr_end(&a, a.nsteps);
    return 0;
}
