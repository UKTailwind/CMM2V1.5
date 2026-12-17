/* plat_pico.c: plat.h on a PicoMite with HDMI and PSRAM, the Pico Computer 3 first (and plat_both.c): 640 x 480 in 16 colours,
   MODE 3. (256 colours would need 307 KB of SRAM, which it has not got.) MIT License, as cmm2img.h.

   gfx.c draws as it does on a Colour Maximite 2, 8 bits a pixel, in the PSRAM, its colours made as they are asked for: some 200
   of them, most between a letter's and what is behind it. Each is shown as the nearest of the sixteen here, as it is copied. */
#include "plat.h"
#include "cmm2.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

int W, H;
static cmm2_video v;

/* chosen from a count of the colours on all the screens (docs/Orchestra_PicoMite_Study.md): the darker four are the back, a bar, a
   window and a button, which must differ; then greys for the letters' edges, and the colours that mean something */
static const uint32_t ink[16] = {0x12161C, 0x1B2129, 0x222A34, 0x313A46, 0x4A5561, 0x8B97A4, 0xAFB4B8, 0xE8EDF2,
                                 0xF2B632, 0x2F9E5B, 0xA8432F, 0x4BA3D8, 0xA8477C, 0x8A6C27, 0x3A5F94, 0x265041};
static const struct { uint32_t rgb; uint8_t as; } also[] = {{0x31566E, 14}, {0x2E4560, 14}, {0x25384E, 14}};   /* (a highlight's blue: grey is nearer) */
static uint8_t lo[256], hi[256];                        /* each of gfx.c's colours as one of them, for the left pixel and the right */
static float   inks[16][3];

static float part(float t) { return t > 0.008856f ? cbrtf(t) : 7.787f * t + 0.13793f; }
static void lab(uint32_t rgb, float *o) {               /* a colour as the eye measures it (CIE L*a*b*) */
    float c[3];
    for(int i = 0; i < 3; i++) {
        const float u = (float)(rgb >> (16 - 8 * i) & 255) / 255;
        c[i] = u > 0.04045f ? powf((u + 0.055f) / 1.055f, 2.4f) : u / 12.92f;
    }
    const float x = part((0.4124f * c[0] + 0.3576f * c[1] + 0.1805f * c[2]) / 0.9505f), y = part(0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2]),
                z = part((0.0193f * c[0] + 0.1192f * c[1] + 0.9505f * c[2]) / 1.089f);
    o[0] = 116 * y - 16; o[1] = 500 * (x - y); o[2] = 200 * (y - z);
}

void plat_palette(const uint8_t *rgb) {
    static uint32_t had[256];                           /* (only the new ones are worked out) */
    static int any;
    for(int i = 0; i < 256; i++, rgb += 3) {
        const uint32_t c = (uint32_t)rgb[0] << 16 | rgb[1] << 8 | rgb[2];
        if(any && c == had[i]) continue;
        had[i] = c;
        float p[3], least = 1e9f;
        int best = 0;
        lab(c, p);
        for(int k = 0; k < 16; k++) {
            const float a = p[0] - inks[k][0], b = p[1] - inks[k][1], d = p[2] - inks[k][2], far = a * a + b * b + d * d;
            if(far < least) { least = far; best = k; }
        }
        for(unsigned k = 0; k < sizeof(also) / sizeof(also[0]); k++) if(also[k].rgb == c) best = also[k].as;
        lo[i] = (uint8_t)best; hi[i] = (uint8_t)(best << 4);
    }
    any = 1;
}

int plat_start(int mode, void (*fill)(int16_t *buf, uint32_t frames)) {
    uint8_t rgb[48];
    cmm2->con_screen(0);                                /* (nothing is to be printed over the picture) */
    if(cmm2->video_mode(mode, 4, &v) < 0 || v.width != 640 || v.height != 480) { cmm2->con_screen(1); printf("It needs a screen of 640 x 480: OPTION RESOLUTION 640x480\n"); return -1; }
    W = v.width; H = v.height;
    for(int i = 0; i < 16; i++) {
        rgb[3 * i] = ink[i] >> 16; rgb[3 * i + 1] = ink[i] >> 8; rgb[3 * i + 2] = ink[i];
        lab(ink[i], inks[i]);
    }
    cmm2->video_palette(0, 16, rgb);
    const int rate = cmm2->audio_start(fill);
    if(rate < 0) { cmm2->con_screen(1); printf(rate == -1 ? "It needs OPTION AUDIO, to a DAC, I2S or PWM\n" : "the sound is in use, or has no room (%d)\n", rate); }
    return rate;
}
void plat_stop(void) { cmm2->audio_stop(); }

void plat_copy(const uint8_t *src, int pitch, int x, int y, int w, int h) {    /* (gfx.c keeps x and w even) */
    for(; h > 0; h--, y++, src += pitch) {
        uint8_t *d = v.fb + y * v.pitch + (x >> 1);
        const uint8_t *s = src;
        for(int n = w >> 1; n; n--, s += 2) *d++ = lo[s[0]] | hi[s[1]];
    }
}

static void picture(void) {                             /* the screen as screen.bmp in the current folder, for the manual and the tests */
    static uint8_t head[118] = {'B', 'M'};
    uint8_t line[320];
    const uint32_t put[][2] = {{2, 118 + 320 * 480}, {10, 118}, {14, 40}, {18, 640}, {22, 480}, {26, 1 | 4 << 16}, {34, 320 * 480}};
    const int f = cmm2->file_open("screen.bmp", CMM2_O_WRITE | CMM2_O_CREATE);
    if(f < 0) return;
    for(unsigned i = 0; i < sizeof(put) / sizeof(put[0]); i++) memcpy(head + put[i][0], &put[i][1], 4);
    for(int i = 0; i < 16; i++) { head[54 + 4 * i] = ink[i]; head[55 + 4 * i] = ink[i] >> 8; head[56 + 4 * i] = ink[i] >> 16; }
    cmm2->file_write(f, head, sizeof(head));
    for(int y = 479; y >= 0; y--) {
        for(int i = 0; i < 320; i++) { const uint8_t b = v.fb[y * v.pitch + i]; line[i] = (uint8_t)(b << 4 | b >> 4); }
        cmm2->file_write(f, line, 320);
    }
    cmm2->file_close(f);
}
int plat_key(void) {
    const int k = cmm2->con_getc();
    if(k != 16) return k;
    picture();                                          /* (Ctrl-P) */
    return -1;
}
int plat_big(void) { return 0; }                        /* (the smaller instruments: 5.5 MB has to hold two bands) */
int plat_voices(void) { return 64; }                    /* (at 378 MHz a band takes about a fifth of the processor, few or many) */
int plat_strays(void) { return 8; }                     /* (the firmware writes on the screen when a USB device comes or a file is sent by
                                                           TFTP, and no service stops it: half a second, and it is gone) */
