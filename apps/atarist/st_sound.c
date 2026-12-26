/* st_sound.c: the Atari ST's YM2149 on the CMM2 (docs/Atari_ST_Plan.md). In the AXI RAM (make.py). MIT License, as esp32ste, whose psg.c gave
   the chip's volume table.

   An ST has no other sound, so this takes the place of esp32ste's audio.c and psg_render(), which are the STE's too and make 25,033 samples a
   second. The chip is run at its own pace, a tick of 8 of its clocks (32 of the bus's: 250,664 a second), up to the cycle of each write to it,
   so that samples played by its volume registers keep their time. The output, constant between two changes, goes straight into samples at the
   stream's rate, each the average over the two samples' time around it, weighted as a triangle: what the chip makes above hearing does not come
   back as a whistle.

   On the CMM2 the samples wait in a ring for the firmware, which takes 1,024 each 23 ms. How many wait is held near LAG: the display, which
   is the ST's clock, and the stream do not keep quite the same time, so up to 0.5% more or fewer samples are made of a second. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "st_internal.h"
#include "st_cmm2.h"

#define RING 16384                              /* samples; a power of two */
#define LAG  3000                               /* waiting, on average, as the firmware comes for more: 68 ms */
static int16_t *ring;
static volatile uint32_t made, taken;           /* samples since the start */

/* ---- the chip ---- */
static uint8_t  reg[16], tone[3], env_at[16][64];       /* env_at: the volume (0 to 31) at each step of each envelope */
static uint32_t period[3], count[3], noise_period, noise_count, lfsr = 1, env_period, env_count, env_step;
static uint64_t now;                            /* the tick it has got to */

/* psg.c's 5-bit volumes, about 1.5 dB apart, by 4/3: three channels at their loudest are 32,763 */
static const uint16_t volume[32] = {
        0,    53,    64,    76,    91,   108,   129,   153,   183,   217,   259,   308,   365,   435,   517,   615,
      731,   869,  1033,  1228,  1461,  1737,  2065,  2456,  2920,  3472,  4129,  4911,  5839,  6943,  8256, 10921,
};

/* ---- its output into samples ---- */
static uint32_t phase, step, base_step, per_step;       /* the place within a sample, and a tick, of 2^32; 2^44 / step */
static uint32_t here, next;                     /* the sample's sum so far, and the next one's */
static int32_t  dc;                             /* the average, taken off: 20 bits and 12 */

static void set_step(uint32_t s) { step = s; per_step = (uint32_t)((1ull << 44) / s); }
static inline void put(uint32_t sum) {
    const int32_t v = (int32_t)((uint64_t)sum * step >> 44);
    dc += ((v << 12) - dc) >> 11;               /* (3 Hz) */
    int32_t o = v - (dc >> 12);
    o = o > 32767 ? 32767 : o < -32768 ? -32768 : o;
    ring[made & (RING - 1)] = (int16_t)o;
    __asm volatile ("" ::: "memory");
    made = made + 1;
}
static inline void level(uint32_t v, uint32_t ticks) {  /* the output at v for so many ticks */
    const uint32_t s = step, half = s >> 1;
    uint32_t p = phase, a = here, b = next;
    do {
        const uint32_t q = p + s;
        if(q >= p) {                            /* a tick within a sample: its middle's place shares it out */
            const uint32_t x = v * ((p + half) >> 20);
            b += x; a += (v << 12) - x;
        } else {                                /* one with a sample's end in it: its two parts */
            const uint32_t left = -p, f = (uint32_t)((uint64_t)left * per_step >> 32), g = 4096 - f;
            const uint32_t fa = f * (left >> 21) >> 12, gb = g * (q >> 21) >> 12;
            put(a + v * fa);
            a = b + v * (f - fa) + v * (g - gb);
            b = v * gb;
        }
        p = q;
    } while(--ticks);
    phase = p; here = a; next = b;
}

static void run(uint32_t ticks) {
    const uint32_t all = ticks;
    int heard[3], noisy = 0, env = 0;           /* a tone that is heard; whether the noise is, and the envelope */
    const int held = !(reg[13] & 8) || (reg[13] & 1);           /* an envelope that ends */
    for(int c = 0; c < 3; c++) {
        const int v = reg[8 + c] & 31;
        heard[c] = v && !(reg[7] >> c & 1);
        noisy |= v && !(reg[7] >> (3 + c) & 1);
        env |= v >> 4;
    }
    while(ticks) {
        uint32_t n = ticks, sum = 0;
        const uint32_t e = env ? volume[env_at[reg[13]][env_step]] : 0;
        for(int c = 0; c < 3; c++) {
            if(heard[c] && period[c] - count[c] < n) n = period[c] - count[c];
            if((tone[c] | reg[7] >> c) & (lfsr | reg[7] >> (3 + c)) & 1) {
                const int v = reg[8 + c];
                sum += v & 16 ? e : (v & 15) ? volume[(v & 15) * 2 + 1] : 0;
            }
        }
        if(noisy && noise_period - noise_count < n) n = noise_period - noise_count;
        const int moving = env && !(held && env_step >= 32);
        if(moving && env_period - env_count < n) n = env_period - env_count;
        level(sum, n);
        ticks -= n;
        for(int c = 0; c < 3; c++) if(heard[c] && (count[c] += n) >= period[c]) { count[c] = 0; tone[c] ^= 1; }
        if(noisy && (noise_count += n) >= noise_period) {
            noise_count = 0;
            lfsr = lfsr >> 1 | ((lfsr ^ lfsr >> 3) & 1) << 16;
        }
        if(moving && (env_count += n) >= env_period) {
            env_count = 0;
            if(++env_step > 63) env_step = held ? 63 : 0;
        }
    }
    /* what nobody hears goes on too, all at once (but for the noise, which has no place to keep) */
    for(int c = 0; c < 3; c++) if(!heard[c]) {
        const uint32_t t = count[c] + all, k = t / period[c];
        count[c] = t - k * period[c]; tone[c] ^= k & 1;
    }
    if(!env) {
        const uint32_t t = env_count + all, k = t / env_period;
        env_count = t - k * env_period; env_step += k;
        if(env_step > 63) env_step = held ? 63 : env_step & 63;
    }
}
static void run_to(uint64_t tick) {
    const uint64_t n = tick - now;              /* (more than a second, or back: the ST's clock was set anew) */
    if(n && n < 250000) run((uint32_t)n);
    now = tick;
}

#ifdef HOST_BENCH
FILE *sound_log;                                /* each write: its tick, the register, the value (host/soundcheck.py) */
#endif
static void write_reg(uint8_t r, uint8_t v) {   /* the ST's write, as it comes (audio.c's hook) */
    run_to(st_access_now() >> 5);
#ifdef HOST_BENCH
    if(sound_log) fprintf(sound_log, "%llu %d %d\n", (unsigned long long)now, r, v);
#endif
    reg[r] = v;
    if(r < 6) {
        const int c = r >> 1;
        period[c] = reg[c * 2] | (reg[c * 2 + 1] & 15) << 8;
        if(!period[c]) period[c] = 1;
        if(count[c] >= period[c]) count[c] = period[c] - 1;     /* (shorter than what has gone: it turns at the next tick) */
    } else if(r == 6) {
        noise_period = (v & 31) ? (v & 31) * 2 : 2;
        if(noise_count >= noise_period) noise_count = noise_period - 1;
    } else if(r == 11 || r == 12) {
        env_period = reg[11] | reg[12] << 8;
        if(!env_period) env_period = 1;
        if(env_count >= env_period) env_count = env_period - 1;
    } else if(r == 13) { reg[13] = v & 15; env_count = env_step = 0; }
}

/* ---- the stream ---- */
#ifndef HOST_BENCH
static volatile int playing, average, lowest = RING, gaps;      /* average: how many waited, in sixteenths */
static int16_t last;
static void fill(int16_t *buf, uint32_t frames) {               /* the firmware's call, from its interrupt */
    const uint32_t w = made;
    uint32_t r = taken, have = w - r, i = 0;
    if(!playing && have >= LAG) { playing = 1; average = LAG << 4; }
    if(playing) {
        average += ((int)(have << 4) - average) >> 4;
        if((int)have < lowest) lowest = have;
        if(have > LAG + 6000) { r = w - LAG; have = LAG; }      /* (far too many: after a wait) */
        const uint32_t n = have < frames ? have : frames;
        for(; i < n; i++) { last = ring[r++ & (RING - 1)]; buf[2 * i] = buf[2 * i + 1] = last; }
        if(i < frames) { playing = 0; gaps++; }                 /* (none left: silence until LAG wait again) */
        taken = r;
    }
    for(; i < frames; i++) { last -= last / 64; buf[2 * i] = buf[2 * i + 1] = last; }
}
int sound_rate;                                 /* what the stream runs at; below 0, why there is none */
void sound_stop(void) { if(sound_rate > 0) cmm2->audio_stop(); sound_rate = 0; }
void sound_hush(void) {                         /* the ST stops for a while: what waits is not played */
    if(sound_rate <= 0) return;
    cmm2->audio_lock();
    playing = 0; taken = made;
    cmm2->audio_unlock();
}
void sound_report(int *low, int *ngaps) { *low = lowest; *ngaps = gaps; lowest = RING; }
#endif

/* before st_init(). stream: to the CMM2's sound; else a test, at 44,100 a second and nothing taking them */
bool sound_start(bool stream) {
    int rate = 44100;
    if(!(ring = calloc(RING, sizeof(*ring)))) return false;
    for(int s = 0; s < 16; s++) for(int i = 0; i < 64; i++) {
        const int up = s >> 2 & 1, turn = s >> 1 & 1, j = i & 31;
        env_at[s][i] = i < 32 ? (up ? j : 31 - j) : !(s & 8) ? 0 : s & 1 ? (up ^ turn ? 31 : 0) : up ^ turn ? j : 31 - j;
    }
    for(int c = 0; c < 3; c++) period[c] = 1;
    noise_period = 2; env_period = 1; reg[7] = 63;
#ifndef HOST_BENCH
    if(stream) {
        sound_rate = cmm2->audio_start(fill);
        if(sound_rate < 32000) return false;    /* (32000: a sample's sum has room for no more ticks than that gives) */
        rate = sound_rate;
    }
#endif
    base_step = (uint32_t)(((uint64_t)rate << 37) / ST_CPU_HZ);
    set_step(base_step);
    st_ym_hook = write_reg;
    return true;
}
/* after each of the ST's frames */
void sound_frame(void) {
    run_to(st_bus_now() >> 5);
#ifndef HOST_BENCH
    if(sound_rate > 0) {
        int off = playing ? (LAG << 4) - average : 0;           /* 1000 samples too few: 0.5% more made */
        off = off > 16000 ? 16000 : off < -16000 ? -16000 : off;
        set_step(base_step + (int32_t)((int64_t)base_step * off / 3200000));
    }
#endif
}
/* a test: the samples made since the last call (at most RING) */
int sound_new(const int16_t **s, int *more, const int16_t **s2) {
    static uint32_t seen;
    const uint32_t n = made - seen, at = seen & (RING - 1), first = at + n > RING ? RING - at : n;
    *s = ring + at; *s2 = ring; *more = (int)(n - first);
    seen = made;
    return (int)first;
}
