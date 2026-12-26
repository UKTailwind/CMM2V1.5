/* main_cmm2.c: Plumb on the Colour Maximite 2 (G2 and G3), by the firmware's services. The picture, sound, keys and mouse are done as
   apps/quake/quake_cmm2.c does them (MIT License there; GPL-2.0 as part of this program, LICENSE).
     RUN "plumb.app"                    play it
     RUN "plumb.app", -auto             the bot plays every room: the same lines as make.py test prints on the PC
     RUN "plumb.app", -auto 16 18       only those rooms
     RUN "plumb.app", -stats            the frames a second, room by room, printed at the end */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmm2.h"
#include "quakedef.h"
#include "engine.h"
#include "game.h"

static cmm2_video v;
static uint64_t start;

/* ---- files and the rest ---- */
int Sys_FileOpenRead(char *path, int *hndl) { int h = cmm2->file_open(path, CMM2_O_READ); *hndl = h < 0 ? -1 : h; return h < 0 ? -1 : cmm2->file_size(h); }
int Sys_FileOpenWrite(char *path) { return cmm2->file_open(path, CMM2_O_WRITE | CMM2_O_CREATE); }
void Sys_FileClose(int h) { cmm2->file_close(h); }
void Sys_FileSeek(int h, int pos) { cmm2->file_seek(h, pos); }
int Sys_FileRead(int h, void *d, int n) { return cmm2->file_read(h, d, n); }
int Sys_FileWrite(int h, void *d, int n) { return cmm2->file_write(h, d, n); }
int Sys_FileTime(char *path) { cmm2_stat st; return cmm2->file_stat(path, &st) == 0 ? 1 : -1; }
void Sys_mkdir(char *path) { cmm2->dir_make(path); }
void Sys_Error(char *error, ...) { va_list a; cmm2->con_screen(1); printf("Plumb: "); va_start(a, error); vprintf(error, a); va_end(a); printf("\n"); exit(1); }
void Sys_HighFPPrecision(void) {}
void Sys_LowFPPrecision(void) {}
double Sys_FloatTime(void) { return (double)(cmm2->micros() - start) / 1000000.0; }

void plat_palette(const uint8_t *rgb) { cmm2->video_palette(0, 256, rgb); }
void plat_print(const char *fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); fflush(stdout); }
int plat_save(const char *name, const void *d, int n) {
    int h = cmm2->file_open(name, CMM2_O_WRITE | CMM2_O_CREATE);
    if(h < 0) return 0;
    n = cmm2->file_write(h, d, n);
    cmm2->file_close(h);
    return n;
}
int plat_load(const char *name, void *d, int n) {
    int h = cmm2->file_open(name, CMM2_O_READ);
    if(h < 0) return 0;
    n = cmm2->file_read(h, d, n);
    cmm2->file_close(h);
    return n;
}

static void show(void) {
    const uint8_t *s = eng_screen;
    uint8_t *d = v.fb;
    for(int i = 0; i < SCR_H; i++, s += SCR_W, d += v.pitch) {
        memcpy(d, s, SCR_W);
        if(v.copies == 2) memcpy(d + v.width, s, SCR_W);
    }
}

/* ---- the sound: Quake mixes at 11,025 Hz into a ring, and the firmware's stream takes it from there ---- */
#define RING 4096
static int16_t ring[RING * 2];
static volatile uint32_t rpos;
static uint32_t rstep;
static void fill(int16_t *buf, uint32_t frames) {
    uint32_t p = rpos;
    for(uint32_t i = 0; i < frames; i++, p += rstep) {
        uint32_t a = (p >> 16) & (RING - 1), b = (a + 1) & (RING - 1);
        int f = (p & 0xFFFF) >> 1, l = ring[2 * a], r = ring[2 * a + 1];
        buf[2 * i] = l + (((ring[2 * b] - l) * f) >> 15);
        buf[2 * i + 1] = r + (((ring[2 * b + 1] - r) * f) >> 15);
    }
    rpos = p;
}
qboolean SNDDMA_Init(void) {
    int rate = cmm2->audio_start(fill);
    shm = &sn;                                                      /* (S_Init reads its speed even without sound) */
    shm->speed = 11025;
    if(rate <= 0) return false;
    rstep = (uint32_t)(((uint64_t)11025 << 16) / rate);
    shm = &sn;
    shm->splitbuffer = 0; shm->samplebits = 16; shm->speed = 11025; shm->channels = 2; shm->samples = RING * 2; shm->samplepos = 0;
    shm->submission_chunk = 1; shm->buffer = (unsigned char *)ring;
    return true;
}
int SNDDMA_GetDMAPos(void) { return shm->samplepos = ((rpos >> 16) & (RING - 1)) * 2; }
void SNDDMA_Submit(void) {}
void SNDDMA_Shutdown(void) { cmm2->audio_stop(); }

/* ---- the mouse, seen to every 2 ms however long a frame takes ---- */
static int movex, movey, buttons, wheel, wheelseen;
static unsigned clicked;
static uint64_t ticked;
void Sys_Tick(void) {
    uint64_t now = cmm2->micros();
    int m[4], cx = SCR_W / 2, cy = SCR_H / 2;
    if(now - ticked < 2000) return;
    ticked = now;
    cmm2->poll();
    if(!cmm2->mouse(m)) return;
    if(m[0] != cx || m[1] != cy) cmm2->mouse_set(cx, cy);
    movex += m[0] - cx;
    movey += m[1] - cy;
    if(m[2] & ~buttons & 1) clicked |= I_ACT;
    if(m[2] & ~buttons & 2) clicked |= I_UNDO;
    if(m[2] & ~buttons & 4) clicked |= I_ESC;
    buttons = m[2];
    if(!wheelseen) { wheelseen = 1; wheel = m[3]; }
    if(m[3] > wheel) clicked |= I_UP;
    if(m[3] < wheel) clicked |= I_DOWN;
    wheel = m[3];
}
void __real_S_ExtraUpdate(void);
void __wrap_S_ExtraUpdate(void) { Sys_Tick(); __real_S_ExtraUpdate(); }

/* ---- the keys, and a USB gamepad ---- */
static int controls(input *in) {
    static int was[6];
    static unsigned padwas;
    int k[7], quit = cmm2->poll();
    unsigned pad = 0;
    memset(in, 0, sizeof *in);
    in->typed = -1;
    cmm2->keys_held(k);
    for(int i = 0; i < 6; i++) {
        int c = k[i], old = 0;
        if(c >= 0xA1 && c <= 0xA4) c = c == 0xA4 ? 0x80 : c - 0x20;      /* (the arrows with Shift held) */
        if(c >= 'A' && c <= 'Z') c += 32;
        k[i] = c;
        if(c == 0) continue;
        for(int j = 0; j < 6; j++) old |= was[j] == c;
        switch(c) {
            case 0x80: in->walk = 1; if(!old) in->press |= I_UP; break;
            case 0x81: in->walk = -1; if(!old) in->press |= I_DOWN; break;
            case 0x82: in->turn = -1; if(!old) in->press |= I_LEFT; break;
            case 0x83: in->turn = 1; if(!old) in->press |= I_RIGHT; break;
            case 'w': in->walk = 1; break;
            case 's': in->walk = -1; break;
            case 'a': case ',': in->side = -1; break;
            case 'd': case '.': in->side = 1; break;
            case 0x88: in->look = 1; break;
            case 0x89: in->look = -1; break;
            case ' ': case 10: case 13: if(!old) in->press |= I_ACT; break;
            case 'u': case 8: if(!old) in->press |= I_UNDO; break;
            case 'r': if(!old) in->press |= I_RESET; break;
            case 27: if(!old) in->press |= I_ESC; break;
            case 9: if(!old) in->press |= I_LEVEL; break;
        }
    }
    memcpy(was, k, sizeof was);
    for(int n = 1; n <= 4; n++) {                                   /* DEVICE(GAMEPAD n, B)'s bits: 0 R, 1 start, 3 select, 4 L, 5 down, 6 right, 7 up, 8 left, 10 x, 11 a, 12 y, 13 b */
        int a[6], b = cmm2->gamepad_axes(n, a);
        if(b < 0) continue;
        #define STICK(x) ((x) > 160 || (x) < 96 ? ((x) - 128) / 127.0f : 0)
        in->side += STICK(a[0]);
        in->walk -= STICK(a[1]);
        in->turn += STICK(a[2]);
        in->look -= STICK(a[3]);
        if(b >> 7 & 1) { in->walk = 1; pad |= I_UP; }
        if(b >> 5 & 1) { in->walk = -1; pad |= I_DOWN; }
        if(b >> 8 & 1) { in->turn = -1; pad |= I_LEFT; }
        if(b >> 6 & 1) { in->turn = 1; pad |= I_RIGHT; }
        if(b >> 11 & 1) pad |= I_ACT;
        if(b >> 13 & 1) pad |= I_UNDO;
        if(b >> 1 & 1) pad |= I_ESC;
        if(b >> 3 & 1) pad |= I_RESET;
    }
    in->press |= (pad & ~padwas) | clicked;
    padwas = pad;
    clicked = 0;
    in->mx = movex; in->my = movey;
    movex = movey = 0;
    if(in->walk > 1) in->walk = 1; if(in->walk < -1) in->walk = -1;
    if(in->side > 1) in->side = 1; if(in->side < -1) in->side = -1;
    return quit;
}

int main(int argc, char **argv) {
    static struct { int frames, late; float secs, longest, load, work; } s[64];  /* -stats: each room's (0, the title) */
    int mb = 5, autos = 0, from = 1, to = 1000, stats = 0, frames = 0, room = 0;
    double then, now, first;
    void *mem;
    start = cmm2->micros();
    cmm2->con_screen(0);
    for(int i = 1; i < argc; i++) {
        if(!strcmp(argv[i], "-auto")) { autos = 1; if(i + 2 < argc && argv[i + 1][0] != '-') { from = atoi(argv[i + 1]); to = atoi(argv[i + 2]); } }
        if(!strcmp(argv[i], "-stats")) stats = 1;
        if(!strcmp(argv[i], "-mem") && i + 1 < argc) mb = atoi(argv[i + 1]);
    }
    if((mem = cmm2->alloc(mb << 20)) == NULL) Sys_Error("no room for %d MB in MMBasic's heap", mb);
    if(cmm2->video_mode(7, 8, &v) < 0 || v.width != SCR_W || v.height != SCR_H) Sys_Error("MODE 7,8 could not be set");
    eng_init(argc, argv, mem, mb << 20);
    if(game_init() == 0) Sys_Error("pak0.pak has no rooms");
    if(autos) game_auto(from < 1 ? 0 : from - 1, to - 1);
    first = then = Sys_FloatTime();
    for(;;) {
        input in;
        if(controls(&in)) break;                                    /* Ctrl-C */
        now = Sys_FloatTime();
        if(frames++) {                                              /* the frame before this one, all of it */
            float t = (float)(now - then);
            int r = game_room() & 63;
            if(r != room) s[r].load = t;                            /* (it read a room from the card) */
            else { s[r].frames++; s[r].secs += t; if(t > 0.020f) s[r].late++; }
            room = r;
        }
        if(!game_frame(now, (float)(now - then), &in, 1)) break;
        then = now;
        now = Sys_FloatTime() - now;                                /* (the drawing; the copy is 0.7 ms more) */
        if(game_room() == room) { s[room].work += (float)now; if(now > s[room].longest) s[room].longest = (float)now; }
        cmm2->video_wait();                                         /* the display's next frame, so that no picture is seen half old */
        show();
    }
    if(stats) {
        printf("plumb: %d frames, %.1f a second with the loading\n", frames, frames / (Sys_FloatTime() - first));
        for(int i = 0; i < 64; i++) if(s[i].frames)
            printf("room %2d: %5d frames, %4.1f a second, %d late; to draw one %.1f ms, at most %.0f; to load %.0f ms\n", i, s[i].frames,
                s[i].frames / s[i].secs, s[i].late, s[i].work * 1000 / s[i].frames, s[i].longest * 1000, s[i].load * 1000);
    }
    if(autos) printf("%d failed\n", game_failed());
    S_Shutdown();
    return 0;
}
