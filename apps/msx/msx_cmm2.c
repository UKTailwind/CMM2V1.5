/* msx_cmm2.c: esp32msx's MSX and MSX2 (its components/msx, which is built as it is but for patches/0001) on the Colour Maximite 2, by the
   loader's services (Peter, 15 Dec 2026): what its board files and its esp32emu do on an ESP32.

   - The display: the machine draws its picture, border included, 576 x 240 in RGB565, each of the 256 pixels of most screens as two. Those
     screens are shown in MODE 7,16, 320 x 240, one pixel each; the ones with 512 pixels a line or 80 columns (SCREEN 6, SCREEN 7 and SCREEN 0
     at WIDTH 80) in MODE 8, 640 x 480, each line twice: in 16 bits, or on a G1, whose display memory it does not fit, in 8 (RGB332). The mode
     changes when the MSX has kept to the other kind of screen for a few frames. A finished frame that has changed is copied to one of two
     pictures, and that goes to the page by the DMA2D at the start of the display's blanking, so it is never shown half drawn.
   - The sound: the machine's, 31,960 samples a second, through a ring to the firmware's sound stream, at its rate by a phase step, trimmed to
     hold the ring's level; the clock paces the machine, at its own 59.9 or 50.2 frames a second.
   - The keyboard: what is on the key is what the MSX gets, in any OPTION USBKEYBOARD layout, as on the C64 and the CPC: a key that makes a
     character becomes the MSX's key for it (the international layout), with its SHIFT as that needs; letters go with the Shift held. F1-F5 are
     the MSX's, F6-F10 its SHIFT with them; Esc, Tab, Caps Lock, Insert, Delete, Home, Backspace and the arrows as they are; End or Pause its
     STOP, Page Up SELECT, the left Alt GRAPH, the right CODE. F11 makes the arrows the joystick, F12 opens the menu. Ctrl+Alt+End leaves.
   - The gamepads: the first two are the MSX's joysticks 1 and 2, with Start the space bar and Select Esc.
   - The serial console types too: characters as they are, its arrows, F1-F5; Ctrl-C the MSX's CTRL+STOP, Ctrl-^ the menu, Ctrl-\ the screen as
     text, Ctrl-T the page as msx.bmp, Ctrl-] leaves.
   - The BIOS: the user's own in the folder it is started in (msx.rom; msx2.rom and msx2ext.rom; disk.rom; nextor.rom), and without them C-BIOS,
     which is built in and runs cartridges, and many disks' programs, but has no BASIC.

   RUN "msx.app", -stats prints the frames a second, the time to spare, the sound ring and the stack every 5 s. */
#include <dirent.h>
#include <malloc.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "cmm2.h"
#include "msx_internal.h"
#include "emudbg.h"

extern const uint8_t cbios_main1[], cbios_logo1[], cbios_main2[], cbios_logo2[], cbios_sub[], cbios_disk[];

const emudbg_arch_t emudbg_arch_z80;            /* (esp32emu's debugger is not built) */

/* psg.c's queue between its two tasks is one task's here: the M7 has no 64-bit atomic load, and needs none */
uint64_t msx_load64(const volatile void *p, int order) __asm("__atomic_load_8");
void msx_store64(volatile void *p, uint64_t v, int order) __asm("__atomic_store_8");
uint64_t msx_load64(const volatile void *p, int order) { (void)order; return *(const volatile uint64_t *)p; }
void msx_store64(volatile void *p, uint64_t v, int order) { (void)order; *(volatile uint64_t *)p = v; }

static bool has_arg(const char *a) {
    for(int i = 1; i < cmm2_start->argc; i++) if(strcasecmp(cmm2_start->argv[i], a) == 0) return true;
    return false;
}

/* ---- the display ---- */
#define FRAME_W MSX_SCREEN_WIDTH                /* 576 x 240: 32 pixels of border each side of 512 */
#define FRAME_H MSX_SCREEN_HEIGHT
#define WIDE_W 640
#define WIDE_X ((WIDE_W - FRAME_W) / 2)
#define NARROW_W 320
#define NARROW_X ((NARROW_W - FRAME_W / 2) / 2)
static uint16_t frame[FRAME_W * FRAME_H] __attribute__((aligned(32)));
static uint16_t pic[2][WIDE_W * FRAME_H] __attribute__((aligned(32)));   /* (or bytes, where the page has 8 bits) */
static int pic_now;                             /* the one last shown */
static const void *volatile ready;              /* a picture to go to the page at the next blanking */
static cmm2_video screen;
static bool wide;                               /* MODE 8, else MODE 7 */
static uint32_t row_bytes, copy_pitch;          /* a picture's row; the page's, from a line to the next but one */

/* in PendSV, at the start of each frame's blanking: the picture to the page, each line twice */
static void frame_show(void) {
    const void *s = ready;
    if(s == NULL) return;
    ready = NULL;
    cmm2->dma2d_copy(s, row_bytes, screen.fb, copy_pitch, row_bytes, FRAME_H);
    cmm2->dma2d_copy(s, row_bytes, screen.fb + copy_pitch / 2, copy_pitch, row_bytes, FRAME_H);
}

static int display_mode(bool w) {
    ready = NULL;
    cmm2->frame_hook(NULL);
    while(cmm2->dma2d_busy()) { }
    if(!w) {
        if(cmm2->video_mode(7, 16, &screen) < 0) return -1;
    } else if(cmm2->video_mode(8, 16, &screen) < 0) {   /* (a G1) */
        uint8_t rgb[256 * 3];
        if(cmm2->video_mode(8, 8, &screen) < 0) return -1;
        for(int i = 0; i < 256; i++) {
            rgb[i * 3] = (i >> 5) * 255 / 7;
            rgb[i * 3 + 1] = (i >> 2 & 7) * 255 / 7;
            rgb[i * 3 + 2] = (i & 3) * 255 / 3;
        }
        cmm2->video_palette(0, 256, rgb);
    }
    wide = w;
    row_bytes = screen.width * screen.bpp / 8;
    copy_pitch = screen.copies == 2 ? screen.pitch : screen.pitch * 2;
    memset(pic, 0, sizeof(pic));
    ready = pic[0];
    cmm2->frame_hook(frame_show);
    return 0;
}

static inline uint8_t to332(uint16_t c) { return (c >> 8 & 0xE0) | (c >> 6 & 0x1C) | (c >> 3 & 3); }

/* the machine's frame to the other picture, the border carried out to the page's sides, and that one shown */
static void picture(void) {
    pic_now ^= 1;
    for(int y = 0; y < FRAME_H; y++) {
        const uint16_t *s = frame + y * FRAME_W;
        if(!wide) {
            uint16_t *d = pic[pic_now] + y * NARROW_W;
            for(int x = 0; x < NARROW_X; x++) d[x] = s[0];
            for(int x = 0; x < FRAME_W / 2; x++) d[NARROW_X + x] = s[x * 2];
            for(int x = NARROW_X + FRAME_W / 2; x < NARROW_W; x++) d[x] = s[FRAME_W - 1];
        } else if(screen.bpp == 16) {
            uint16_t *d = pic[pic_now] + y * WIDE_W;
            for(int x = 0; x < WIDE_X; x++) d[x] = s[0];
            memcpy(d + WIDE_X, s, FRAME_W * 2);
            for(int x = WIDE_X + FRAME_W; x < WIDE_W; x++) d[x] = s[FRAME_W - 1];
        } else {
            uint8_t *d = (uint8_t *)pic[pic_now] + y * WIDE_W;
            memset(d, to332(s[0]), WIDE_X);
            for(int x = 0; x < FRAME_W; x++) d[WIDE_X + x] = to332(s[x]);
            memset(d + WIDE_X + FRAME_W, to332(s[FRAME_W - 1]), WIDE_X);
        }
    }
    ready = pic[pic_now];
}

/* after each frame: the display's mode, when the MSX's screen has been of the other kind for a while, and the picture if it has changed */
#define MODE_FRAMES 8
static void show(void) {
    static uint32_t shown;
    static int other;
    int m = vdp_mode();
    bool w = m == 0x09 || m == 0x10 || m == 0x14;   /* TEXT2, GRAPHIC5 and 6: SCREEN 0 at 80 columns, 6 and 7 */
    bool force = false;
    if(w == wide) other = 0;
    else if(++other >= MODE_FRAMES) {
        other = 0;
        if(display_mode(w) < 0) display_mode(!w);
        force = true;
    }
    if(msx_screen_signature() != shown || force) {
        shown = msx_screen_signature();
        picture();
    }
}

/* ---- the sound ---- */
#define RING 8192                               /* a power of 2 */
#define RING_LEVEL 2000                         /* samples, 63 ms: a stream buffer of 1024 at 44.1 kHz is 742 of them, a frame 533 or 637 */
#define RING_FULL 6000
static int16_t ring[RING];
static volatile uint32_t ring_in, ring_out;
static uint32_t ring_phase, ring_step, underruns;
static int audio_on;
static volatile bool held;                      /* (the menu: the machine stopped, its last level held) */

/* in PendSV: no services. The ring held at RING_LEVEL by trimming the step, by up to 1% (the C64's) */
static void fill(int16_t *buf, uint32_t frames) {
    static bool playing;
    static int32_t smooth = RING_LEVEL << 4;
    static int16_t a, b;                        /* the sample now and the next: between them by the phase */
    uint32_t out = ring_out, in = ring_in, ph = ring_phase, level = in - out;
    smooth += (int32_t)level - (smooth >> 4);
    int32_t err = (smooth >> 4) - RING_LEVEL;
    if(err > RING_LEVEL) err = RING_LEVEL;
    if(err < -RING_LEVEL) err = -RING_LEVEL;
    uint32_t step = ring_step + (int32_t)(((int64_t)ring_step * err) / (RING_LEVEL * 100));
    if(held) playing = false;
    else if(!playing && level >= RING_LEVEL) playing = true;
    while(frames--) {
        if(playing) {
            ph += step;
            while(ph >= 0x10000) {
                ph -= 0x10000;
                a = b;
                if(out == in) { playing = false; underruns++; break; }
                b = ring[out++ & (RING - 1)];
            }
        }
        int16_t v = a + (int16_t)(((int32_t)(b - a) * (int32_t)(ph & 0xFFFF)) >> 16);
        *buf++ = v;
        *buf++ = v;
    }
    ring_out = out;
    ring_phase = ph & 0xFFFF;
}

static void audio_setup(void) {
    int r = cmm2->audio_start(fill);
    if(r < 0) {
        audio_on = -1;
        printf("msx: no sound (the firmware's stream could not start: %d)\n", r);
        return;
    }
    audio_on = 1;
    ring_step = (uint32_t)(((uint64_t)MSX_AUDIO_HZ << 16) / (uint32_t)r);
}

static void audio_frame(void) {
    int16_t s[2 * 256];
    int n;
    uint32_t in = ring_in;
    while((n = msx_audio_render(s, 256)) > 0)
        if(audio_on > 0)
            for(int i = 0; i < n && in - ring_out < RING_FULL; i++) ring[in++ & (RING - 1)] = s[i * 2];
    ring_in = in;
}

/* ---- the keyboard ---- */
static bool key_is[MSX_KEY_COUNT], key_was[MSX_KEY_COUNT];
static bool arrows_joy;                         /* (F11) the arrows as joystick 1, the space bar and the left Alt its triggers */
static bool menu_wanted, usb_held;

/* the keys of no character, by their USB usages; F6-F10 are SHIFT with F1-F5 */
static int key_place(uint8_t h, int *shift) {
    static const struct { uint8_t h, key; } keys[] = {
        { 0x28, MSX_KEY_RETURN }, { 0x58, MSX_KEY_RETURN }, { 0x29, MSX_KEY_ESC }, { 0x2A, MSX_KEY_BS }, { 0x2B, MSX_KEY_TAB },
        { 0x2C, MSX_KEY_SPACE }, { 0x39, MSX_KEY_CAPS }, { 0x49, MSX_KEY_INS }, { 0x4A, MSX_KEY_HOME }, { 0x4B, MSX_KEY_SELECT },
        { 0x4C, MSX_KEY_DEL }, { 0x4D, MSX_KEY_STOP }, { 0x48, MSX_KEY_STOP }, { 0x4F, MSX_KEY_RIGHT }, { 0x50, MSX_KEY_LEFT },
        { 0x51, MSX_KEY_DOWN }, { 0x52, MSX_KEY_UP } };
    static const uint8_t fkey[5] = { MSX_KEY_F1, MSX_KEY_F2, MSX_KEY_F3, MSX_KEY_F4, MSX_KEY_F5 };
    *shift = -1;
    if(h >= 0x3A && h <= 0x3E) return fkey[h - 0x3A];
    if(h >= 0x3F && h <= 0x43) { *shift = 1; return fkey[h - 0x3F]; }
    for(unsigned i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) if(keys[i].h == h) return keys[i].key;
    return -1;
}

static bool in_report(const uint8_t *r, uint8_t h) {
    for(int i = 2; i < 8; i++) if(r[i] == h) return true;
    return false;
}

/* is h a key that types a character (the main block's, the keypad's)? */
static bool by_character(uint8_t h) {
    return (h >= 0x04 && h <= 0x27) || (h >= 0x2D && h <= 0x38) || h == 0x64 || (h >= 0x54 && h <= 0x63 && h != 0x58);
}

/* the MSX key for USB key h, whose character in the firmware's layout is c, and in shift whether that takes SHIFT (1), not (0), or as held
   (-1: letters). With Ctrl or Alt held a key goes by its place: a letter, a digit, and the rest as a US keyboard has them */
static int key_char(uint8_t h, int c, bool by_place, int *shift) {
    static const char digit[] = "1234567890", punct[] = "-=[]\\\\;'`,./";
    bool s;
    int k;
    *shift = -1;
    if(h >= 0x04 && h <= 0x1D) return msx_ascii_key((char)('a' + h - 0x04), &s);
    if(by_place || c < 33 || c > 126) {
        if(h >= 0x1E && h <= 0x27) return msx_ascii_key(digit[h - 0x1E], &s);
        if(h >= 0x2D && h <= 0x38) return msx_ascii_key(punct[h - 0x2D], &s);
        return -1;
    }
    k = msx_ascii_key((char)c, &s);
    *shift = s;
    return k;
}

static uint8_t arrow_joy;                       /* joystick 1's bits from the arrows */
static void usb_keys(void) {
    static uint8_t prev[8];
    static int8_t key_of[256], shift_of[256];
    uint8_t r[8];
    int keys[7], total = 0, force = -1;
    memset(r, 0, sizeof(r));
    cmm2->keys_raw(r);
    cmm2->keys_held(keys);
    for(int i = 2; i < 8 && r[i]; i++) total++;
    usb_held = total != 0;
    if((r[0] & 0x11) && (r[0] & 0x44) && (in_report(r, 0x4D) || in_report(r, 0x59))) exit(0);   /* Ctrl+Alt+End (the keypad's too) */
    arrow_joy = 0;
    for(int i = 0; i < total; i++) {
        uint8_t h = r[2 + i];
        if(!in_report(prev, h)) {               /* (decided as it goes down: a Shift let go first changes nothing) */
            int s = -1;
            if(h == 0x45) menu_wanted = true;
            if(h == 0x44) { arrows_joy = !arrows_joy; printf("msx: the arrows are %s\n", arrows_joy ? "joystick 1" : "the cursor keys"); }
            key_of[h] = by_character(h) ? key_char(h, keys[total - 1 - i], (r[0] & 0x15) != 0, &s) : key_place(h, &s);
            shift_of[h] = s;
        }
        if(arrows_joy && (h >= 0x4F && h <= 0x52)) { arrow_joy |= h == 0x52 ? 1 : h == 0x51 ? 2 : h == 0x50 ? 4 : 8; continue; }
        if(arrows_joy && h == 0x2C) arrow_joy |= 16;
        if(key_of[h] >= 0) key_is[key_of[h]] = true;
        if(shift_of[h] >= 0) force = shift_of[h];
    }
    if(arrows_joy && (r[0] & 0x04)) arrow_joy |= 32;
    if(force < 0 ? (r[0] & 0x22) != 0 : force) key_is[MSX_KEY_SHIFT] = true;
    if(r[0] & 0x11) key_is[MSX_KEY_CTRL] = true;
    if(r[0] & 0x04) key_is[MSX_KEY_GRAPH] = true;
    if((r[0] & 0x40) && force < 0) key_is[MSX_KEY_CODE] = true;   /* (AltGr made a character: it is not CODE) */
    memcpy(prev, r, sizeof(prev));
}

/* the gamepads: DEVICE(GAMEPAD n, B)'s bitmap, as the C64's */
#define SLOTS 8
#define STICK 64
static void gamepads(void) {
    int n = 0;
    uint8_t joy[2] = { arrow_joy, 0 };
    for(int slot = 1; slot <= SLOTS && n < 2; slot++) {
        int x = 128, y = 128, b = cmm2->gamepad(slot, &x, &y);
        if(b < 0) continue;
        uint8_t j = (b >> 7 & 1) | (b >> 5 & 1) << 1 | (b >> 8 & 1) << 2 | (b >> 6 & 1) << 3;   /* up, down, left, right */
        if(y < 128 - STICK) j |= 1;
        if(y > 128 + STICK) j |= 2;
        if(x < 128 - STICK) j |= 4;
        if(x > 128 + STICK) j |= 8;
        if(b & (1 << 11 | 1 << 13)) j |= 16;    /* a/circle, b/cross: trigger A */
        if(b & (1 << 10 | 1 << 12)) j |= 32;    /* x/triangle, y/square: trigger B */
        if(b & 1 << 1) key_is[MSX_KEY_SPACE] = true;   /* start */
        if(b & 1 << 3) key_is[MSX_KEY_ESC] = true;     /* select */
        joy[n++] |= j;
    }
    msx_joystick(1, joy[0]);
    msx_joystick(2, joy[1]);
}

/* the serial console's keys that are not characters: each held for a few frames */
static int tap_key = -1, tap_key2 = -1, tap_left;
static void tap(int k, int k2) { tap_key = k; tap_key2 = k2; tap_left = 4; }

static void screen_text(void);
static void screenshot(void);
static bool in_menu;
static int menu_console;                        /* (the menu's key from the console) */

static void console_keys(void) {
    static bool quiet;
    bool ok = !usb_held && quiet;               /* (a key of the keyboard's reaches the console too: the C64's) */
    int c;
    quiet = !usb_held;
    if(cmm2->break_take() && ok && !in_menu) tap(MSX_KEY_CTRL, MSX_KEY_STOP);   /* (the keyboard's Ctrl-C is CTRL and C) */
    while((c = cmm2->con_getc()) >= 0) {
        char t[2] = { (char)c, 0 };
        if(!ok) continue;
        if(c == 0x1D) exit(0);
        if(c == 0x14) { screenshot(); continue; }
        if(c == 0x1E) { menu_wanted = true; continue; }
        if(in_menu) { menu_console = c; return; }
        if(c == 0x1C) { screen_text(); continue; }
        if(c >= 0x80 && c <= 0x83) tap(c == 0x80 ? MSX_KEY_UP : c == 0x81 ? MSX_KEY_DOWN : c == 0x82 ? MSX_KEY_LEFT : MSX_KEY_RIGHT, -1);
        else if(c >= 0x91 && c <= 0x95) {
            static const uint8_t fkey[5] = { MSX_KEY_F1, MSX_KEY_F2, MSX_KEY_F3, MSX_KEY_F4, MSX_KEY_F5 };
            tap(fkey[c - 0x91], -1);
        } else if(c < 0x80) msx_type(t);
    }
}

/* each frame: the devices seen to, and the keys that have changed given to the machine */
static void input(void) {
    cmm2->poll();
    memset(key_is, 0, sizeof(key_is));
    usb_keys();
    console_keys();
    if(tap_left > 0) {
        tap_left--;
        if(tap_key >= 0) key_is[tap_key] = true;
        if(tap_key2 >= 0) key_is[tap_key2] = true;
    }
    if(in_menu) return;
    gamepads();
    for(int k = 0; k < MSX_KEY_COUNT; k++) if(key_is[k] != key_was[k]) msx_key(k, key_is[k]);
    memcpy(key_was, key_is, sizeof(key_was));
}

static void keys_up(void) {
    for(int k = 0; k < MSX_KEY_COUNT; k++) if(key_was[k]) msx_key(k, false);
    memset(key_was, 0, sizeof(key_was));
}

/* the text of SCREEN 0 (40 or 80 columns) or SCREEN 1 (32), as esp32msx's host_main.c prints it */
static void screen_text(void) {
    int m = vdp_mode(), cols = m == 0x01 ? 40 : m == 0x09 ? 80 : 32;
    uint32_t nt = m == 0x09 ? (vdp_reg(2) & 0x7C) << 10 : (vdp_reg(2) & 0x7F) << 10;
    printf("msx: mode %02X, frame %lu, PC %04X\n", m, (unsigned long)msx.frames, z80.pc.w);
    for(int row = 0; row < 24; row++) {
        char s[81];
        for(int c = 0; c < cols; c++) {
            uint8_t ch = vdp_peek(nt + row * cols + c);
            s[c] = ch >= 32 && ch < 127 ? (char)ch : ch ? '.' : ' ';
        }
        s[cols] = 0;
        printf("|%s|\n", s);
    }
}

/* Ctrl-T on the serial console: the display's page itself, as msx.bmp, 24 bits a pixel */
static void screenshot(void) {
    int w = screen.width, h = FRAME_H, row = (w * 3 + 3) & ~3;
    uint32_t size = 54 + row * h, v;
    uint8_t hd[54] = { 'B', 'M' }, *line = calloc(1, row);
    FILE *f = fopen("msx.bmp", "wb");
    if(f == NULL || line == NULL) { if(f) fclose(f); free(line); return; }
    memcpy(hd + 2, &size, 4);
    v = 54; memcpy(hd + 10, &v, 4);
    v = 40; memcpy(hd + 14, &v, 4);
    memcpy(hd + 18, &w, 4); memcpy(hd + 22, &h, 4);
    hd[26] = 1; hd[28] = 24;
    fwrite(hd, 1, sizeof(hd), f);
    for(int y = h - 1; y >= 0; y--) {
        const uint8_t *s = screen.fb + y * copy_pitch;
        for(int x = 0; x < w; x++) {
            if(screen.bpp == 16) {
                uint16_t c = ((const uint16_t *)s)[x];
                line[x * 3] = (c & 31) << 3; line[x * 3 + 1] = (c >> 5 & 63) << 2; line[x * 3 + 2] = (c >> 11) << 3;
            } else {
                line[x * 3] = (s[x] & 3) * 85; line[x * 3 + 1] = (s[x] >> 2 & 7) * 36; line[x * 3 + 2] = (s[x] >> 5) * 36;
            }
        }
        fwrite(line, 1, row, f);
    }
    fclose(f);
    free(line);
    printf("msx: msx.bmp, %d x %d, %d bits\n", w, h, (int)screen.bpp);
}

/* ---- the machine ---- */
static uint8_t *own_bios1, *own_bios2, *own_sub, *own_disk, *own_nextor;   /* the user's ROMs, from the folder */
static int model = -1;                          /* MSX_MODEL_..., -1: by the ROMs there are */
static int hz;                                  /* 50, 60, or 0: the BIOS's */
static bool force_cbios, no_drives;
static uint32_t ram_kb = 512;
static uint8_t *ram, *vram;
static const uint8_t *bios_now;                 /* (the menu's letters are in it) */

static uint8_t *load_rom(const char *const *names, uint32_t size) {
    for(; *names; names++) {
        FILE *f = fopen(*names, "rb");
        if(f == NULL) continue;
        uint8_t *b = malloc(size);
        bool ok = b && fread(b, 1, size, f) == size;
        fclose(f);
        if(ok) { printf("msx: %s\n", *names); return b; }
        free(b);
        printf("msx: %s is not %lu bytes long: not used\n", *names, (unsigned long)size);
    }
    return NULL;
}

static void load_roms(void) {
    static const char *const bios1[] = { "msx.rom", NULL }, *const bios2[] = { "msx2.rom", NULL },
                      *const sub[] = { "msx2ext.rom", NULL }, *const disk[] = { "disk.rom", NULL }, *const nextor[] = { "nextor.rom", NULL };
    own_bios1 = load_rom(bios1, 0x8000);
    own_bios2 = load_rom(bios2, 0x8000);
    own_sub = load_rom(sub, 0x4000);
    own_disk = load_rom(disk, 0x4000);
    own_nextor = load_rom(nextor, 0x20000);
}

static bool machine_start(void) {
    msx_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    if(model < 0) model = own_bios2 && own_sub ? MSX_MODEL_MSX2 : own_bios1 && !force_cbios ? MSX_MODEL_MSX1 : MSX_MODEL_MSX2;
    cfg.model = model;
    bool own = !force_cbios && (model == MSX_MODEL_MSX2 ? own_bios2 && own_sub : own_bios1 != NULL);
    if(own) {
        cfg.bios = model == MSX_MODEL_MSX2 ? own_bios2 : own_bios1;
        cfg.sub_rom = own_sub;
        cfg.disk_rom = own_disk;
        cfg.nextor = own_nextor;
    } else {
        cfg.bios = model == MSX_MODEL_MSX2 ? cbios_main2 : cbios_main1;
        cfg.logo = model == MSX_MODEL_MSX2 ? cbios_logo2 : cbios_logo1;
        cfg.sub_rom = cbios_sub;
        cfg.disk_rom = cbios_disk;
        cfg.disk_national = true;
    }
    if(no_drives) cfg.disk_rom = NULL;
    cfg.hz50 = hz ? hz == 50 : (cfg.bios[0x2B] & 0x80) != 0;
    cfg.ram_kb = ram_kb;
    cfg.ram = ram;
    cfg.vram = vram;
    cfg.frame = frame;
    bios_now = cfg.bios;
    if(!msx_init(&cfg)) return false;
    printf("msx: %s, %s, %d Hz%s%s\n", model == MSX_MODEL_MSX2 ? "MSX2" : "MSX", own ? "your BIOS" : "C-BIOS", msx_screen_hz(),
           msx_cart_type() ? ", cartridge " : "", msx_cart_type() ? msx_cart_type() : "");
    return true;
}

static void disks_back(void) {                  /* (at the end: what the MSX wrote, into the files) */
    if(!msx_floppy_flush()) printf("msx: a disk could not be written back\n");
    msx_hd_flush();
}

/* ---- the menu (F12; Ctrl-^ on the console), in the BIOS's own letters over the MSX's picture, which stops meanwhile ---- */
#define M_COLS 36
#define M_ROWS 22
#define LIST_ROWS 17
enum { C_BG = 0x0010, C_FG = 0xEF7D, C_SEL = 0x03C0, C_DIM = 0x9CF5 };   /* RGB565 */
enum { P_MAIN, P_CART, P_DISKA, P_DISKB };
enum { R_CART, R_DISKA, R_DISKB, R_MODEL, R_HZ, R_JOY, R_RESET, R_EXIT, R_N };
static int page, sel, top;
static char msg[M_COLS + 1], where[128];
static char **items;
static int nitems, nspecial;

static const char *base_name(const char *p) {
    const char *s = p ? strrchr(p, '/') : NULL;
    return s ? s + 1 : p ? p : "(none)";
}

static void dot(int x, int y, uint16_t c) {     /* a pixel of the 320 x 240 the menu is drawn in */
    if(!wide) pic[pic_now][y * NARROW_W + x] = c;
    else if(screen.bpp == 16) pic[pic_now][y * WIDE_W + x * 2] = pic[pic_now][y * WIDE_W + x * 2 + 1] = c;
    else { uint8_t *d = (uint8_t *)pic[pic_now] + y * WIDE_W + x * 2; d[0] = d[1] = to332(c); }
}

static void menu_text(int row, const char *t, uint16_t fg, uint16_t bg) {
    const uint8_t *font = bios_now + ((bios_now[4] | bios_now[5] << 8) & 0x7FFF);   /* ($0004: where the BIOS's character set is) */
    int x0 = (320 - M_COLS * 8) / 2, y0 = (240 - M_ROWS * 10) / 2 + row * 10, n = strlen(t);
    for(int c = 0; c < M_COLS; c++) {
        const uint8_t *g = font + (uint8_t)(c < n ? t[c] : ' ') * 8;
        for(int r = -1; r < 9; r++) for(int x = 0; x < 8; x++) dot(x0 + c * 8 + x, y0 + 1 + r, r >= 0 && r < 8 && (g[r] & 0x80 >> x) ? fg : bg);
    }
}

static void row_text(int row, char *t, uint16_t *fg, uint16_t *bg) {
    static const char *const titles[] = { " MSX", " Cartridge", " Drive A", " Drive B" };
    *fg = C_FG; *bg = C_BG; t[0] = 0;
    if(row == 0) { snprintf(t, M_COLS + 1, "%s%s%.24s", titles[page], page ? "  " : "", page ? where : ""); return; }
    if(row == M_ROWS - 2) { snprintf(t, M_COLS + 1, " %.35s", msg); return; }
    if(row == M_ROWS - 1) { *fg = C_DIM; snprintf(t, M_COLS + 1, page ? " Enter chooses, Esc goes back" : " Arrows, Enter, Esc: the MSX"); return; }
    int i = row - 2;
    if(i < 0 || i >= LIST_ROWS) return;
    if(page == P_MAIN) {
        if(i >= R_N) return;
        switch(i) {
        case R_CART: snprintf(t, M_COLS + 1, " Cartridge  %.23s", base_name(msx_cart_path())); break;
        case R_DISKA: snprintf(t, M_COLS + 1, " Drive A    %.23s", base_name(msx_floppy_path(0))); break;
        case R_DISKB: snprintf(t, M_COLS + 1, " Drive B    %.23s", base_name(msx_floppy_path(1))); break;
        case R_MODEL: snprintf(t, M_COLS + 1, " Machine    < %s >", model == MSX_MODEL_MSX2 ? "MSX2" : "MSX"); break;
        case R_HZ: snprintf(t, M_COLS + 1, " Video      < %s >", hz == 0 ? "the BIOS's" : hz == 50 ? "50 Hz" : "60 Hz"); break;
        case R_JOY: snprintf(t, M_COLS + 1, " Arrow keys < %s >", arrows_joy ? "joystick 1" : "cursor keys"); break;
        case R_RESET: snprintf(t, M_COLS + 1, " Reset"); break;
        case R_EXIT: snprintf(t, M_COLS + 1, " Exit to MMBasic"); break;
        }
        if(i == sel) *bg = C_SEL;
        return;
    }
    i += top;
    if(i >= nitems) return;
    snprintf(t, M_COLS + 1, " %.34s", items[i]);
    if(i < nspecial) *fg = C_DIM;
    if(i == sel) { *bg = C_SEL; *fg = C_FG; }
}

static void menu_draw(void) {
    for(int row = 0; row < M_ROWS; row++) {
        char t[M_COLS + 2];
        uint16_t fg, bg;
        row_text(row, t, &fg, &bg);
        menu_text(row, t, fg, bg);
    }
    ready = pic[pic_now];
}

static void menu_print(void) {                  /* (Ctrl-\ on the console while it is open) */
    for(int row = 0; row < M_ROWS; row++) {
        char t[M_COLS + 2];
        uint16_t fg, bg;
        row_text(row, t, &fg, &bg);
        printf("%c%-*s|\n", bg == C_SEL ? '>' : '|', M_COLS, t);
    }
}

static void items_free(void) {
    for(int i = 0; i < nitems; i++) free(items[i]);
    free(items);
    items = NULL;
    nitems = nspecial = 0;
}

static void item_add(const char *s) {
    static int cap;
    if(items == NULL) cap = 0;
    if(nitems == cap) items = realloc(items, (cap = cap ? cap * 2 : 32) * sizeof(char *));
    items[nitems++] = strdup(s);
}

static int by_name(const void *a, const void *b) {   /* (folders, whose names are in <>, first) */
    const char *x = *(char *const *)a, *y = *(char *const *)b;
    return (*x == '<') != (*y == '<') ? (*x == '<' ? -1 : 1) : strcasecmp(x, y);
}

static bool ends(const char *name, const char *list) {
    const char *d = strrchr(name, '.');
    char e[8];
    if(d == NULL || strlen(d) > 5) return false;
    snprintf(e, sizeof(e), "%s ", d);
    for(; *list; list++) if(strncasecmp(list, e, strlen(e)) == 0) return true;
    return false;
}

static void list_folder(void) {
    items_free();
    if(page == P_CART) item_add("(no cartridge)");
    else { item_add("(empty the drive)"); item_add("(a new blank disk)"); }
    nspecial = nitems;
    DIR *d = opendir(where[0] ? where : ".");
    struct dirent *e;
    while(d && (e = readdir(d)) != NULL && nitems < 1000) {
        char path[256], n[96];
        struct stat st;
        if(e->d_name[0] == '.') continue;
        snprintf(path, sizeof(path), "%s%s%s", where, where[0] ? "/" : "", e->d_name);
        if(ends(e->d_name, page == P_CART ? ".rom .mx1 .mx2 " : ".dsk .di1 .di2 ")) item_add(e->d_name);
        else if(strchr(e->d_name, '.') == NULL && stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
            snprintf(n, sizeof(n), "<%.90s>", e->d_name);
            item_add(n);
        }
    }
    if(d) closedir(d);
    if(where[0]) item_add("<..>");
    qsort(items + nspecial, nitems - nspecial, sizeof(char *), by_name);
    sel = nitems > nspecial ? nspecial : 0;
    top = 0;
}

static void go(int p) { page = p; sel = top = 0; msg[0] = 0; if(p) list_folder(); else items_free(); }

static bool new_disk(char *name, size_t n) {
    for(int i = 1; i < 100; i++) {
        snprintf(name, n, "%s%sDISK%02d.dsk", where, where[0] ? "/" : "", i);
        if(access(name, F_OK) != 0) return msx_floppy_create(name, 737280);
    }
    return false;
}

/* true: the menu is done with */
static bool choose(int dir) {
    if(page == P_MAIN) {
        switch(sel) {
        case R_CART: if(!dir) go(P_CART); return false;
        case R_DISKA: if(!dir) go(P_DISKA); return false;
        case R_DISKB: if(!dir) go(P_DISKB); return false;
        case R_MODEL: model = model == MSX_MODEL_MSX2 ? MSX_MODEL_MSX1 : MSX_MODEL_MSX2; machine_start(); return false;
        case R_HZ: hz = hz == 0 ? 50 : hz == 50 ? 60 : 0; machine_start(); return false;
        case R_JOY: arrows_joy = !arrows_joy; return false;
        case R_RESET: if(!dir) { machine_start(); return true; } return false;
        case R_EXIT: if(!dir) exit(0); return false;
        }
        return false;
    }
    if(dir || sel >= nitems) return false;
    char path[256];
    int drive = page - P_DISKA, p = page;
    const char *f = items[sel];
    if(sel >= nspecial && f[0] == '<') {        /* a folder, or the one above */
        if(strcmp(f, "<..>") == 0) { char *s = strrchr(where, '/'); if(s) *s = 0; else where[0] = 0; }
        else snprintf(where + strlen(where), sizeof(where) - strlen(where), "%s%.*s", where[0] ? "/" : "", (int)strlen(f) - 2, f + 1);
        list_folder();
        return false;
    }
    snprintf(path, sizeof(path), "%s%s%s", where, where[0] ? "/" : "", f);
    if(p == P_CART) {
        if(sel == 0) msx_cart_eject();
        else if(!msx_cart_insert(path)) { snprintf(msg, sizeof(msg), "It could not be loaded"); return false; }
        machine_start();                        /* (a cartridge goes in with the power off) */
        return true;
    }
    bool ok = true;
    if(sel == 0) msx_floppy_eject(drive);
    else {
        if(sel == 1) ok = new_disk(path, sizeof(path));
        if(ok) ok = msx_floppy_insert(drive, path);
    }
    go(P_MAIN);
    sel = R_DISKA + drive;
    snprintf(msg, sizeof(msg), !ok ? "It could not be loaded" : "");
    return false;
}

static void menu(void) {
    static uint8_t prev[8];
    bool done = false, dirty = true;
    in_menu = true;
    held = true;
    keys_up();
    disks_back();
    picture();
    go(P_MAIN);
    cmm2->keys_raw(prev);                       /* (the key that opened it) */
    menu_wanted = false;
    while(!done) {
        enum { NONE, UP, DOWN, LEFT, RIGHT, ENTER, ESC, PGUP, PGDN } k = NONE;
        uint8_t r[8];
        if(dirty) { menu_draw(); dirty = false; }
        cmm2->delay_us(15000);
        menu_console = -1;
        input();
        if(menu_wanted) { menu_wanted = false; break; }
        cmm2->keys_raw(r);
        for(int i = 2; i < 8; i++) {
            if(r[i] == 0 || in_report(prev, r[i])) continue;
            switch(r[i]) {
            case 0x52: k = UP; break; case 0x51: k = DOWN; break; case 0x50: k = LEFT; break; case 0x4F: k = RIGHT; break;
            case 0x28: case 0x58: k = ENTER; break; case 0x29: k = ESC; break; case 0x4B: k = PGUP; break; case 0x4E: k = PGDN; break;
            }
        }
        memcpy(prev, r, sizeof(prev));
        switch(menu_console) {
        case 0x80: case 0x10: k = UP; break; case 0x81: case 0x0E: k = DOWN; break; case 0x82: case 0x02: k = LEFT; break;
        case 0x83: case 0x06: k = RIGHT; break; case '\r': case '\n': k = ENTER; break; case 0x1B: k = ESC; break;
        case 0x1C: menu_print(); break;
        }
        if(k == NONE) continue;
        int n = page == P_MAIN ? R_N : nitems;
        if(k == UP && sel > 0) sel--;
        else if(k == DOWN && sel < n - 1) sel++;
        else if(k == PGUP) sel = sel > LIST_ROWS ? sel - LIST_ROWS : 0;
        else if(k == PGDN) sel = sel + LIST_ROWS < n ? sel + LIST_ROWS : n - 1;
        else if(k == ESC) { if(page == P_MAIN) done = true; else { int s = page - P_CART; go(P_MAIN); sel = s; } }
        else if(k == ENTER) done = choose(0);
        else if(k == LEFT || k == RIGHT) done = choose(k == LEFT ? -1 : 1);
        if(sel < top) top = sel;
        if(sel >= top + LIST_ROWS) top = sel - LIST_ROWS + 1;
        dirty = true;
    }
    items_free();
    picture();                                  /* (the MSX's picture again, without it) */
    in_menu = false;
    held = false;
}

/* ---- -stats ---- */
static uint32_t *stack_floor, stack_top;
static void stack_paint(void) {                 /* (the stack is the last STACK_BYTES, make.py's, of the program's area) */
    uint32_t sp;
    __asm volatile("mov %0, sp" : "=r"(sp));
    stack_floor = (uint32_t *)((sp - STACK_BYTES + 1024) & ~7u);
    stack_top = sp;
    for(uint32_t *p = stack_floor; (uint32_t)p < sp - 256; p++) *p = 0x5AA5C33Cu;
}
static uint32_t stack_used(void) {
    uint32_t *p = stack_floor;
    if(!p) return 0;
    while(*p == 0x5AA5C33Cu) p++;
    return stack_top - (uint32_t)p;
}

/* ---- main ---- */
static void arguments(void) {
    int drive = 0;
    for(int i = 1; i < cmm2_start->argc; i++) {
        const char *a = cmm2_start->argv[i];
        if(strcasecmp(a, "-msx1") == 0) model = MSX_MODEL_MSX1;
        else if(strcasecmp(a, "-msx2") == 0) model = MSX_MODEL_MSX2;
        else if(strcmp(a, "-50") == 0) hz = 50;
        else if(strcmp(a, "-60") == 0) hz = 60;
        else if(strcasecmp(a, "-cbios") == 0) force_cbios = true;
        else if(strcasecmp(a, "-nodisk") == 0) no_drives = true;
        else if(strcasecmp(a, "-joy") == 0) arrows_joy = true;
        else if(strcasecmp(a, "-hd") == 0 && i + 1 < cmm2_start->argc) {
            if(!msx_hd_insert(cmm2_start->argv[++i])) printf("msx: %s: no such hard disk\n", cmm2_start->argv[i]);
        } else if(a[0] != '-') {
            bool ok;
            if(ends(a, ".dsk .di1 .di2 ")) ok = drive < 2 && msx_floppy_insert(drive++, a);
            else ok = msx_cart_insert(a);
            if(!ok) printf("msx: %s could not be loaded\n", a);
        }
    }
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    bool stats = has_arg("-stats");
    if(stats) stack_paint();
    ram = malloc(ram_kb * 1024);
    vram = malloc(VRAM_SIZE);
    if(ram == NULL || vram == NULL) { fprintf(stderr, "msx: not enough memory\n"); return 1; }
    arguments();
    load_roms();
    msx_audio_enable(true);
    if(!machine_start()) { fprintf(stderr, "msx: the machine could not be made\n"); return 1; }
    if(display_mode(false) < 0) { fprintf(stderr, "msx: cannot set MODE 7,16\n"); return 1; }
    cmm2->con_screen(0);                        /* (its messages to the serial console alone) */
    atexit(disks_back);
    audio_setup();

    uint64_t start = cmm2->micros(), n = 0, idle = 0, stat_from = start, run_us = 0, show_us = 0;
    uint32_t frames = 0, written = 0, quiet = 0;
    int lines = vdp_lines();
    for(;;) {
        input();
        if(menu_wanted) {
            menu();
            start = cmm2->micros();
            n = 0;
        }
        uint64_t t0 = cmm2->micros();
        msx_run_frame();
        uint64_t t1 = cmm2->micros();
        show();
        audio_frame();
        run_us += t1 - t0;
        show_us += cmm2->micros() - t1;
        frames++;

        msx_status_t st;                        /* a disk written to: into its file once it has been left alone for 3 s */
        msx_get_status(&st);
        uint32_t w = st.floppy_writes[0] + st.floppy_writes[1];
        if(w != written) { written = w; quiet = 1; }
        else if(quiet && ++quiet > 180) { quiet = 0; disks_back(); }

        if(vdp_lines() != lines) { lines = vdp_lines(); start = cmm2->micros(); n = 0; }
        n++;                                    /* the clock: each frame lines x 228 T at 3.58 MHz */
        uint64_t due = start + n * lines * LINE_T * 1000000u / MSX_CLOCK_HZ, now = cmm2->micros();
        if(now < due) {
            idle += due - now;
            if(due - now > 1500) usleep((useconds_t)(due - now - 1000));
            while(cmm2->micros() < due) { }
        } else if(now > due + 60000) { start = now; n = 0; }   /* (far behind: from now) */

        now = cmm2->micros();
        if(stats && now - stat_from >= 5000000u) {
            uint32_t ms = (uint32_t)((now - stat_from) / 1000);
            printf("msx: %lu.%lu frames a second, %lu%% spare (a frame: %lu us run, %lu us shown), mode %02X, sound ring %lu (%lu underruns), heap %lu, stack %lu\n",
                   (unsigned long)(frames * 1000 / ms), (unsigned long)(frames * 10000 / ms % 10), (unsigned long)(idle / 10 / ms),
                   (unsigned long)(run_us / frames), (unsigned long)(show_us / frames), st.vdp_mode, (unsigned long)(ring_in - ring_out),
                   (unsigned long)underruns, (unsigned long)mallinfo().uordblks, (unsigned long)stack_used());
            frames = 0;
            idle = run_us = show_us = 0;
            stat_from = now;
        }
    }
    return 0;
}
