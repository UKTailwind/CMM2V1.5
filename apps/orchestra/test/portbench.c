/* portbench.c: what The Maximite Orchestra's sound would cost on another machine (the PicoMite: docs/Orchestra_PicoMite_Study.md).
   The program's own arranger and mixer play songs with its own instruments, into nothing, as fast as they can, and each 1,024 frames
   (23.2 ms of sound) is timed.   RUN "portbench.app" [, voices [song ...]]   in the folder orchestra. MIT License, as cmm2img.h. */
#include "../src/band.h"
#include "../src/plat.h"
#include "../src/sampler.h"
#include "cmm2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void plat_lock(void) {}
void plat_unlock(void) {}
int  plat_big(void) { return 0; }

/* (the linker's --wrap: the mixing alone, which is what the sound's interrupt would do; the arranging is the main loop's) */
static uint32_t mixing;
void __real_smp_mix(int16_t *out, int frames);
void __wrap_smp_mix(int16_t *out, int frames) {
    const uint64_t a = cmm2->micros();
    __real_smp_mix(out, frames);
    mixing += (uint32_t)(cmm2->micros() - a);
}

static char *text(const char *name) {
    FILE *f = fopen(name, "rb");
    char *p = f ? malloc(30000) : NULL;
    if(p) p[fread(p, 1, 29999, f)] = 0;
    if(f) fclose(f);
    return p;
}

int main(int argc, char **argv) {
    static song_t song;
    static style_t style;
    static int16_t buf[2048];
    static const char *const usual[] = {"summer", "maximite_rag", "ode_to_joy", "grace"};
    const int voices = argc > 1 ? atoi(argv[1]) : 32, n = argc > 2 ? argc - 2 : 4;
    const uint32_t mhz = cmm2->cpu_hz() / 1000000;
    char name[64], error[100];
    printf("%lu MHz, %d voices, %lu KB of heap\n", (unsigned long)mhz, voices, (unsigned long)(cmm2_start->heap_size / 1024));
    for(int i = 0; i < n; i++) {
        const char *s = argc > 2 ? argv[i + 2] : usual[i];
        snprintf(name, sizeof(name), "songs/%s.txt", s);
        char *t = text(name);
        if(!t || song_read(&song, t, error)) { printf("%s: %s\n", name, t ? error : "not there"); continue; }
        free(t);
        snprintf(name, sizeof(name), "styles/%s.txt", song.style);
        t = text(name);
        if(!t || style_read(&style, t, error)) { printf("%s: %s\n", name, t ? error : "not there"); continue; }
        free(t);
        if(i == 0) band_init(44118, voices, "");
        uint64_t a = cmm2->micros();
        band_tune(song.melody, song.loudness, 0);
        band_style(&style);
        while(band_loading(NULL)) { band_tick(); if(cmm2->poll()) return 1; }
        const char *e = band_error();
        const uint32_t load = (uint32_t)((cmm2->micros() - a) / 1000);
        uint32_t spent = 0, all = 0, worst = 0, pieces = 0, over[4] = {0};
        smp_stat.notes = smp_stat.stolen = 0; smp_stat.most = 0;
        if(band_export(&song)) { printf("%s: it cannot play\n", s); continue; }
        for(int more = 1; more && pieces < 2600; pieces++) {            /* (a minute of it at the most) */
            a = cmm2->micros();
            mixing = 0;
            more = band_export_piece(buf, 1024) == 1024;
            all += (uint32_t)(cmm2->micros() - a);
            const uint32_t us = mixing;
            spent += us;
            if(us > worst) worst = us;
            for(int k = 0; k < 4; k++) if(us > (uint32_t)(5 + 5 * k) * 1000) over[k]++;
            if(cmm2->poll()) return 1;
        }
        band_export_end();
        const uint32_t pm = (uint32_t)((uint64_t)spent * 1000 / ((uint64_t)pieces * 23210));
        printf("%-13s %-8s loaded in %lu ms; mixing %lu.%lu%% of the processor, worst %lu us of 23210; with the arranging %lu%%; over 5, 10, 15, 20 ms: %lu %lu %lu %lu of %lu; %lu notes, %lu cut short, %d voices at most%s%s\n",
               s, song.style, (unsigned long)load, (unsigned long)(pm / 10), (unsigned long)(pm % 10), (unsigned long)worst, (unsigned long)((uint64_t)all * 100 / ((uint64_t)pieces * 23210)), (unsigned long)over[0], (unsigned long)over[1],
               (unsigned long)over[2], (unsigned long)over[3], (unsigned long)pieces, (unsigned long)smp_stat.notes, (unsigned long)smp_stat.stolen, smp_stat.most, e ? "; " : "", e ? e : "");
    }
    return 0;
}
