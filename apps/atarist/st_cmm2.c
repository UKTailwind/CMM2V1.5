/* st_cmm2.c: the Atari ST on the CMM2 (make.py; docs/Atari_ST_Plan.md): a plain ST with 1 MB (512 KB to 4 MB), the machine esp32ste's. This file starts it,
   sees to the disks, and has the speed test; st_play.c is the picture and the clock, st_576p.c the 50 Hz screen, st_sound.c the sound,
   st_input.c the keys, mouse, joysticks and disk menu. MIT License, as esp32ste.

       RUN "atarist.app" [, tos.img] [disk.st [disk2.st]] [-c folder] [-mono] [-60] [-ram 512] [-mouse 50] [-nosound] [-stats] [-keys]

   The TOS is the one named, or tos.img, or without that EmuTOS (etos192uk.img or etos192us.img, as it comes); in the current folder or in the
   program's own. .st, .msa, .stx, .dim and .img files go in A: and B: (an .img of a ROM's size is a TOS). -c makes a folder of the card the ST's
   drive C:, its files read and written there; the ST starts from it with no disk in A:. (The whole card is -c "A:/", in quotes: without them
   MMBasic takes away the space after the / and the next option is lost.) With no disk and no folder the disk menu comes up
   first. Ctrl-P saves a picture. The colour screen is 720 x 576 at 50 Hz, a frame of the ST's one of the monitor's; -60 is 640 x 480 at 60 Hz,
   for a monitor that will not take that, or programs that run the ST at 60. -mono is the black and white monitor (640 x 400), -mouse the
   mouse's speed in per cent. -stats reports the speed on the console and -keys what the keyboard, the mouse and the gamepads send.

   Tests: -frames n runs so many frames and reports: with -show on the screen as in play (-all: every row each frame), else as fast as it
   can, with a checksum of the last picture, which is to be the one host/bench.sh's PC build gives. -sound makes each frame's samples too, and
   gives their checksum; -wav file saves them.
   -script file has input in it (script_frame, below). A build with code in the AXI RAM (make.py's AXI) needs the display out of it: the
   speed test changes no mode, so type MODE 8,16 first. -ppm file saves the last picture; in play, the
   screen as it was at the end, the disk menu too. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include "st.h"
#include "st_cmm2.h"
#ifdef HOST_BENCH
static uint64_t micros(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000ull + t.tv_nsec / 1000; }
#else
static uint64_t micros(void) { return cmm2->micros(); }

/* what newlib leaves out. audio.c stores its clock whole for a sound task on the other core; here everything runs in turn, in
   the program (not to be read from an interrupt, which could see half of it) */
void __atomic_store_8(volatile void *p, uint64_t v, int order) { (void)order; *(volatile uint64_t *)p = v; }
uint64_t __atomic_load_8(const volatile void *p, int order) { (void)order; return *(const volatile uint64_t *)p; }
/* floppy.c and gemdos.c date a file by it: the services cannot, so the file keeps the time it was written. (floppy.c did so for an .MSA's
   unpacked copy, which is in memory here: ST_DISKS_IN_RAM) */
struct utimbuf;
int utime(const char *path, const struct utimbuf *t) { (void)path; (void)t; return 0; }
int chmod(const char *path, mode_t mode) { (void)path; (void)mode; return 0; }      /* (Fattrib on drive C: sets nothing) */
#endif

#define BLOCK  100                      /* frames a line of the report */
extern time_t st_clock_base;            /* (acia.c: the clock from here by emulated time, for runs that must match) */
volatile int input_wants;                /* (here: the PC's test has no st_input.c) */
extern int m68ki_pair_count;            /* (m68kcpu.c's compact table: patches/esp32emu/0001) */

#ifndef HOST_BENCH
extern int cmm2_axi_load(void);         /* crt0.c */
extern char __axi_start[], __axi_end[], __itcm_start[], __itcm_end[];

/* the code for the fast memory put there: 0, or what is wrong */
static const char *fast_memory(void) {
    cmm2_target t;
    if(__axi_end == __axi_start && __itcm_end == __itcm_start) return NULL;         /* (a build with none) */
    if(__axi_end - __axi_start > 512 << 10) return "a build with too much for the AXI RAM";
    if(cmm2->gfx_target(&t)) return "the display's place is not known";
    if((uintptr_t)t.fb >> 19 == 0x24000000u >> 19) return "the display is in the AXI RAM: MODE 8,16 first";
    return cmm2_axi_load() ? "the AXI RAM is not free" : NULL;
}
#endif

/* the room on the card, for the ST's Dfree on drive C:. MMBasic tells it of its current drive: a folder on another one has 100 MB, as far as the
   ST knows */
bool st_host_disk_free(const char *path, uint64_t *total, uint64_t *free_bytes) {
    *total = *free_bytes = 100 << 20;
#ifndef HOST_BENCH
    char d[160], t[256];
    if(cmm2->dir_current(d, sizeof(d)) < 0 || toupper((uint8_t)d[0]) != toupper((uint8_t)path[0])) return true;
    if(cmm2->basic_eval("MM.INFO(DISK SIZE)", t) == 0) *total = strtoull(t, NULL, 10);
    if(cmm2->basic_eval("MM.INFO(FREE SPACE)", t) == 0) *free_bytes = strtoull(t, NULL, 10);
#endif
    return true;
}

#ifdef ST_PROFILE
/* A trial build (ST_DEFINES=ST_PROFILE): where the program is, looked at about 100 times a second. The services' two callbacks,
   the sound's (silence) and the display's, interrupt the program and run on MMBasic's stack, so the address it goes on at is
   in the frame the processor put on the program's own (PSP). host/profile.py names the addresses printed at the end */
#define SAMPLES 6000
static uint32_t *sampled;
static volatile int nsampled;
static void sample(void) {
    uint32_t *frame;
    __asm volatile ("mrs %0, psp" : "=r"(frame));
    if(sampled && nsampled < SAMPLES) sampled[nsampled++] = frame[6];
}
static void silence(int16_t *buf, uint32_t frames) { memset(buf, 0, frames * 4); sample(); }
#endif

options_t opt = {.ram_kb = 1024, .mouse = 100};

/* ---- the disks ---- */
static bool ends(const char *s, const char *e) {
    const size_t l = strlen(s), n = strlen(e);
    return l > n && !strcasecmp(s + l - n, e);
}
char disk_error[80];
bool disk_name(const char *n, uint32_t size) {
    if(ends(n, ".img")) return size != 192 << 10 && size != 256 << 10 && size != 512 << 10 && size != 1024 << 10;    /* (those are ROMs) */
    return ends(n, ".st") || ends(n, ".msa") || ends(n, ".stx") || ends(n, ".dim");
}
/* MMBasic counts the card's free space the first time it is asked, 0.6 s on a 4 GB card, and then knows it: asked before the ST runs, as a program
   that asks later (Dfree) would be held up, and its sound with it */
static void count_free(const char *path) { uint64_t t, f; if(path) st_host_disk_free(path, &t, &f); }

void folder_as_c(const char *path) {
    static char now[200];
    if(path) { snprintf(now, sizeof(now), "%s", path); path = now; }
    opt.folder = path;
    count_free(path);
    st_set_hd_folder(path, true);
}
/* ---- a picture ----
   Ctrl-P's: the screen as a .bmp of 24 bits, atarist1.bmp and on, in the current folder. Its rows are kept when it is taken, and written four
   lines (7,680 bytes) after each frame */
int picture_left;
char picture_said[64];
static uint16_t *pic;
static int pic_w, pic_rows, pic_lines;
static FILE *pic_file;
static char pic_name[24];

uint16_t *picture_begin(int width, int rows, int lines) {
    if(picture_left) return NULL;
    free(pic);
    if(!(pic = malloc(width * rows * 2))) { snprintf(picture_said, sizeof(picture_said), "No memory for a picture"); return NULL; }
    pic_w = width; pic_rows = rows; pic_lines = lines;
    picture_left = rows * lines + 1;
    return pic;
}
static void picture_step(void) {
    static char vbuf[8192];
    static uint8_t bgr[832 * 3];
    static int number;
    const int height = pic_rows * pic_lines, size = pic_w * 3 * height;     /* (every width is a multiple of 4: no padding) */
    bool ok = true;
    if(!pic_file) {
        for(int i = 0; i < 8; i++) {            /* (its name: the first number not used; a few looked at in a step) */
            snprintf(pic_name, sizeof(pic_name), "atarist%d.bmp", ++number);
            FILE *f = fopen(pic_name, "rb");
            if(!f) { pic_file = fopen(pic_name, "wb"); break; }
            fclose(f);
            if(i == 7) return;
        }
        const uint32_t h[13] = {54 + size, 0, 54, 40, pic_w, height, 1 | 24 << 16, 0, size, 2835, 2835, 0, 0};
        ok = pic_file && setvbuf(pic_file, vbuf, _IOFBF, sizeof(vbuf)) == 0 && fwrite("BM", 1, 2, pic_file) == 2 && fwrite(h, 1, 52, pic_file) == 52;
    } else if(picture_left > 1) {               /* (from the bottom up) */
        for(int i = 0; ok && i < 4 && picture_left > 1; i++, picture_left--) {
            const uint16_t *s = pic + (picture_left - 2) / pic_lines * pic_w;
            for(int x = 0; x < pic_w; x++) {
                const int r = s[x] >> 11, g = s[x] >> 5 & 63, b = s[x] & 31;
                bgr[3 * x] = b << 3 | b >> 2; bgr[3 * x + 1] = g << 2 | g >> 4; bgr[3 * x + 2] = r << 3 | r >> 2;
            }
            ok = fwrite(bgr, 3, pic_w, pic_file) == (size_t)pic_w;
        }
    } else {
        ok = fclose(pic_file) == 0;
        pic_file = NULL;
        picture_left = 0;
        if(ok) snprintf(picture_said, sizeof(picture_said), "Picture saved: %s", pic_name);
    }
    if(!ok) {
        if(pic_file) fclose(pic_file);
        pic_file = NULL;
        picture_left = 0;
        remove(pic_name);
        number--;
        snprintf(picture_said, sizeof(picture_said), "The card would not take %s", pic_name);
    }
    if(!picture_left) { free(pic); pic = NULL; printf("atarist: %s\n", picture_said); }
}

uint32_t disk_most;
/* What the ST wrote goes to the card a little after each frame (st_floppy_step: 16 sectors, or 2 tracks packed; the two disks by turns), so
   that none waits long and the sound goes on: a .st's sectors from a fifth of a second after the last write, or a second after the first of
   many; an .msa, which is packed and written whole, from a second after the last. What is left as a disk comes out goes then. If the card
   will not take it, again each second */
void disks_frame(void) {
    static uint32_t seen[2];
    static int first, quiet[2], waiting[2], going[2];   /* frames since the last write, and since the first not yet saved (0: none) */
    bool done = false;
    first ^= 1;
    for(int k = 0; k < 2; k++) {
        const int i = k ^ first;
        const uint32_t now = st_floppy_changes(i);
        if(now != seen[i]) {
            seen[i] = now; quiet[i] = 0;
            if(!now) waiting[i] = going[i] = 0;         /* (another disk: the last one was saved as it came out) */
            else if(!waiting[i]) waiting[i] = 1;
        } else if(quiet[i] < 1000) quiet[i]++;
        if(waiting[i] && !going[i]) {
            waiting[i]++;
            going[i] = ends(st_floppy_path(i), ".msa") ? quiet[i] >= 50 && waiting[i] > 50 : quiet[i] >= 10 || waiting[i] > 50;
        }
        if(!going[i] || done) continue;
        done = true;
        const uint64_t t = micros();
        const int r = st_floppy_step(i);
        const uint32_t us = (uint32_t)(micros() - t);
        if(us > disk_most) disk_most = us;
        if(r > 0) continue;
        going[i] = 0;
        waiting[i] = r < 0;
        if(r < 0) {
            quiet[i] = 0;
            snprintf(disk_error, sizeof(disk_error), "%c: cannot be written to the card: do not turn off", 'A' + i);
            printf("atarist: %s\n", disk_error);
        } else disk_error[0] = 0;
    }
    if(!done && picture_left) picture_step();
}

/* ---- the picture ---- */
static uint16_t line[832 + 32];
static uint32_t picture_sum(const char *ppm) {
    st_screen_mode_t m;
    uint32_t sum = 2166136261u;
    FILE *f = ppm ? fopen(ppm, "wb") : NULL;
    st_get_screen_mode(&m);
    if(f) fprintf(f, "P6\n%d %d\n255\n", m.width, m.height);
    for(int y = 0; y < m.height; y++) {
        st_render_line_rgb565(y, line);
        for(int x = 0; x < m.width; x++) {
            sum = (sum ^ line[x]) * 16777619u;
            if(f) { putc((line[x] >> 11) << 3, f); putc(((line[x] >> 5) & 63) << 2, f); putc((line[x] & 31) << 3, f); }
        }
    }
    if(f) fclose(f);
    return sum;
}

#ifndef HOST_BENCH
static void page_picture(const cmm2_video *v, const char *ppm) {        /* the screen as a file */
    static uint8_t rgb[720 * 3];
    FILE *f = fopen(ppm, "wb");
    if(!f) { printf("atarist: cannot make %s\n", ppm); return; }
    fprintf(f, "P6\n%d %d\n255\n", (int)v->width, (int)v->height);
    for(uint32_t y = 0; y < v->height; y++) {
        const uint16_t *p = (const uint16_t *)(v->fb + y * v->pitch);
        for(uint32_t x = 0; x < v->width; x++) { rgb[3 * x] = p[x] >> 11 << 3; rgb[3 * x + 1] = (p[x] >> 5 & 63) << 2; rgb[3 * x + 2] = (p[x] & 31) << 3; }
        fwrite(rgb, 3, v->width, f);
    }
    fclose(f);
}
#endif

/* ---- a test's input ----
   A line of the script: a frame, then what comes before it is run, one of
       k 1C 1       a key down (1) or up (0), by the ST's scancode          t text      typed, \n Return
       m 5 -3 1     the mouse's move and its buttons (1 left, 2 right)      j 1 81      joystick port 1's state
       d 0 name     a disk into A: (0) or B: (1); - for the name: out       r           the ST started again
       c folder     the folder as drive C: and a new start; -: none
       p [name]     the picture's checksum, and the picture into a file      s           Ctrl-P's picture */
static char *script_at;
static int script_next = -1;
static void script_word(void) {
    while(*script_at && isspace((unsigned char)*script_at)) script_at++;
    script_next = *script_at ? strtol(script_at, &script_at, 10) : -1;
}
static bool script_open(const char *name) {
    FILE *f = fopen(name, "rb");
    char *s = calloc(1, 32768);
    if(!f || !s) return false;
    fread(s, 1, 32767, f);
    fclose(f);
    script_at = s;
    script_word();
    return true;
}
void script_frame(int n) {
    while(script_next >= 0 && script_next <= n) {
        char l[160], *p = l;
        int k = 0;
        while(*script_at && *script_at != '\n') { if(*script_at != '\r' && k < (int)sizeof(l) - 1) l[k++] = *script_at; script_at++; }
        l[k] = 0;
        while(*p == ' ') p++;
        const char what = *p;
        if(what) p++;
        while(*p == ' ') p++;
        char *a = p;
        if(what == 'k') { int c = strtol(a, &a, 16); st_ikbd_key((uint8_t)c, strtol(a, &a, 10) != 0); }
        else if(what == 'm') { int x = strtol(a, &a, 10), y = strtol(a, &a, 10), b = strtol(a, &a, 10); st_ikbd_mouse(x, y, b & 1, b & 2); }
        else if(what == 'j') { int port = strtol(a, &a, 10); st_ikbd_joystick(port, (uint8_t)strtol(a, &a, 16)); }
        else if(what == 't') {
            char *o = a;
            for(const char *q = a; *q; q++) { if(q[0] == '\\' && q[1] == 'n') { *o++ = '\n'; q++; } else *o++ = *q; }
            *o = 0;
            st_type(a);
        } else if(what == 'd') {
            const int d = strtol(a, &a, 10) & 1;
            while(*a == ' ') a++;
            if(*a == '-') st_floppy_eject(d);
            else if(!st_floppy_insert(d, a)) printf("script: cannot use %s\n", a);
        } else if(what == 'c') folder_as_c(*a == '-' ? NULL : a);
        else if(what == 'r') st_reset();
        else if(what == 's') input_wants |= WANT_PICTURE;
        else if(what == 'p') printf("frame %d picture %08lX %s\n", n, (unsigned long)picture_sum(*a ? a : NULL), a);
        else if(what && what != '#') printf("script: what is %c?\n", what);
        script_word();
    }
}

#ifdef HOST_BENCH
#define PLAY false
#else
#define PLAY (opt.show || !opt.frames)
#endif

/* a test's samples: their checksum, and with -wav a file of them */
static uint32_t wave_sum = 2166136261u, wave_n;
static FILE *wave;
static void wave_header(uint32_t n) {
    struct { char riff[4]; uint32_t size; char wave[8]; uint32_t fsize; uint16_t kind, ch; uint32_t rate, bytes; uint16_t align, bits; char data[4]; uint32_t dsize; } h =
        {"RIFF", 36 + n * 2, "WAVEfmt ", 16, 1, 1, 44100, 88200, 2, 16, "data", n * 2};
    memcpy(h.riff, "RIFF", 4);
    fwrite(&h, 1, 44, wave);
}
static void wave_frame(void) {
    const int16_t *s, *s2;
    int more, n = sound_new(&s, &more, &s2);
    for(int part = 0; part < 2; part++, s = s2, n = more) {
        for(int i = 0; i < n; i++) wave_sum = (wave_sum ^ (uint16_t)s[i]) * 16777619u;
        if(wave) fwrite(s, 2, n, wave);
        wave_n += n;
    }
}

/* the TOS: the one named, or tos.img, or else EmuTOS under the names it comes with; in the current folder, or in the program's own */
static FILE *open_tos(const char *self) {
    static const char *const names[] = {"tos.img", "etos192uk.img", "etos192us.img"};
    static char path[300];
    const char *s = strrchr(self, '/');
    const int folder = s ? (int)(s - self) + 1 : 0;
    for(int i = 0; i < (opt.tos ? 1 : 3); i++) {
        const char *name = opt.tos ? opt.tos : names[i];
        for(int k = 0; k < (folder && name[1] != ':' && name[0] != '/' ? 2 : 1); k++) {
            snprintf(path, sizeof(path), "%.*s%s", k ? folder : 0, self, name);
            FILE *f = fopen(path, "rb");
            if(!f) continue;
            if(i) printf("atarist: no tos.img, so EmuTOS: %s\n", path);
            opt.tos = path;
            return f;
        }
    }
    if(opt.tos) printf("atarist: no %s\n", opt.tos);
    else printf("atarist: it needs an ST's TOS beside it: tos.img, 192 KB (Atari's 1.0 to 1.04), or EmuTOS's etos192uk.img\n");
    return NULL;
}

static const char *full_path(const char *p) {   /* a name as given, in full: the menu's names are */
#ifndef HOST_BENCH
    char d[160], *s;
    if(p[0] && p[1] != ':' && cmm2->dir_current(d, sizeof(d)) >= 0 && (s = malloc(strlen(d) + strlen(p) + 2))) {
        if(p[0] == '/') sprintf(s, "%.2s%s", d, p);
        else sprintf(s, "%s%s%s", d, d[strlen(d) - 1] == '/' ? "" : "/", p);
        return s;
    }
#endif
    return p;
}

static const char *folder_name(const char *p) {                     /* a folder in full, NULL if there is none */
    char was[300], *is = malloc(300);
    if(!is || !getcwd(was, sizeof(was)) || chdir(p)) return NULL;
    const char *r = getcwd(is, 300);
    return chdir(was) ? NULL : r;
}

static uint8_t *ram(uint32_t n) {                /* the ST's memory: more than 1 MB from MMBasic's, so that the program's own 8 has room for the disks */
#ifndef HOST_BENCH
    if(n > 1 << 20) return cmm2->alloc(n);
#endif
    return calloc(1, n);
}

static int atari(int argc, char **argv) {
    const char *more = NULL;
    bool quiet = false;
    struct stat s;
    for(int i = 1; i < argc; i++) {
        const char *a = argv[i];
        const bool val = i + 1 < argc;
        if(!strcmp(a, "-frames") && val) opt.frames = atoi(argv[++i]);
        else if(!strcmp(a, "-ppm") && val) opt.ppm = argv[++i];
        else if(!strcmp(a, "-script") && val) opt.script = argv[++i];
        else if(!strcmp(a, "-ram") && val) opt.ram_kb = atoi(argv[++i]);
        else if(!strcmp(a, "-mouse") && val) opt.mouse = atoi(argv[++i]);
        else if(!strcmp(a, "-c") && val) {
            if(!(opt.folder = folder_name(argv[++i]))) { printf("atarist: no folder %s\n", argv[i]); return 1; }
        } else if(!strcmp(a, "-mono")) opt.mono = true;
        else if(!strcmp(a, "-60")) opt.hz60 = true;
        else if(!strcmp(a, "-sound")) opt.sound = true;
        else if(!strcmp(a, "-nosound")) quiet = true;
        else if(!strcmp(a, "-wav") && val) opt.wav = argv[++i];
        else if(!strcmp(a, "-show")) opt.show = true;
        else if(!strcmp(a, "-all")) opt.all = true;
        else if(!strcmp(a, "-stats")) opt.stats = true;
        else if(!strcmp(a, "-keys")) opt.keys = true;
        else if(a[0] == '-') { printf("atarist: what is %s?\n", a); return 1; }
        else if(disk_name(a, stat(a, &s) ? 192 << 10 : s.st_size)) {
            if(!opt.disk[0]) opt.disk[0] = full_path(a);
            else if(!opt.disk[1]) opt.disk[1] = full_path(a);
            else more = a;
        } else opt.tos = a;
    }
    if(more) { printf("atarist: two drives, so no room for %s: change disks with F11\n", more); return 1; }
    if(opt.ram_kb != 512 && opt.ram_kb != 1024 && opt.ram_kb != 2048 && opt.ram_kb != 4096) { printf("atarist: -ram 512, 1024, 2048 or 4096\n"); return 1; }
    const bool play = PLAY;
    FILE *f = open_tos(argc ? argv[0] : "");    /* (before the mode is changed) */
    if(!f) return 1;
#ifndef HOST_BENCH
    cmm2_video v;
    if(play) {                                  /* (first: its page out of the AXI RAM) */
        const int mode = opt.mono ? 19 : opt.hz60 ? 8 : 1;
        if(cmm2->video_mode(mode, 16, &v) < 0) { printf("atarist: MODE %d,16 refused\n", mode); return 1; }
        if(opt.mono && (v.width != 720 || v.height != 400)) { printf("atarist: this firmware's MODE 19 is not 720 x 400\n"); return 1; }
        if(mode == 1 && !screen_576p(&v)) { printf("atarist: no 720 x 576 at 50 Hz here: try -60\n"); return 1; }
        cmm2->con_screen(0);
        for(uint32_t y = 0; y < v.height; y++) memset(v.fb + y * v.pitch, 0, v.width * 2);
    }
    const char *wrong = fast_memory();
    if(wrong) { printf("atarist: %s\n", wrong); return 1; }
    if(opt.frames) printf("AXI RAM %lu bytes, ITCM %lu\n", (unsigned long)(__axi_end - __axi_start), (unsigned long)(__itcm_end - __itcm_start));
#endif
    uint8_t *tos = malloc(256 << 10);
    size_t size = tos ? fread(tos, 1, 256 << 10, f) : 0;
    fclose(f);
    st_config_t c = { .ram = ram(opt.ram_kb << 10), .ram_size = opt.ram_kb << 10, .tos = tos, .tos_size = size, .rom = malloc(256 << 10),
                      .monitor = opt.mono ? ST_MONITOR_MONO : ST_MONITOR_COLOR, .start_resolution = -1, .model = ST_MODEL_ST,
                      .hd_path = opt.folder, .hd_boot = true };
    if(!c.ram || !tos || !c.rom) { printf("atarist: not enough memory\n"); return 1; }
    count_free(opt.folder);
    st_show_borders(!opt.hz60);                 /* (576p has room for them) */
    /* a test: the same time at every start, as what the TOS does with it moves the programs' phase. In play the clock is MMBasic's */
    if(opt.frames) st_clock_base = 1798200000;
#ifdef HOST_BENCH
    setenv("TZ", "UTC0", 1); tzset();
#endif
#ifndef HOST_BENCH
    if(play && !quiet && !sound_start(true)) printf("atarist: no sound (%d)\n", sound_rate);
#endif
#ifdef HOST_BENCH
    extern FILE *sound_log;
    if(opt.wav) { char l[300]; snprintf(l, sizeof(l), "%s.log", opt.wav); sound_log = fopen(l, "w"); }
#endif
    if(!play && (opt.sound || opt.wav)) { opt.sound = true; if(!sound_start(false)) return 1; }
    if(!st_init(&c)) { printf("atarist: %s is not a TOS it can use (%u bytes)\n", opt.tos, (unsigned)size); return 1; }
    if(opt.script && !script_open(opt.script)) { printf("atarist: no %s\n", opt.script); return 1; }
    for(int i = 0; i < 2; i++) if(opt.disk[i] && !st_floppy_insert(i, opt.disk[i])) { printf("atarist: cannot use %s\n", opt.disk[i]); return 1; }
    if(opt.frames) printf("68000: %d pairs of handler and cycles\n", m68ki_pair_count);

#ifndef HOST_BENCH
    if(play) {
        const int e = st_play(&v);
        sound_stop();
        if(opt.ppm) page_picture(&v, opt.ppm);
        while(picture_left) picture_step();
        for(int i = 0; i < 2; i++) st_floppy_eject(i);          /* (what the ST wrote last put in its file) */
        return e;
    }
#endif
    if(opt.wav && (wave = fopen(opt.wav, "wb"))) wave_header(0);
    uint64_t run = 0, draw = 0, noise = 0, most = 0;
    st_screen_mode_t m = {0};
    for(int n = 1; n <= opt.frames; n++) {
#ifdef ST_PROFILE
        if(n == 301) { sampled = malloc(SAMPLES * sizeof(*sampled)); cmm2->audio_start(silence); cmm2->frame_hook(sample); }
#endif
        script_frame(n);
        uint64_t t0 = micros();
        st_run_frame();
        disks_frame();
        uint64_t t1 = micros();
        st_get_screen_mode(&m);
        for(int y = 0; y < m.height; y++) st_render_line_rgb565(y, line);
        uint64_t t2 = micros();
        if(input_wants & WANT_PICTURE) {
            uint16_t *to = picture_begin(m.width, m.height, 1);
            input_wants = 0;
            for(int y = 0; to && y < m.height; y++) { st_render_line_rgb565(y, line); memcpy(to + y * m.width, line, m.width * 2); }
        }
        if(opt.sound) sound_frame();
        uint64_t t3 = micros();
        if(opt.sound) wave_frame();
        run += t1 - t0; draw += t2 - t1; noise += t3 - t2;
        if(t3 - t0 > most) most = t3 - t0;
        if(n % BLOCK == 0 || n == opt.frames) {
            int k = n % BLOCK ? n % BLOCK : BLOCK;
            printf("%5d: %dx%d %d Hz  run %lu us, lines %lu, sound %lu, worst in all %lu\n", n, m.width, m.height, m.hz, (unsigned long)(run / k),
                   (unsigned long)(draw / k), (unsigned long)(noise / k), (unsigned long)most);
            run = draw = noise = most = 0;
        }
    }
#ifdef ST_PROFILE
    cmm2->frame_hook(NULL); cmm2->audio_stop();
    printf("samples %d\n", nsampled);
    for(int i = 0; i < nsampled; i++) printf("%lx%c", (unsigned long)sampled[i], i % 12 == 11 ? '\n' : ' ');
    printf("\n");
#endif
    printf("picture %08lX\n", (unsigned long)picture_sum(opt.ppm));
    if(opt.sound) printf("sound %08lX, %lu samples\n", (unsigned long)wave_sum, (unsigned long)wave_n);
    if(wave) { rewind(wave); wave_header(wave_n); fclose(wave); }
    while(picture_left) picture_step();
    for(int i = 0; i < 2; i++) st_floppy_eject(i);
    return 0;
}

int main(int argc, char **argv) {
    const int e = atari(argc, argv);
#ifndef HOST_BENCH
    /* However it ended. The AXI RAM is MMBasic's page in most modes, and must be uncached again: left as cmm2_axi_load made it, what MMBasic
       drew at the prompt reached the screen late and in pieces until a reset (reported 27 Dec 2026). The sound's and the frame's callbacks
       are code in that RAM, so they stop first */
    cmm2->frame_hook(NULL);
    cmm2->audio_stop();
    while(cmm2->dma2d_busy()) { }
    cmm2_axi_unload();
    screen_back();
#endif
    return e;
}
