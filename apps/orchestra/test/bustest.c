/* bustest.c: what 1024x600 and 1280x720 cost The Maximite Orchestra (docs/Orchestra_Plan.md, decision D2). MIT License,
   as cmm2img.h.

     RUN "bustest.app"

   A sample mixer like the one planned makes 200 buffers of 1,024 frames (4.6 s of sound, not played): each voice a mono
   16-bit sample of its own in the SDRAM, read at its own pitch with linear interpolation, its level on the left and the
   right. It is timed with 32 and 48 voices, alone and with the DMA2D copying a quarter of the screen each frame besides,
   as a busy moment of the program's screen would; and on a G2 or G3 with the mixer's code in the ITCM and its sums in the
   AXI RAM as well ("fast": -DFAST, mixfast.c).
   First on the display as it is (MODE 1's page is in the processor's own RAM, so the display takes nothing from the
   SDRAM), then in MODE 18 and MODE 11, 8-bit. A monitor must be given time to lock: each mode is held 15 s before
   anything is timed and 5 s after (Peter, 16 Dec 2026: changes every few seconds kept it losing sync).
   The LTDC's FIFO underrun is watched (the display kept waiting for the SDRAM, a line torn). Its registers are only read:
   the firmware's handler, at the first underrun after a mode is set, clears the flag and turns its interrupt off, and the
   flag stays set from the second on. So "dry" is no, once or often, since the mode was set */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmm2.h"
#include "mix.h"

#define BUFFERS  200
#define SAMPLES  32768                                              /* each voice's sample: 64 KB */
#define VOICES   48
#define LTDC_IER (*(const volatile uint32_t *)0x50001034u)          /* bit 1: the FIFO underrun's interrupt */
#define LTDC_ISR (*(const volatile uint32_t *)0x50001038u)
#define FU       2u

static int16_t out[FRAMES * 2];
static int16_t *pool;
static uint8_t *strip;
static cmm2_video v;

static const char *dry_now(void) { return LTDC_ISR & FU ? "often" : LTDC_IER & FU ? "no" : "once"; }

/* BUFFERS buffers with n voices, and their report */
static void run(int fast, int n, int copying) {
    const uint32_t h = (v.height / 4) & ~1u;
    uint64_t t, last = 0;
    uint32_t us = 0, worst = 0, d, pm;
    voice_t *x = vo;
#ifdef FAST
    if(fast) x = fast_vo;
#endif
    for(int i = 0; i < n; i++) {
        x[i].data = pool + i * (SAMPLES + 8);
        x[i].pos = (i * 977) % 4096; x[i].frac = 0; x[i].end = SAMPLES - BLOCK * 2 - 8;
        x[i].step = 0x8000 + (i * 0x18000) / n;                     /* half speed to twice */
        x[i].left = 8000 + i * 300; x[i].right = 24000 - i * 250;
    }
    for(int i = 0; i < BUFFERS; i++) {
        if(copying && cmm2->micros() - last > 16600 && cmm2->dma2d_busy() == 0) {
            last = cmm2->micros();
            cmm2->dma2d_copy(strip, v.width, v.fb + v.pitch * h * 2, v.pitch, v.width, h);
        }
        t = cmm2->micros();
#ifdef FAST
        if(fast) fast_mix(out, n); else
#endif
        mix(out, n);
        d = (uint32_t)(cmm2->micros() - t);
        us += d;
        if(d > worst) worst = d;
    }
    while(cmm2->dma2d_busy()) ;
    us /= BUFFERS;
    pm = (uint32_t)((uint64_t)us * 44100 / FRAMES / 1000);
    printf("  %s, %d voices%s: %lu us (%lu.%lu%%), worst %lu, dry %s\n", fast ? "fast" : "SDRAM", n,
           copying ? ", copying" : "", (unsigned long)us, (unsigned long)(pm / 10), (unsigned long)(pm % 10),
           (unsigned long)worst, dry_now());
    cmm2->poll();
}

static void hold(int seconds) {                                     /* the mode left alone, the touch screen watched */
    uint64_t t0 = cmm2->micros();
    int t[3], m[4], now, there = cmm2->version >= 25 && cmm2->touch(t);
    while(cmm2->micros() - t0 < (uint64_t)seconds * 1000000) {
        cmm2->poll();
        now = cmm2->version >= 25 && cmm2->touch(t);
        if(now != there) printf("  touch %s at %lu ms\n", now ? "back" : "gone", (unsigned long)((cmm2->micros() - t0) / 1000));
        there = now;
        cmm2->delay_us(5000);
    }
    printf("  touch %s, mouse %s\n", there ? "there" : "none", cmm2->mouse(m) ? "there" : "none");
}

int main(int argc, char **argv) {
    static const uint8_t modes[] = {18, 11};
    uint32_t seed = 1;
    cmm2_target g;
    (void)argc; (void)argv;
    if(cmm2->version < 11) { printf("services version %lu\n", (unsigned long)cmm2->version); return 1; }
    cmm2->con_screen(0);                                            /* (the report to the serial console only) */
    pool = malloc((size_t)VOICES * (SAMPLES + 8) * 2);
    strip = calloc(1, 1280 * 180 + 64);
    if(pool == NULL || strip == NULL) { printf("no memory\n"); return 2; }
    for(int i = 0; i < VOICES * (SAMPLES + 8); i++) { seed = seed * 1664525 + 1013904223; pool[i] = (int16_t)(seed >> 16) / 4; }
    if(cmm2->gfx_target(&g) < 0) return 3;
    printf("%lu MHz; %d buffers of %d frames, 23.2 ms each\n", (unsigned long)(cmm2->cpu_hz() / 1000000), BUFFERS, FRAMES);
    printf("as it was: %lux%lu, page %08lX\n", (unsigned long)g.width, (unsigned long)g.height, (unsigned long)(uint32_t)g.fb);
    run(0, 32, 0);
    run(0, 48, 0);
    for(unsigned m = 0; m < sizeof(modes); m++) {
        if(cmm2->video_mode(modes[m], 8, &v) < 0) { printf("MODE %d refused\n", modes[m]); continue; }
        printf("MODE %d: %lux%lu, page %08lX\n", modes[m], (unsigned long)v.width, (unsigned long)v.height,
               (unsigned long)(uint32_t)v.fb);
        hold(15);
        for(int fast = 0; fast < 2; fast++) {
#ifdef FAST
            if(fast && (cmm2_axi_load() || !fast_here)) { printf("  the AXI RAM is not free\n"); break; }
#else
            if(fast) break;
#endif
            for(int k = 0; k < 4; k++) run(fast, k & 2 ? 48 : 32, k & 1);
        }
#ifdef FAST
        cmm2_axi_unload();
#endif
        hold(5);
    }
    printf("(%d)\n", out[5]);                                       /* (so that the mixing is not left out) */
    return 0;
}
