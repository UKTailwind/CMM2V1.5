/* play.c: a MIDI file played by The Maximite Orchestra's mixer (sampler.c): the test of step 1 of docs/Orchestra_Plan.md.
   MIT License, as cmm2img.h.

     RUN "A:/orchestra/play.app", song.mid [-voices n] [-dry] [-volume n]     Esc or Ctrl-C stops it

   The instruments are A:/orchestra/inst/NAME.ins (beside the program), one for each General MIDI program the file uses.
   Each second it counts how long the mixer took, and at the end it says so. Built for a PC as well (-DHOST, by
   host/make_host.sh), where it writes a WAV file: play SONG.mid OUT.wav. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sampler.h"
#include "music.h"
#ifndef HOST
#include "cmm2.h"
#endif

static char folder[256];

static void *load(const char *path, uint32_t *size) {
    FILE *f = fopen(path, "rb");
    void *p = NULL;
    if(f == NULL) return NULL;
    fseek(f, 0, SEEK_END);
    *size = (uint32_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    if((p = malloc(*size + 4)) != NULL && fread(p, 1, *size, f) != *size) { free(p); p = NULL; }
    fclose(f);
    return p;
}

/* ---- the MIDI file: its events in order, timed in samples ---- */
typedef struct { uint32_t at, order; uint8_t st, d1, d2; } event;
static event *ev;
static uint32_t nev;
static double *tempos;                                  /* pairs: tick, microseconds a beat */
static int ntempo;

static uint32_t be(const uint8_t *p, int n) { uint32_t v = 0; while(n--) v = v << 8 | *p++; return v; }
static uint32_t varlen(const uint8_t **p) {
    uint32_t v = 0;
    do v = v << 7 | (**p & 0x7F); while(*(*p)++ & 0x80);
    return v;
}
static int before(const void *a, const void *b) {
    const event *x = a, *y = b;
    return x->at != y->at ? (x->at < y->at ? -1 : 1) : x->order < y->order ? -1 : x->order > y->order;
}

static int read_midi(const uint8_t *m, uint32_t size, uint32_t rate) {
    const uint8_t *p, *end = m + size;
    uint32_t most = size / 2, division;
    if(size < 14 || memcmp(m, "MThd", 4) || (m[12] & 0x80)) return -1;
    division = be(m + 12, 2);
    ev = malloc(most * sizeof(event));
    tempos = malloc(512 * sizeof(double));
    if(!ev || !tempos || !division) return -2;
    for(p = m + 8 + be(m + 4, 4); p + 8 <= end; p += 8 + be(p + 4, 4)) {
        if(memcmp(p, "MTrk", 4)) continue;
        const uint8_t *q = p + 8, *e = q + be(p + 4, 4);
        uint32_t tick = 0;
        int st = 0;
        if(e > end) e = end;
        while(q < e) {
            tick += varlen(&q);
            if(*q & 0x80) st = *q++;
            if(st == 0xFF) {
                int type = *q++;
                uint32_t n = varlen(&q);
                if(type == 0x51 && n == 3 && ntempo < 256) { tempos[2 * ntempo] = tick; tempos[2 * ntempo++ + 1] = be(q, 3); }
                q += n;
            } else if(st >= 0xF0) { uint32_t n = varlen(&q); q += n; }
            else {
                int d1 = *q++, d2 = (st & 0xE0) == 0xC0 ? 0 : *q++;
                if(nev < most) { ev[nev].at = tick; ev[nev].order = nev; ev[nev].st = st; ev[nev].d1 = d1; ev[nev++].d2 = d2; }
            }
        }
    }
    qsort(ev, nev, sizeof(event), before);
    double us = 500000, at = 0, tick = 0;               /* ticks to samples, through the tempo changes */
    int t = 0;
    for(uint32_t i = 0; i < nev; i++) {
        while(t < ntempo && tempos[2 * t] <= ev[i].at) {
            at += (tempos[2 * t] - tick) * us / division;
            tick = tempos[2 * t];
            us = tempos[2 * t++ + 1];
        }
        ev[i].at = (uint32_t)((at + (ev[i].at - tick) * us / division) * rate / 1e6);
    }
    return 0;
}

/* ---- the player: the events done as their samples come ---- */
static volatile uint32_t now, next;                     /* the sample to be made, the event to come */
static uint8_t prog[SMP_CHANNELS], vol[SMP_CHANNELS], pan[SMP_CHANNELS], wet[SMP_CHANNELS];
static volatile int dry;

static void fill(int16_t *buf, uint32_t frames) {
    while(frames) {
        int n = frames > SMP_BLOCK ? SMP_BLOCK : (int)frames;
        while(next < nev && ev[next].at < now + 4) {
            const event *e = &ev[next++];
            int ch = e->st & 15;
            switch(e->st & 0xF0) {
            case 0x80: smp_note_off(ch, e->d1); break;
            case 0x90: if(e->d2) smp_note_on(ch, e->d1, e->d2); else smp_note_off(ch, e->d1); break;
            case 0xB0:
                if(e->d1 == 7) vol[ch] = e->d2;
                else if(e->d1 == 10) pan[ch] = e->d2;
                else if(e->d1 == 91) wet[ch] = e->d2;
                else if(e->d1 == 123) smp_quiet();
                smp_channel(ch, vol[ch], pan[ch], wet[ch] >= 20);
                break;
            }
        }
        if(next < nev && ev[next].at - now < (uint32_t)n) n = (int)((ev[next].at - now + 4) & ~7u);
        if(n < 8) n = 8;
        smp_mix(buf, n);
        buf += 2 * n;
        now += n;
        frames -= n;
    }
}

static int instruments(void) {                          /* each channel's, from its program change */
    uint32_t total = 0;
    static void *had[256];
    static uint32_t hadsize[256];
    uint16_t used = 0;
    for(uint32_t i = 0; i < nev; i++) {
        if((ev[i].st & 0xF0) == 0xC0) prog[ev[i].st & 15] = ev[i].d1;
        if((ev[i].st & 0xF0) == 0x90) used |= 1 << (ev[i].st & 15);
    }
    for(int ch = 0; ch < 16; ch++) {
        char path[320];
        unsigned k, want = prog[ch] + (ch == 9 ? 128 : 0);
        vol[ch] = 100; pan[ch] = 64;
        if(!(used >> ch & 1)) continue;
        k = want;
        if(program_name(k) == NULL) { printf("no instrument for program %u\n", want); continue; }
        if(had[k] == NULL) {
            snprintf(path, sizeof(path), "%sinst/%s.ins", folder, program_name(k));
            had[k] = load(path, &hadsize[k]);
            if(had[k] == NULL) { printf("cannot load %s\n", path); return -1; }
            total += hadsize[k];
        }
        if(smp_instrument(ch, had[k], hadsize[k]) < 0) { printf("%s is not an instrument file\n", program_name(k)); return -1; }
    }
    printf("instruments: %lu KB\n", (unsigned long)(total / 1024));
    return 0;
}

#ifdef HOST
int main(int argc, char **argv) {
    uint32_t size, rate = 44118, length;
    int voices = 64, reverb = 1;
    float volume = 1;
    if(argc < 3) return 1;
    for(int i = 3; i + 1 < argc; i += 2) {
        if(!strcmp(argv[i], "-voices")) voices = atoi(argv[i + 1]);
        if(!strcmp(argv[i], "-reverb")) reverb = atoi(argv[i + 1]);
        if(!strcmp(argv[i], "-volume")) volume = atof(argv[i + 1]) / 100;
        if(!strcmp(argv[i], "-folder")) snprintf(folder, sizeof(folder), "%s", argv[i + 1]);
    }
    uint8_t *m = load(argv[1], &size);
    if(!m || read_midi(m, size, rate)) { printf("not a MIDI file\n"); return 2; }
    smp_init(rate, voices, reverb);
    smp_kit(9, 1);
    if(instruments()) return 3;
    smp_volume(volume);
    length = (ev[nev - 1].at + 3 * rate) & ~1023u;
    int16_t *out = malloc(length * 4);
    for(uint32_t i = 0; i < length; i += 1024) fill(out + 2 * i, 1024);
    FILE *f = fopen(argv[2], "wb");
    uint32_t h[11] = {0x46464952, 36 + length * 4, 0x45564157, 0x20746D66, 16, 0x00020001, rate, rate * 4, 0x00100004, 0x61746164, length * 4};
    fwrite(h, 4, 11, f);
    fwrite(out, 4, length, f);
    fclose(f);
    printf("%lu s, %d voices at most, %lu notes, %lu stolen, peak %ld\n", (unsigned long)(length / rate), smp_stat.most,
           (unsigned long)smp_stat.notes, (unsigned long)smp_stat.stolen, (long)smp_stat.peak);
    return 0;
}
#else
#define DEMCR  (*(volatile uint32_t *)0xE000EDFCu)      /* the processor's cycle counter, as the firmware's stepper uses it */
#define DWTLAR (*(volatile uint32_t *)0xE0001FB0u)
#define DWTCTL (*(volatile uint32_t *)0xE0001000u)
#define CYCLES (*(volatile uint32_t *)0xE0001004u)
static volatile uint32_t spent, worst, buffers;

static void timed(int16_t *buf, uint32_t frames) {      /* the stream's fill: in an interrupt, no services */
    uint32_t t = CYCLES;
    fill(buf, frames);
    t = CYCLES - t;
    spent += t >> 4;
    if(t > worst) worst = t;
    buffers++;
}

int main(int argc, char **argv) {
    uint32_t size, mhz = cmm2->cpu_hz() / 1000000;
    int voices = cmm2_start->heap_size > 6000000 ? 64 : 32, reverb = 1, rate;
    float volume = 1;
    const char *song = NULL;
    if(cmm2->version < 11) { printf("needs a newer firmware\n"); return 1; }
    for(int i = 1; i < argc; i++) {
        if(!strcmp(argv[i], "-voices") && i + 1 < argc) voices = atoi(argv[++i]);
        else if(!strcmp(argv[i], "-volume") && i + 1 < argc) volume = atoi(argv[++i]) / 100.0f;
        else if(!strcmp(argv[i], "-dry")) reverb = 0;
        else song = argv[i];
    }
    snprintf(folder, sizeof(folder), "%s", argv[0]);
    char *slash = strrchr(folder, '/');
    if(slash) slash[1] = 0; else folder[0] = 0;
    if(song == NULL) { printf("play.app, song.mid [-voices n] [-dry] [-volume n]\n"); return 1; }
    uint8_t *m = load(song, &size);
    rate = 44118;                                       /* (audio_start's, near enough for the events' times: put right below) */
    if(!m || read_midi(m, size, rate)) { printf("cannot read %s\n", song); return 2; }
    smp_init(rate, voices, reverb);
    smp_kit(9, 1);
    uint64_t t0 = cmm2->micros();
    if(instruments()) return 3;
    printf("loaded in %lu ms; %d voices, %lu MHz\n", (unsigned long)((cmm2->micros() - t0) / 1000), voices, (unsigned long)mhz);
    smp_volume(volume);
    DEMCR |= 1u << 24;
    DWTLAR = 0xC5ACCE55u;
    DWTCTL |= 1;
    if((rate = cmm2->audio_start(timed)) < 0) { printf("the sound is in use (%d)\n", rate); return 4; }
    uint32_t end = ev[nev - 1].at + 3 * 44118, all = 0, top = 0, count = 0, high = 0;
    int lines = 0;
    while(now < end && !cmm2->poll()) {
        int c = cmm2->con_getc();
        if(c == 27) break;
        cmm2->delay_us(10000);
        if(buffers >= 215) {                            /* every five seconds */
            uint32_t s, w, b;
            cmm2->audio_lock();
            s = spent; w = worst; b = buffers;
            spent = worst = buffers = 0;
            cmm2->audio_unlock();
            uint32_t mean = s / b * 16 / mhz, pm = mean * 44 / 1024;   /* microseconds a buffer; thousandths of the processor */
            all += mean; count++;
            if(w / mhz > top) top = w / mhz;
            if(pm > high) high = pm;
            printf("%3lu s: %2lu.%lu%%, longest buffer %lu us, %d voices\n", (unsigned long)(now / 44118), (unsigned long)(pm / 10),
                   (unsigned long)(pm % 10), (unsigned long)(w / mhz), smp_stat.playing);
            lines++;
        }
    }
    cmm2->audio_stop();
    if(count) {
        uint32_t pm = all / count * 44 / 1024;
        printf("on average %lu.%lu%% of the processor, at the busiest %lu.%lu%%; longest buffer %lu us of 23200\n",
               (unsigned long)(pm / 10), (unsigned long)(pm % 10), (unsigned long)(high / 10), (unsigned long)(high % 10), (unsigned long)top);
    }
    printf("%lu notes, %lu stolen, %d voices at most, peak %ld\n", (unsigned long)smp_stat.notes, (unsigned long)smp_stat.stolen,
           smp_stat.most, (long)smp_stat.peak);
    return 0;
}
#endif
