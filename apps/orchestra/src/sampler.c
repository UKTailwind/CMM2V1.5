/* sampler.c: The Maximite Orchestra's mixer (sampler.h). MIT License, as cmm2img.h.

   A voice reads a mono 16-bit sample at its own pitch, with linear interpolation, through a one-pole low pass filter if the
   note is soft (a string plucked gently is duller, not only quieter), and adds it to the left and right of one of two
   buses: the dry one (drums, bass) and the wet one, which feeds the reverb. Its level is worked out once a block and
   moved evenly through it, so nothing steps.

   When the voices run out the quietest gives way, one already let go before one still held, and it fades over a few
   milliseconds in one of the spare voices kept for that. (The firmware's FM driver takes the oldest, which cut off nearly
   every held string: docs/Orchestra_Plan.md.)

   Everything here but smp_init may be called from the sound's interrupt: no powf, no division in the inner loops. */
#include "sampler.h"
#include <math.h>
#include <string.h>

#define SPARE    8                                      /* voices fading out beside the ones allowed */
#define POOL     (SMP_MAXVOICE + SPARE)
#ifdef ORCH_PICO                                        /* a PicoMite's PSRAM has a cache of 16 KB, shared with the program's code: what the
                                                           mixer uses over and over is kept in the SRAM, as its code is (make.py) */
#define HOT __attribute__((section(".sram_bss")))
#else
#define HOT
#endif
#define SILENT   0.00003f                               /* -90 dB */

enum { OFF, ATTACK, HOLD, DECAY, SUSTAIN, RELEASE };

typedef struct {
    const int16_t *data;                                /* the file's samples, or the zone's own */
    const ins_file *ins;                                /* whose they are */
    uint32_t pos, frac, step;                           /* step 16.16 */
    uint32_t end, loop;                                 /* loop: its length, 0 for none */
    int      stage, ch, note, choke, bus, held;
    uint32_t left;                                      /* samples left of the attack or the hold */
    float    level, rise;                               /* the envelope, and the attack's rise a sample */
    float    fall8, off8;                               /* what the level is multiplied by in 8 samples: decay, release */
    float    sustain;
    float    gl, gr;                                    /* the note's own gain, left and right */
    int32_t  l, r;                                      /* where the last block left the two levels, 2.30 >> 8 */
    int32_t  k, y;                                      /* the filter: 0-32768 (off), and its last output */
    uint32_t age;
} voice;

typedef struct { const ins_file *ins; const int16_t *data; const int16_t *const *piece; int pan, wet, kit; float gain; } channel;

static voice    vo[POOL] HOT;
static channel  chan[SMP_CHANNELS];
static uint8_t  owed[SMP_CHANNELS][128];                /* note offs still to come for notes struck again before them */
static int      allowed, reverbed;
static uint32_t srate, agecount;
#define LEVEL 1.45f                                     /* a full band near the top without the soft limit at work */
static float    master = LEVEL;
static int32_t  bus[2][SMP_BLOCK * 2] HOT;                /* dry and wet, left and right in turn */
static float    cents[1200];                            /* 2^(i/1200) */
static float    db[1001];                               /* 10^(-i/200): a tenth of a dB a step, to -100 dB */
static float    loud[128];                              /* (i / 127) ^ 1.6: what a velocity or a volume does */
smp_stats smp_stat;

static float from_db(int hundredths) {                  /* a fall in 1/100 dB as a gain (a rise, if it is negative) */
    float g = 1;
    while(hundredths < 0) { g *= 2; hundredths += 602; }
    return hundredths >= 10000 ? 0 : g * db[hundredths / 10];
}

static float fall(uint32_t ms) {                        /* 100 dB in ms: the factor for 8 samples */
    float n = (float)ms * srate / 8000.0f;              /* (exp by its series: the argument is small) */
    if(n < 12) n = 12;
    float x = -11.513f / n;
    return 1 + x * (1 + x * (0.5f + x * (0.16667f + x * 0.041667f)));
}

/* ---- the reverb: at half the rate, four combs with their treble damped and two all-passes for each side ---- */
#define COMBS 4
#define PASSES 2
static const uint16_t comb_len[2][COMBS] = {{779, 857, 931, 1009}, {797, 877, 953, 1031}};
static const uint16_t pass_len[2][PASSES] = {{277, 113}, {291, 127}};
static int16_t  combs[2][COMBS][1031] HOT, passes[2][PASSES][291] HOT;
static uint16_t comb_at[2][COMBS], pass_at[2][PASSES];
static int32_t  damp[2][COMBS], rev_last[2];

static inline int32_t clip16(int32_t v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : v; }

/* in: half the block's samples, mono; added to out, twice as many, stereo */
static void reverb(const int32_t *in, int32_t *out, int n) {
    for(int s = 0; s < 2; s++) {
        int32_t wet[SMP_BLOCK / 2];
        for(int i = 0; i < n; i++) wet[i] = 0;
        for(int c = 0; c < COMBS; c++) {
            int16_t *b = combs[s][c];
            uint32_t at = comb_at[s][c];
            const uint32_t len = comb_len[s][c];
            int32_t d = damp[s][c];
            for(int i = 0; i < n; i++) {
                int32_t x = b[at];
                wet[i] += x;
                d += ((x - d) * 21000) >> 15;           /* (the treble goes first) */
                b[at] = (int16_t)clip16(in[i] + ((d * 26800) >> 15));
                if(++at == len) at = 0;
            }
            comb_at[s][c] = (uint16_t)at;
            damp[s][c] = d;
        }
        for(int p = 0; p < PASSES; p++) {
            int16_t *b = passes[s][p];
            uint32_t at = pass_at[s][p];
            const uint32_t len = pass_len[s][p];
            for(int i = 0; i < n; i++) {
                int32_t x = wet[i], y = b[at];
                b[at] = (int16_t)clip16((x + y) >> 1);
                wet[i] = y - (x >> 1);
                if(++at == len) at = 0;
            }
            pass_at[s][p] = (uint16_t)at;
        }
        int32_t last = rev_last[s], *o = out + s;
        for(int i = 0; i < n; i++, o += 4) {            /* back to the full rate, halfway points between */
            o[0] += (last + wet[i]) >> 1;
            o[2] += wet[i];
            last = wet[i];
        }
        rev_last[s] = last;
    }
}

/* ---- notes ---- */
void smp_init(uint32_t rate, int voices, int reverb) {
    srate = rate;
    allowed = voices < 1 ? 1 : voices > SMP_MAXVOICE ? SMP_MAXVOICE : voices;
    reverbed = reverb;
    for(int i = 0; i < 1200; i++) cents[i] = powf(2, i / 1200.0f);
    for(int i = 0; i <= 1000; i++) db[i] = powf(10, -i / 200.0f);
    for(int i = 0; i < 128; i++) loud[i] = powf(i / 127.0f, 1.6f);
    memset(vo, 0, sizeof(vo));
    memset(chan, 0, sizeof(chan));
    memset(owed, 0, sizeof(owed));
    memset(combs, 0, sizeof(combs)); memset(passes, 0, sizeof(passes)); memset(damp, 0, sizeof(damp));
    memset(comb_at, 0, sizeof(comb_at)); memset(pass_at, 0, sizeof(pass_at)); memset(rev_last, 0, sizeof(rev_last));
    memset(&smp_stat, 0, sizeof(smp_stat));
    for(int i = 0; i < SMP_CHANNELS; i++) smp_channel(i, 100, 64, 0);
}

int smp_instrument(int ch, const void *file, uint32_t size) {
    const ins_file *f = file;
    if(f == NULL) { chan[ch].ins = NULL; return 0; }
    if(size < sizeof(ins_file) || f->magic != INS_MAGIC || f->version != INS_VERSION) return -1;
    if(sizeof(ins_file) + f->zones * sizeof(ins_zone) + f->samples * 2 > size) return -1;
    chan[ch].data = (const int16_t *)&f->zone[f->zones];
    chan[ch].piece = NULL;
    chan[ch].ins = f;
    return 0;
}

void smp_pieces(int ch, const ins_file *head, const int16_t *const *piece) { chan[ch].piece = piece; chan[ch].ins = head; }

void smp_channel(int ch, int volume, int pan, int wet) {
    channel *c = &chan[ch];
    c->pan = pan; c->wet = wet;
    c->gain = loud[volume & 127];
}

void smp_kit(int ch, int on) { chan[ch].kit = on; }

void smp_volume(float gain) { master = gain * LEVEL; }

static void let_go(voice *x, uint32_t ms) {
    if(ms) x->off8 = fall(ms);
    x->stage = RELEASE;
    x->held = 0;
}

static voice *voice_new(void) {
    voice *spare = NULL, *worst = NULL;
    float least = 1e9f;
    int n = 0;
    for(int i = 0; i < POOL; i++) {
        voice *x = &vo[i];
        if(x->stage == OFF) { if(!spare) spare = x; continue; }
        if(x->choke < 0) continue;                      /* (already giving way) */
        n++;
        float g = x->level * (x->gl + x->gr);
        if(!x->held) g *= 0.3f;
        if(agecount - x->age < 6) g += 1;               /* (the chord being struck now is left alone) */
        if(g < least) { least = g; worst = x; }
    }
    if(n >= allowed && worst) {
        if(worst->held || least > 0.003f) smp_stat.stolen++;
        let_go(worst, 25);
        worst->choke = -1;
        if(!spare) spare = worst;                       /* (no room even to fade: cut) */
    }
    return spare;
}

static void start(const channel *c, const ins_zone *z, int ch, int note, int vel) {
    voice *x = voice_new();
    if(x == NULL) return;
    agecount++;
    int bend = note * 100 - z->root, oct = 0;
    while(bend < 0) { bend += 1200; oct--; }
    while(bend >= 1200) { bend -= 1200; oct++; }
    float step = cents[bend] * (float)z->rate / (float)srate * 65536.0f;
    for(; oct > 0; oct--) step *= 2;
    for(; oct < 0; oct++) step *= 0.5f;
    x->data = c->piece ? c->piece[z - c->ins->zone] : c->data;
    x->ins = c->ins;
    x->pos = z->start; x->frac = 0; x->step = (uint32_t)(step + 0.5f);
    x->end = z->end;
    x->loop = z->loop == 0xFFFFFFFFu ? 0 : z->end - z->loop;
    x->ch = ch; x->note = note; x->choke = z->choke; x->bus = c->wet ? 1 : 0; x->held = 1; x->age = agecount;
    x->level = z->attack ? 0 : 1;
    x->left = z->attack ? z->attack * srate / 1000 : z->hold * srate / 1000;
    x->rise = z->attack ? 1.0f / (float)(x->left ? x->left : 1) : 0;
    x->stage = z->attack ? ATTACK : x->left ? HOLD : DECAY;
    x->fall8 = fall(z->decay);
    x->off8 = fall(z->release);
    x->sustain = from_db(z->sustain);
    float g = c->gain * from_db(-z->gain) * loud[vel & 127];
    int pan = c->pan + z->pan;                          /* (equal power, by a parabola) */
    pan = pan < 0 ? 0 : pan > 127 ? 127 : pan;
    float p = pan / 127.0f;
    x->gl = g * (1 - p) * (1.8284f - 0.8284f * (1 - p));
    x->gr = g * p * (1.8284f - 0.8284f * p);
    x->l = x->r = 0;
    if(x->level > 0) { x->l = (int32_t)(x->gl * 4194304.0f); x->r = (int32_t)(x->gr * 4194304.0f); }   /* (starts at once) */
    x->k = 32768; x->y = 0;
    if(z->bright && vel < 100) {                        /* a soft note's treble: a one-pole filter at bright harmonics of
                                                           the note, an octave lower for each 30 of loudness below 100 */
        float hz = 440.0f * cents[((note + 3) % 12) * 100] * (float)(1 << ((note + 3) / 12)) / 64.0f;   /* (note 69: 440) */
        float fc = hz * z->bright * cents[((vel * 40) % 1200)] * (float)(1 << (vel * 40 / 1200)) / 10.08f;
        float w = 6.2832f * fc / (float)srate;
        if(w < 2.5f) x->k = (int32_t)(32768.0f * w / (1 + w));
    }
    smp_stat.notes++;                                   /* (a stereo note counts as two) */
}

void smp_note_on(int ch, int note, int vel) {
    const channel *c = &chan[ch];
    int first = 1, again = 0;
    if(c->ins == NULL || vel <= 0) return;
    for(int i = 0; i < c->ins->zones; i++) {            /* every zone of the note: two if the instrument is in stereo */
        const ins_zone *z = &c->ins->zone[i];
        if(note < z->key_lo || note > z->key_hi || vel < z->vel_lo || vel > z->vel_hi) continue;
        if(first) for(int k = 0; k < POOL; k++) {       /* the same note struck again, and what this one chokes */
            voice *x = &vo[k];
            if(x->stage == OFF || x->ch != ch || x->choke < 0) continue;
            if(x->held && x->note == note) { let_go(x, c->kit ? 400 : 300); again = 1; }
            else if(z->choke && x->choke == z->choke) let_go(x, 60);
        }
        first = 0;
        start(c, z, ch, note, vel);
    }
    if(again && !c->kit) owed[ch][note & 127]++;
}

void smp_note_off(int ch, int note) {
    if(chan[ch].kit) return;
    if(owed[ch][note & 127]) { owed[ch][note & 127]--; return; }   /* (the one before's: the note goes on) */
    for(int i = 0; i < POOL; i++)
        if(vo[i].stage != OFF && vo[i].held && vo[i].ch == ch && vo[i].note == note) let_go(&vo[i], 0);
}

void smp_quiet(void) {
    memset(owed, 0, sizeof(owed));
    for(int i = 0; i < POOL; i++) if(vo[i].stage != OFF) let_go(&vo[i], 60);
}

void smp_let(int ch) { for(int i = 0; i < POOL; i++) if(vo[i].stage != OFF && vo[i].ch == ch) let_go(&vo[i], 120); }

void smp_forget(const void *file) {
    for(int i = 0; i < SMP_CHANNELS; i++) if((const void *)chan[i].ins == file) chan[i].ins = NULL;
    for(int i = 0; i < POOL; i++) if((const void *)vo[i].ins == file) vo[i].stage = OFF;
}

/* ---- the mixing ---- */
/* n samples of a voice added to a bus, its levels moving from l, r by dl, dr a sample; nothing is read past the sample's
   end (the caller sees to it) */
static inline __attribute__((always_inline)) void run(voice *x, int32_t *o, int n, int32_t dl, int32_t dr, const int filter) {
    const int16_t *d = x->data;
    uint32_t pos = x->pos, frac = x->frac;
    const uint32_t step = x->step;
    int32_t l = x->l, r = x->r, y = x->y;
    const int32_t k = x->k;
    do {
        int32_t a = d[pos], b = d[pos + 1];
        a += ((b - a) * (int32_t)(frac >> 1)) >> 15;
        if(filter) { y += ((a - y) * k) >> 15; a = y; }
        l += dl; r += dr;
        o[0] += (a * (l >> 10)) >> 12;                  /* (levels 10.22: a gain of 1 is 4096 here) */
        o[1] += (a * (r >> 10)) >> 12;
        o += 2;
        frac += step;
        pos += frac >> 16;
        frac &= 0xFFFF;
    } while(--n);
    x->pos = pos; x->frac = frac; x->l = l; x->r = r; x->y = y;
}

static void envelope(voice *x, int n) {                 /* the level n samples on (n a multiple of 8) */
    int e = n >> 3;
    if(x->stage == ATTACK) {
        x->level += x->rise * n;
        if(x->left <= (uint32_t)n) { x->level = 1; x->stage = DECAY; } else x->left -= n;
    } else if(x->stage == HOLD) {
        if(x->left <= (uint32_t)n) x->stage = DECAY; else x->left -= n;
    } else if(x->stage == DECAY || x->stage == RELEASE) {
        float f = x->stage == DECAY ? x->fall8 : x->off8, g = 1;
        while(e) { if(e & 1) g *= f; f *= f; e >>= 1; }
        x->level *= g;
        if(x->stage == DECAY && x->level <= x->sustain) { x->level = x->sustain; x->stage = SUSTAIN; }
    }
}

void smp_mix(int16_t *out, int frames) {
    int playing = 0;
    memset(bus, 0, sizeof(bus));
    const float inv = 1.0f / (float)frames;
    for(int i = 0; i < POOL; i++) {
        voice *x = &vo[i];
        if(x->stage == OFF) continue;
        playing++;
        envelope(x, frames);
        int ending = x->level < SILENT && x->stage != ATTACK;
        if(ending) x->level = 0;
        int32_t dl = (int32_t)((x->level * x->gl * 4194304.0f - (float)x->l) * inv);
        int32_t dr = (int32_t)((x->level * x->gr * 4194304.0f - (float)x->r) * inv);
        int32_t *o = bus[x->bus];
        int n = frames;
        while(n) {
            uint32_t room = x->end - x->pos, want = ((uint32_t)n * x->step + x->frac) >> 16;
            int m = n;
            if(want >= room) {                          /* the end of the sample or of the loop comes in this block */
                m = (int)((((room << 16) - x->frac) + x->step - 1) / x->step);   /* (room is small here) */
                if(m > n) m = n;
                if(m < 1) m = 1;
            }
            if(x->k < 32768) run(x, o, m, dl, dr, 1); else run(x, o, m, dl, dr, 0);
            o += 2 * m;
            n -= m;
            if(x->pos >= x->end) {
                if(x->loop == 0) { ending = 1; break; }
                do x->pos -= x->loop; while(x->pos >= x->end);
            }
        }
        if(ending) x->stage = OFF;
    }
    if(playing > smp_stat.most) smp_stat.most = playing;
    smp_stat.playing = playing;

    if(reverbed) {
        int32_t in[SMP_BLOCK / 2];
        for(int i = 0; i < frames / 2; i++) {           /* half the rate, mono: the wet bus, and a little of the dry */
            const int32_t *w = &bus[1][4 * i], *d = &bus[0][4 * i];
            in[i] = ((w[0] + w[1] + w[2] + w[3]) * 15 + (d[0] + d[1] + d[2] + d[3]) * 4) >> 8;
        }
        reverb(in, bus[1], frames / 2);
    }
    int32_t peak = smp_stat.peak;
    for(int i = 0; i < frames * 2; i++) {               /* the buses together, and a soft limit from half the full level */
        float v = (float)(bus[0][i] + bus[1][i]) * master;
        float a = v < 0 ? -v : v;
        if(a > 16384) {
            if(a > peak) peak = (int32_t)a;
            float t = (a - 16384) * (1.0f / 16384);
            a = 16384 + 16000 * t / (1 + t);
            v = v < 0 ? -a : a;
        }
        out[i] = (int16_t)v;
    }
    smp_stat.peak = peak;
}
