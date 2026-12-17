/* plat_host.c: plat.h on a PC, for the tests: the fingers, the mouse and the keys come from a script, the screen goes to PPM
   files, and time is the script's own, so that each run is the same. MIT License, as cmm2img.h.
     ui_test FOLDER < SCRIPT          tap X Y | press X Y | move X Y | lift | mouse X Y B | wheel N | type TEXT | key CODE | wait MS |
                                      mark | until MS (since the mark) | down X Y | up (these two take no time) |
                                      shot FILE | sound FILE (all that is heard, to a WAV) | stats
   With NOTES=FILE every note given to the mixer is listed there: its sample, channel, note and loudness (0: its end).
   With G1=1 it is a G1, as main.c and plat_big have it, and with SIZE=640x480 a PicoMite. With ROOM=KB the program has only so much memory to ask for, as on the real thing. */
#include "../src/band.h"
#include "../src/plat.h"
#include "../src/sampler.h"
#include "../src/ui.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int W, H;

/* what the mixer is told (the linker's --wrap) */
static FILE *notes;
static uint32_t mixed;
void __real_smp_note_on(int ch, int note, int vel);
void __real_smp_note_off(int ch, int note);
void __real_smp_mix(int16_t *buf, int n);
void __wrap_smp_note_on(int ch, int note, int vel) { if(notes) fprintf(notes, "%u %d %d %d\n", mixed, ch, note, vel); __real_smp_note_on(ch, note, vel); }
void __wrap_smp_note_off(int ch, int note) { if(notes) fprintf(notes, "%u %d %d 0\n", mixed, ch, note); __real_smp_note_off(ch, note); }
void __wrap_smp_mix(int16_t *buf, int n) { mixed += n; __real_smp_mix(buf, n); }

/* and a limit to the memory */
static size_t room, taken, most;
static struct { void *p; size_t n; } lent[4000];
static int nlent;
void *__real_malloc(size_t n);
void __real_free(void *p);
void *__wrap_malloc(size_t n) {
    if(room && taken + n > room) return NULL;
    void *p = __real_malloc(n);
    if(p && nlent < 4000) { lent[nlent].p = p; lent[nlent++].n = n; taken += n; if(taken > most) most = taken; }
    return p;
}
void __wrap_free(void *p) {
    for(int i = 0; p && i < nlent; i++) if(lent[i].p == p) { taken -= lent[i].n; lent[i] = lent[--nlent]; break; }
    __real_free(p);
}

static uint8_t *screen, pal[768];
static uint64_t us;
static void (*fill)(int16_t *, uint32_t);
static int16_t *heard;
static uint32_t nheard;
static pointer_t pt;
static int keyq[200], nkeys, copied;

int plat_start(int mode, void (*f)(int16_t *, uint32_t)) { (void)mode; W = 1024; H = 600; if(getenv("SIZE")) sscanf(getenv("SIZE"), "%dx%d", &W, &H); screen = calloc(1, W * H); fill = f; heard = __real_malloc(4 * 44118 * 400); return 44118; }
void plat_stop(void) {}
static void pass(uint64_t t) {                          /* time goes by, and the sound is made for it */
    us += t;
    while(fill && (uint64_t)nheard * 1000000 / 44118 < us && nheard + 1024 < 44118u * 400) { fill(heard + 2 * nheard, 1024); nheard += 1024; }
}
int plat_poll(void) { pass(4000); return 0; }
uint64_t plat_us(void) { return us; }
void plat_wait(int t) { pass(t); }
void plat_palette(const uint8_t *rgb) { memcpy(pal, rgb, 768); }
void plat_copy(const uint8_t *src, int pitch, int x, int y, int w, int h) {
    if(x < 0 || y < 0 || x + w > W || y + h > H || (x | y | w | h) & 1) { printf("a bad copy: %d %d %d %d\n", x, y, w, h); exit(1); }
    for(int j = 0; j < h; j++) memcpy(screen + (y + j) * W + x, src + j * pitch, w);
    copied += w * h;
}
void plat_lock(void) {}
void plat_unlock(void) {}
int plat_key(void) { if(!nkeys) return -1; int k = keyq[0]; memmove(keyq, keyq + 1, --nkeys * sizeof(int)); return k; }
int plat_big(void) { return getenv("G1") == NULL; }
int plat_voices(void) { return plat_big() || W == 640 ? 64 : 32; }
int plat_strays(void) { return W == 640 ? 8 : 0; }       /* (as plat_pico.c) */
static int by_name(const void *a, const void *b) { return strcmp(a, b); }
int plat_files(const char *folder, const char *ext, char (*name)[32], int most) {
    DIR *d = opendir(folder);
    struct dirent *e;
    int n = 0;
    while(d && (e = readdir(d)) != NULL && n < most) {
        char *dot = strstr(e->d_name, ext);
        if(dot && dot - e->d_name < 32) { memset(name[n], 0, 32); memcpy(name[n++], e->d_name, dot - e->d_name); }
    }
    if(d) closedir(d);
    qsort(name, n, 32, by_name);
    return n;
}
void plat_pointer(pointer_t *p) { *p = pt; }

static int steps(int ms) { uint64_t end = us + ms * 1000ull; do if(ui_step()) return 1; while(us < end); return 0; }
int main(int argc, char **argv) {
    char line[300], what[20], arg[200];
    int rate = plat_start(18, band_fill), x, y, b, left = 0;
    uint64_t mark = 0;
    if(argc < 2) return 1;
    if(getenv("NOTES")) notes = fopen(getenv("NOTES"), "w");
    if(getenv("ROOM")) room = atoi(getenv("ROOM")) * 1024;
    band_init(rate, plat_voices(), argv[1]);
    if(ui_start(argv[1])) return 2;
    while(!left && fgets(line, sizeof(line), stdin)) {
        what[0] = arg[0] = 0;
        sscanf(line, "%19s %199[^\n]", what, arg);
        if(!strcmp(what, "tap") && sscanf(arg, "%d %d", &x, &y) == 2) { pt.x = x; pt.y = y; pt.down = 1; pt.mouse = 0; left |= steps(40); pt.down = 0; left |= steps(60); }
        else if(!strcmp(what, "press") && sscanf(arg, "%d %d", &x, &y) == 2) { pt.x = x; pt.y = y; pt.down = 1; pt.mouse = 0; left |= steps(40); }
        else if(!strcmp(what, "move") && sscanf(arg, "%d %d", &x, &y) == 2) { pt.x = x; pt.y = y; left |= steps(30); }
        else if(!strcmp(what, "lift")) { pt.down = 0; left |= steps(40); }
        else if(!strcmp(what, "mouse") && sscanf(arg, "%d %d %d", &x, &y, &b) == 3) { pt.x = x; pt.y = y; pt.down = b & 1; pt.right = b >> 1; pt.mouse = 1; left |= steps(40); }
        else if(!strcmp(what, "wheel")) { pt.wheel += atoi(arg); left |= steps(20); }
        else if(!strcmp(what, "type")) { for(char *c = arg; *c; c++) keyq[nkeys++] = *c; left |= steps(20); }
        else if(!strcmp(what, "key")) { keyq[nkeys++] = strtol(arg, NULL, 0); left |= steps(20); }
        else if(!strcmp(what, "wait")) left |= steps(atoi(arg));
        else if(!strcmp(what, "mark")) mark = us;
        else if(!strcmp(what, "until")) { while(!left && us < mark + atoi(arg) * 1000ull) left |= ui_step(); }
        else if(!strcmp(what, "down") && sscanf(arg, "%d %d", &x, &y) == 2) { pt.x = x; pt.y = y; pt.down = 1; pt.mouse = 0; }
        else if(!strcmp(what, "up")) pt.down = 0;
        else if(!strcmp(what, "shot")) {
            FILE *f = fopen(arg, "wb");
            if(!f) return 3;
            fprintf(f, "P6 %d %d 255\n", W, H);
            for(int i = 0; i < W * H; i++) fwrite(pal + 3 * screen[i], 1, 3, f);
            fclose(f);
        } else if(!strcmp(what, "sound")) {
            uint32_t h[11] = {0x46464952, 36 + nheard * 4, 0x45564157, 0x20746D66, 16, 0x00020001, 44118, 44118 * 4, 0x00100004, 0x61746164, nheard * 4};
            FILE *f = fopen(arg, "wb");
            if(!f) return 3;
            fwrite(h, 4, 11, f); fwrite(heard, 4, nheard, f);
            fclose(f);
        } else if(!strcmp(what, "stats")) printf("%.1f s, %lu notes, %lu stolen, %d playing, copied %d KB, %d KB of memory\n", us / 1e6, (unsigned long)smp_stat.notes, (unsigned long)smp_stat.stolen, band_playing(), copied / 1024, (int)(most / 1024));
        else if(what[0] && what[0] != '#') printf("what is %s?\n", line);
    }
    if(notes) fclose(notes);
    if(left) printf("it left\n");
    return 0;
}
