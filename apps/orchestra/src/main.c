/* main.c: The Maximite Orchestra for the Colour Maximite 2, and (ORCH_PICO) for a PicoMite with HDMI and PSRAM
   (docs/Orchestra_Plan.md, docs/Orchestra_PicoMite_Study.md). MIT License, as cmm2img.h.
     RUN "A:/orchestra/orchestra.app" [, song] [-mode n] [-demo] [-stats]
   Its folder holds styles/, songs/ and inst/. -stats writes to the serial console every 5 s what the sound and the screen take. */
#include "band.h"
#include "cmm2.h"
#include "plat.h"
#include "ui.h"
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEMCR  (*(volatile uint32_t *)0xE000EDFCu)      /* the processor's cycle counter, as the firmware's stepper uses it */
#define DWTLAR (*(volatile uint32_t *)0xE0001FB0u)
#define DWTCTL (*(volatile uint32_t *)0xE0001000u)
#define CYCLES (*(volatile uint32_t *)0xE0001004u)
#ifdef ORCH_PICO
#define MODE 3                                          /* 640 x 480 in 16 colours */
#define UNLOCK
#else
#define MODE 18                                         /* 1024 x 600 in 256 */
#define UNLOCK DWTLAR = 0xC5ACCE55u
#endif
static volatile uint32_t spent, worst, buffers, last, gap;     /* gap: the longest between two buffers' starts; 23.2 ms is even */

static void timed(int16_t *buf, uint32_t frames) {
    uint32_t t = CYCLES;
    if(last && t - last > gap) gap = t - last;
    last = t ? t : 1;
    band_fill(buf, frames);
    t = CYCLES - t;
    spent += t >> 4;
    if(t > worst) worst = t;
    buffers++;
}

int main(int argc, char **argv) {
    char folder[200];
    const char *song = NULL;
    int mode = MODE, stats = 0, demo = 0, rate;
#ifndef ORCH_PICO
    if(cmm2->version < 25) { printf("It needs firmware 8.00.00RC2 or later\n"); return 1; }
#endif
    for(int i = 1; i < argc; i++) {
        if(!strcmp(argv[i], "-mode") && i + 1 < argc) mode = atoi(argv[++i]);
        else if(!strcmp(argv[i], "-stats")) stats = 1;
        else if(!strcmp(argv[i], "-demo")) demo = 1;
        else song = argv[i];
    }
    snprintf(folder, sizeof(folder), "%s", argv[0]);
    char *slash = strrchr(folder, '/');
    if(slash) slash[1] = 0; else folder[0] = 0;
    uint32_t mhz = cmm2->cpu_hz() / 1000000;
    DEMCR |= 1u << 24; UNLOCK; DWTCTL |= 1;
    band_init(44118, plat_voices(), folder);     /* (audio_start's rate, or within a thousandth of it) */
    if((rate = plat_start(mode, timed)) < 0) return 2;
    if(ui_start(folder)) { plat_stop(); printf("no memory\n"); return 3; }
    if(song) ui_open(song);
    if(demo) ui_demo();
#ifndef ORCH_PICO
    if(stats) { char now[256]; if(cmm2->basic_eval("MM.INFO$(OPTION CONSOLE)", now) == 0) printf("the console while it runs: %s\n", now); }
#endif
    const uint64_t began = cmm2->micros();
    uint64_t t = began, longest = 0, total = 0;
    uint32_t rounds = 0;
    for(;;) {
        uint64_t a = cmm2->micros();
        if(ui_step()) break;
        a = cmm2->micros() - a;
        total += a; rounds++;
        if(a > longest) longest = a;
        static uint64_t asked = 0;                        /* (a change of style: how long until it plays, and until all have come) */
        static int waiting, loading;
        int w2 = band_waiting(), l2 = w2 || band_loading(NULL) > 0;
        if(stats && w2 && !waiting) asked = cmm2->micros();
        if(stats && !w2 && waiting) printf("the style came in at bar %d after %lu ms, %lu KB in use\n", band_came(), (unsigned long)((cmm2->micros() - asked) / 1000), (unsigned long)(mallinfo().uordblks / 1024));
        if(stats && !l2 && loading) printf("all the players there after %lu ms, %lu KB in use\n", (unsigned long)((cmm2->micros() - asked) / 1000), (unsigned long)(mallinfo().uordblks / 1024));
        const char *trouble = stats ? ui_message() : NULL;
        static char told[64];
        if(trouble && strcmp(trouble, told)) { snprintf(told, sizeof(told), "%s", trouble); if(*told) printf("it says: %s\n", told); }
        waiting = w2; loading = l2;
        if(!asked) asked = began;
        if(stats && cmm2->micros() - t > 5000000) {
            t = cmm2->micros();
            plat_lock();
            uint32_t s = spent, w = worst, b = buffers, g = gap;
            spent = worst = buffers = gap = 0;
            plat_unlock();
            uint32_t pm = b ? s / b * 16 / mhz * 44 / 1024 : 0;
            printf("sound %lu.%lu%%, longest buffer %lu us, %lu us apart at most; screen: %lu rounds, %lu us each, longest %lu us; %lu KB of %lu%s\n", (unsigned long)(pm / 10), (unsigned long)(pm % 10),
                   (unsigned long)(w / mhz), (unsigned long)(g / mhz), (unsigned long)rounds, (unsigned long)(total / rounds), (unsigned long)longest,
                   (unsigned long)(mallinfo().uordblks / 1024), (unsigned long)(cmm2_start->heap_size / 1024), band_playing() ? ", playing" : "");
            longest = total = rounds = 0;
        }
        plat_wait(4000);
    }
    band_stop();
    plat_stop();
    return 0;
}
