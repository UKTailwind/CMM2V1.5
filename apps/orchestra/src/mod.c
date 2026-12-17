/* mod.c: a song as a MOD file, for PLAY MODFILE in a program of one's own (export.h). MIT License, as cmm2img.h.

   The firmware's player (hxcmod, the CMM2's and the PicoMite's) takes up to 32 channels, 31 sounds and any pitch. A MOD file
   has no envelopes, no loudness by velocity and one command a note, so:
   - The sounds are the Orchestra's own, one note each, as its mixer plays it: a sound for each drum, the others shared out
     over the instruments' ranges, a few semitones each. Made 8-bit, at a half to a sixth of the rate. One that is held longer
     than there is room for goes round its last part, where the two ends match best; one that dies away ends.
   - A row is an eighth of a beat (a fourth in a long song), and a note's place in it is in ticks, 48 a beat (24 above 127
     beats a minute), by command ED. The row before such a note gives its sound and loudness (C), its channel being silent.
   - A held note's end is a slide down (A), then the silent sound, number 31, so that its channel is free.
   - Notes go to the left or the right half of the channels (the player's 0 and 3 of each four are the left) by their
     player's place; with 32, the drums and the bass go to both. When no channel is free the note nearest its end gives way.
   Sounds are written as they are made, after a gap for the patterns, which are made last, as their loudness needs the
   sounds' own. So there is never more in memory than the song's notes, one sound and two patterns. */
#include "export.h"
#include "band.h"
#include "sampler.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RATE    44118                                   /* band_init's */
#define MOST    32                                      /* channels */
#define SILENCE 31                                      /* the last sound */
#define ROWS    64
#define LISTEN  1024                                    /* frames made at a time */

typedef struct { int32_t t, n; uint8_t part, note, vel, slot; float gain; } struck;
typedef struct {
    uint8_t  program, lo, hi, note, drum, bass, part, vel, rate;    /* rate: the mixer's divided by it */
    float    peak, high;                                /* as made; the longest note's sound, in seconds */
    uint32_t len, loop;                                 /* loop: where it starts, 0 none */
} sound;

static FILE   *file;
static char    where[300], title[21];
static struck *hit;
static int     nhit;
static sound   snd[SILENCE];
static int     nsnd, making, nch, tiny, around, beats_in, rows_a_beat, speed, tempo, bars, before, npat, sides;
static int     pat_at[130];                             /* the row each pattern starts on, and the one after the last */
static int16_t *tone;                                   /* the sound being made, at its own rate */
static float   *fir;
static int      got, need, ntaps;                       /* its samples so far; those wanted; the filter's length */
static float    past[2 * 8 * 24 + 2];                   /* the last ones from the mixer, twice over */
static int      past_at, skip;

static float loudness(int v) { return powf(v / 127.0f, 1.6f); }     /* (the mixer's) */

/* ---- what is to be made ---- */
static int by_start(const void *a, const void *b) {
    const struck *x = a, *y = b;
    return x->t != y->t ? (x->t < y->t ? -1 : 1) : x->gain != y->gain ? (x->gain > y->gain ? -1 : 1) : (int)x->note - y->note;
}

static int find_notes(const song_t *s, const style_t *st, const uint8_t *level, const uint8_t *volume, int tune) {
    arranger *a = malloc(sizeof(arranger));
    int ok = a != NULL, room = 0;
    before = 0;
    for(int p = 0; p <= st->nparts && ok; p++) {
        const part_t *x = p < st->nparts ? &st->part[p] : NULL;
        const int vol = x ? volume[p] : tune && s->nnotes ? s->loudness : 0, drum = x && x->kind == DRUMS;
        if(vol <= 0) continue;
        const sounded *n;
        const int count = notes_of(a, s, st, level, p, &n);
        if(count < 0) { ok = 0; break; }
        if(nhit + count > room) {
            struck *more = realloc(hit, (nhit + count) * sizeof(struck));
            if(more == NULL) { ok = 0; break; }
            hit = more; room = nhit + count;
        }
        for(int i = 0; i < count; i++)
            hit[nhit++] = (struck){n[i].t, n[i].n, p, n[i].note, n[i].vel, 0, loudness(vol * 127 / 100) / loudness(64) * (drum ? 1 : loudness(n[i].vel))};
        if(drum) for(int i = nhit - count; i < nhit; i++) hit[i].gain *= loudness(hit[i].vel);
        bars = a->nsteps;
        for(before = 0; before < bars && a->step[before].section == S_INTRO; ) before++;
    }
    notes_done();
    free(a);
    return ok;
}

static int program_of(const style_t *st, const song_t *s, int part) { return part < st->nparts ? st->part[part].program : s->melody; }

/* a sound for each drum; then the other instruments' ranges cut in pieces, as small as the sounds left allow */
static int share_out(const style_t *st, const song_t *s) {
    struct { int program, lo, hi; } range[MAXPARTS + 1];
    int nr = 0, width = 3, zones;
    nsnd = 0;
    for(int i = 0; i < nhit; i++) {
        struck *x = &hit[i];
        const int program = program_of(st, s, x->part), drum = x->part < st->nparts && st->part[x->part].kind == DRUMS;
        int k;
        if(drum) {
            for(k = 0; k < nsnd; k++) if(snd[k].program == program && snd[k].lo == x->note) break;
            if(k == nsnd) {
                if(nsnd == SILENCE - 1) return 0;
                snd[nsnd++] = (sound){.program = program, .lo = x->note, .hi = x->note, .note = x->note, .drum = 1, .part = x->part};
            }
        } else {
            for(k = 0; k < nr; k++) if(range[k].program == program) break;
            if(k == nr) { range[k].program = program; range[k].lo = 127; range[k].hi = 0; nr++; }
            if(x->note < range[k].lo) range[k].lo = x->note;
            if(x->note > range[k].hi) range[k].hi = x->note;
        }
    }
    if(nsnd + nr > SILENCE - 1) return 0;
    for(;; width++) {
        zones = 0;
        for(int k = 0; k < nr; k++) zones += (range[k].hi - range[k].lo + width) / width;
        if(nsnd + zones <= SILENCE - 1) break;
    }
    for(int k = 0; k < nr; k++) {
        const int span = range[k].hi - range[k].lo + 1, n = (span + width - 1) / width;
        for(int j = 0; j < n; j++) {
            const int lo = range[k].lo + span * j / n, hi = range[k].lo + span * (j + 1) / n - 1;
            snd[nsnd++] = (sound){.program = range[k].program, .lo = lo, .hi = hi, .note = (lo + hi) / 2, .part = 255};
        }
    }
    const float tick = 60.0f / (s->tempo ? s->tempo : st->usual) / TPB;
    uint32_t sum[SILENCE] = {0}, count[SILENCE] = {0};
    for(int i = 0; i < nhit; i++) {
        struck *x = &hit[i];
        const part_t *p = x->part < st->nparts ? &st->part[x->part] : NULL;
        const int program = program_of(st, s, x->part), drum = p && p->kind == DRUMS;
        int k = 0;
        while(snd[k].program != program || snd[k].drum != drum || x->note < snd[k].lo || x->note > snd[k].hi) k++;
        x->slot = k;
        snd[k].part = x->part;
        if(p && p->kind == LINE && p->low < 45) snd[k].bass = 1;
        sum[k] += x->vel; count[k]++;
        const float long_ = (x->n * tick + 0.12f) * powf(2, (x->note - snd[k].note) / 12.0f);
        if(long_ > snd[k].high) snd[k].high = long_;
    }
    for(int k = 0; k < nsnd; k++) {
        sound *z = &snd[k];
        if(!count[k]) continue;                         /* (nobody plays there) */
        z->vel = sum[k] / count[k];
        const int cymbal = z->drum && (z->note == 49 || z->note == 51 || z->note == 53 || z->note == 57), bright = z->drum && (cymbal || z->note == 42 || z->note == 44 || z->note == 46 || z->note == 54 || z->note >= 69);
        const float most = z->drum ? (cymbal ? tiny ? 0.9f : 1.6f : tiny ? 0.4f : 0.6f) : tiny ? 1.2f : 2.5f;
        if(z->drum || z->high > most) z->high = most;
        z->rate = (z->bass ? 5 : bright ? 2 : 3) + tiny;
    }
    for(int i = 0; i < nhit; i++) hit[i].gain /= loudness(snd[hit[i].slot].vel);
    return 1;
}

static void lay_out(void) {                             /* the patterns: whole bars, a new one where the song comes back to */
    const int bar = rows_a_beat * beats_in, whole = ROWS / bar * bar, rows = bars * bar, back = around ? before * bar : 0;
    npat = 0;
    for(int r = 0; r < rows && npat < 129; ) {
        pat_at[npat++] = r;
        r += r < back && r + whole > back ? back - r : whole;
    }
    pat_at[npat] = around ? rows : pat_at[npat - 1] + ROWS;
}

static void listen(void) {                              /* the next sound begun */
    sound *z = &snd[making];
    got = past_at = 0;
    need = z->vel ? (int)(z->high * RATE / z->rate) : 0;
    if(!need) return;
        ntaps = 24 * z->rate + 1;
    skip = ntaps / 2 + 1;                               /* (the filter's delay) */
    float all = 0;
    for(int i = 0; i < ntaps; i++) {
        const float x = (i - ntaps / 2) * 3.14159265f, w = 6.2831853f * i / (ntaps - 1);
        fir[i] = (x ? sinf(x * 0.88f / z->rate) / x : 0.88f / z->rate) * (0.42f - 0.5f * cosf(w) + 0.08f * cosf(2 * w));
        all += fir[i];
    }
    for(int i = 0; i < ntaps; i++) fir[i] /= all;
    memset(past, 0, sizeof(past));
    band_tone(z->part == MAXPARTS ? -1 : z->part, z->note, z->vel);
}

int export_mod_start(const char *path, const song_t *s, const style_t *st, const uint8_t *level, const uint8_t *volume, int tune, int small, int round, char *error) {
    export_mod_stop();
    song_t *mine = malloc(sizeof(song_t));
    if(mine == NULL) { snprintf(error, 80, "There is no memory for it"); return -1; }
    *mine = *s;
    if(round) mine->ending = 0;
    tiny = small != 0; around = round; nch = small ? 16 : MOST;
    beats_in = st->beats;
    nhit = 0;
    const char *why = NULL;
    if(!find_notes(mine, st, level, volume, tune)) why = "There is no memory for it";
    else if(nhit == 0) why = "There is nothing to hear in it";
    else if(!share_out(st, mine)) why = "It has too many sounds for a MOD file";
    for(int i = 0; i < nhit; i++) if(hit[i].part >= st->nparts) hit[i].part = MAXPARTS;     /* (the tune) */
    for(int k = 0; k < nsnd; k++) if(snd[k].part >= st->nparts) snd[k].part = MAXPARTS;
    sides = 0;                                          /* two bits a player: 1 the left, 2 the right, 3 both, 0 either */
    for(int p = 0; p < st->nparts; p++) {
        const part_t *x = &st->part[p];
        const int both = x->kind == DRUMS || (x->kind == LINE && x->low < 45);
        sides |= (both ? 3 : x->pan < -9 ? 1 : x->pan > 9 ? 2 : 0) << (2 * p);
    }
    tempo = mine->tempo ? mine->tempo : st->usual;
    const int ticks = tempo > 127 ? 24 : 48;
    tempo = tempo * ticks / 24;
    if(tempo > 255) tempo = 255;
    rows_a_beat = 8;
    if(!why) {
        lay_out();
        if(npat > 128) { rows_a_beat = 4; lay_out(); }
        if(npat > 128) why = "It is too long for a MOD file";
    }
    speed = ticks / rows_a_beat;
    snprintf(title, sizeof(title), "%.20s", s->title);
    free(mine);
    if(!why) {
        fir = malloc((24 * 7 + 1) * sizeof(float));
        tone = malloc((int)(2.5f * RATE / 2 + 64) * sizeof(int16_t));
        if(fir == NULL || tone == NULL) why = "There is no memory for it";
    }
    if(!why && band_tones(1)) why = "The band is not ready";
    if(!why) {
        snprintf(where, sizeof(where), "%s", path);
        file = fopen(path, "wb");
        static const uint8_t none[512];
        long n = 1084 + (long)npat * ROWS * 4 * nch;
        if(file == NULL) why = "It could not be written";
        for(; !why && n > 0; n -= 512) if(fwrite(none, 1, n > 512 ? 512 : n, file) == 0) why = "The card is full";
    }
    if(why) { snprintf(error, 80, "%s", why); export_mod_stop(); return -1; }
    qsort(hit, nhit, sizeof(struck), by_start);
    making = 0;
    listen();
    return 0;
}

/* ---- the sounds ---- */
static float power(int from, int to) { float e = 0; for(int i = from; i < to; i++) e += (float)tone[i] * tone[i]; return e / (to - from + 1); }

static int round_it(int rate) {                         /* a held sound's last part made to go round: where it starts, or 0 */
    const int n = got, look = rate / 25, fade = rate / 8;
    if(n < rate * 9 / 10) return 0;
    const float was = power(n * 55 / 100, n * 70 / 100), is = power(n * 85 / 100, n);
    if(is < was * 0.55f || is > was * 1.8f || is < 400) return 0;       /* (it is dying away, or swelling) */
    int best = 0;
    float most = -1;
    for(int at = n * 45 / 100; at < n * 60 / 100; at++) {       /* the place whose last moments are most like the end's */
        float xy = 0, yy = 1;
        for(int i = 1; i <= look; i++) { const float a = tone[n - i], b = tone[at - i]; xy += a * b; yy += b * b; }
        const float like = xy / sqrtf(yy);
        if(like > most) { most = like; best = at; }
    }
    best &= ~1;
    for(int i = 1; i <= fade; i++) {                    /* and the end faded into what comes before that place */
        const float a = (float)(fade - i) / fade;
        tone[n - i] = (int16_t)(tone[n - i] * (1 - a) + tone[best - i] * a);
    }
    return best;
}

static int keep(void) {                                 /* the sound as it goes into the file */
    sound *z = &snd[making];
    z->len = z->loop = 0;
    if(got) {                                           /* (none: nobody plays there) */
        const int rate = RATE / z->rate;
        got &= ~1;
        if(!z->drum && z->high >= (tiny ? 1.2f : 2.5f)) z->loop = round_it(rate);
        int peak = 1, last = got;
        for(int i = 0; i < got; i++) if(abs(tone[i]) > peak) peak = abs(tone[i]);
        if(!z->loop) {
            const int fade = got / 8 < rate / 33 ? got / 8 : rate / 33;
            for(int i = 1; i <= fade; i++) tone[got - i] = tone[got - i] * (i - 1) / fade;
            while(last > 2 && abs(tone[last - 1]) < peak / 200) last--;
            last = (last + 1) & ~1;
        }
        z->peak = peak;
        z->len = last;
        int8_t *out = (int8_t *)tone;
        for(int i = 0; i < last; i++) out[i] = (int8_t)(tone[i] * 127 / peak);
        out[0] = out[1] = 0;
        if((int)fwrite(out, 1, last, file) != last) return 0;
    }
    making++;
    if(making < nsnd) listen();
    return 1;
}

static void hear(void) {                                /* a piece of it, through the filter, at its own rate */
    static int16_t buf[LISTEN * 2];
    const int every = snd[making].rate;
    band_tone_more(buf, LISTEN);
    for(int i = 0; i < LISTEN && got < need; i++) {
        past[past_at] = past[past_at + ntaps] = (buf[2 * i] + buf[2 * i + 1]) * 0.5f;
        if(++past_at == ntaps) past_at = 0;
        if(--skip > 0) continue;
        skip = every;
        float y = 0;
        const float *x = past + past_at;
        for(int k = 0; k < ntaps; k++) y += fir[k] * x[k];
        tone[got++] = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
    }
}

/* ---- the patterns ---- */
typedef struct {
    int idle, at, slot;                                 /* silent from this row on; its last note's row and sound */
    int end, left, step;                                /* a held note's end: the row of its next slide, how many are left (0: the
                                                           silence), by how much; end -1: none to come */
} lane;
static lane     ch[MOST];
static uint8_t *cells;                                  /* two patterns: the one being filled, and the next */
static int      filling, lost, hurt, writing;
static uint32_t held;                                   /* the channels with a note still held at the end */

static uint8_t *square(int row, int c) {
    const int p = row >= pat_at[filling + 1];
    if(!writing || row < pat_at[filling] || (p && (filling + 1 >= npat || row >= pat_at[filling + 2]))) return NULL;
    return cells + ((p * ROWS + row - pat_at[filling + p]) * nch + c) * 4;
}
static void fill(int row, int c, int slot, int period, int effect) {
    uint8_t *q = square(row, c);
    if(q == NULL) return;
    q[0] = (slot & 0xF0) | period >> 8; q[1] = period; q[2] = slot << 4 | effect >> 8; q[3] = effect;
}
static void endings(int c, int upto) {                  /* a channel's slides, and its silence, before a row */
    lane *x = &ch[c];
    while(x->end >= 0 && x->end < upto) {
        if(x->left) { fill(x->end++, c, 0, 0, 0xA00 | x->step); x->left--; }
        else { fill(x->end, c, SILENCE, 428, 0); x->end = -1; }
    }
}
static void command(int line, int effect) {             /* a command in a row, where no note has one; if there is no such
                                                           place, in that of the quietest note, which is left out */
    uint8_t *q = cells + line * nch * 4, *quiet = NULL;
    int c = nch - 1;
    while(c >= 0 && ((q[c * 4 + 2] & 15) || q[c * 4 + 3])) c--;
    if(c >= 0) q += c * 4;
    else {
        for(c = nch - 1; c >= 0; c--) {
            uint8_t *x = q + c * 4;
            if((x[2] & 15) == 0xC && (x[1] || (x[0] & 15)) && (quiet == NULL || x[3] < quiet[3])) quiet = x;
        }
        q = quiet ? quiet : q;
        q[0] = q[1] = q[2] = 0;
    }
    q[2] = (q[2] & 0xF0) | effect >> 8;
    q[3] = effect;
}
static int flush(void) {                                /* the pattern being filled is done */
    const int size = ROWS * 4 * nch, rows = pat_at[filling + 1] - pat_at[filling], back = around ? before * rows_a_beat * beats_in : -1;
    for(int c = 0; c < nch; c++) endings(c, pat_at[filling + 1]);
    if(writing) {
        if(pat_at[filling] == back) for(int c = 0; c < nch; c++)    /* (what the end holds is let go as it comes round) */
            if((held >> c & 1) && !cells[c * 4] && !cells[c * 4 + 1]) { cells[c * 4] = (SILENCE & 0xF0) | 428 >> 8; cells[c * 4 + 1] = 428 & 255; cells[c * 4 + 2] |= (SILENCE & 15) << 4; }
        if(filling == 0) { command(0, 0xF00 | speed); command(0, 0xF00 | tempo); }
        if(around && filling == npat - 1) {
            int to = 0;
            while(pat_at[to] != back) to++;
            command(rows - 1, 0xB00 | to);
        } else if(rows < ROWS) command(rows - 1, 0xD00);
        if((int)fwrite(cells, 1, size, file) != size) return 0;
        memmove(cells, cells + size, size);
        memset(cells + size, 0, size);
    }
    filling++;
    return 1;
}

static int period_of(const sound *z, int note) { return (int)(3546895.0f * z->rate / (RATE * powf(2, (note - z->note) / 12.0f)) + 0.5f); }

/* every note given its channel. write 0: only to see how well they fit */
static int place(int write, int both, float scale) {
    const float tick = (float)TPB / (rows_a_beat * speed), second = tempo / 2.5f;       /* (ticks in one) */
    const int end = pat_at[npat], back = around ? before * rows_a_beat * beats_in : 0;
    int turn = 0;
    writing = write; filling = lost = hurt = 0;
    for(int c = 0; c < nch; c++) ch[c] = (lane){-1, -9, -1, -1, 0, 0};
    for(int i = 0; i < nhit; i++) {
        const struck *x = &hit[i];
        const sound *z = &snd[x->slot];
        const int side = x->part == MAXPARTS ? 0 : sides >> (2 * x->part) & 3, two = side == 3 && both;
        if(!z->len) continue;
        for(int s = 0; s < 1 + two; s++) {
            const int half = two ? s : side == 1 || side == 2 ? side - 1 : (turn ^= 1);
            int vol = (int)(x->gain * z->peak * scale * (two ? 0.5f : 1) + 0.5f), at = (int)(x->t / tick + 0.5f), best = -1;
            if(vol < 1) vol = 1;
            if(vol > 64) vol = 64;
            if(at < 0) at = 0;
            int row = at / speed, late = at % speed;
            if(late && (row == 0 || row == back)) late = 0;     /* (no row before it to say what it is) */
            if(row >= end) continue;
            const int period = period_of(z, x->note), first = row - (late != 0);
            const float lasts = z->loop ? 1e6f : z->len * (float)period / 3546895.0f * second;      /* ticks */
            if(z->drum) for(int c = 0; c < nch; c++)    /* (a drum struck again: where it was) */
                if(ch[c].slot == x->slot && ((c & 3) == 1 || (c & 3) == 2) == half && ch[c].at < first) best = c;
            for(int k = 0; k < 2 && best < 0; k++) for(int c = 0; c < nch; c++)
                if((((c & 3) == 1 || (c & 3) == 2) == half) != k && ch[c].idle <= first && (best < 0 || ch[c].idle > ch[best].idle)) best = c;
            if(best < 0) {                              /* the one nearest its end gives way */
                late = 0;
                row = (at + speed / 2) / speed;
                if(row >= end) row = end - 1;
                for(int c = 0; c < nch; c++) if(ch[c].at < row && (best < 0 || ch[c].idle < ch[best].idle)) best = c;
                if(best < 0) { lost++; continue; }
                if(ch[best].idle - row > 2) hurt++;
            }
            const int from = row - (late != 0);
            while(write && from >= pat_at[filling + 1]) if(!flush()) return 0;
            lane *q = &ch[best];
            endings(best, from);
            if(late) { fill(from, best, x->slot + 1, 0, 0xC00 | vol); fill(row, best, 0, period, 0xED0 | late); }
            else fill(row, best, x->slot + 1, period, 0xC00 | vol);
            q->at = row; q->slot = x->slot; q->end = -1;
            q->idle = row + (int)((late + lasts) / speed) + 2;
            const float n = x->n / tick;
            if(!z->drum && n < lasts) {                 /* its end is heard */
                int r = (int)((at + n) / speed + 0.5f);
                if(r <= row) r = row + 1;
                q->step = (vol + speed - 2) / (speed - 1);
                if(q->step > 15) q->step = 15;
                q->left = (vol + q->step * (speed - 1) - 1) / (q->step * (speed - 1));
                q->end = r;
                q->idle = r + q->left + 1;
            }
        }
    }
    held = 0;
    for(int c = 0; c < nch; c++) if(ch[c].end >= 0 && ch[c].end + ch[c].left >= end) held |= 1u << c;
    while(write && filling < npat) if(!flush()) return 0;
    return 1;
}

static void number(uint8_t *p, uint32_t v) { p[0] = v >> 8; p[1] = v; }
static int finish(void) {
    static const char *const said[] = {"The Maximite Orchestra", "Sounds: MuseScore", "General, MIT licence"};
    float top = 0;
    for(int i = 0; i < nhit; i++) { const float v = hit[i].gain * snd[hit[i].slot].peak; if(v > top) top = v; }
    const float scale = 64 * 1.4f / top;                /* (the few loudest all at 64) */
    static const uint8_t silent[2];
    if(fwrite(silent, 1, 2, file) != 2 || fseek(file, 1084, SEEK_SET)) return 0;
    cells = calloc(2, ROWS * 4 * nch);
    if(cells == NULL) return 0;
    int both = nch == MOST;
    if(both) { place(0, 1, scale); if((lost + hurt) * 100 > nhit) both = 0; }
    place(0, both, scale);                              /* (and what is held at the end) */
    const int ok = place(1, both, scale);
    free(cells);
    cells = NULL;
    if(!ok) return 0;
    uint8_t h[1084] = {0};
    memcpy(h, title, strlen(title));
    for(int k = 0; k < SILENCE; k++) {
        uint8_t *q = h + 20 + 30 * k;
        const sound *z = k < nsnd ? &snd[k] : NULL;
        char name[23];
        if(k < 3) snprintf(name, sizeof(name), "%s", said[k]);
        else if(z && z->len) snprintf(name, sizeof(name), "%s", program_name(z->program));
        else name[0] = 0;
        memcpy(q, name, strlen(name));
        number(q + 22, z ? z->len / 2 : k == SILENCE - 1);
        q[25] = z && z->len ? 64 : 0;
        number(q + 26, z ? z->loop / 2 : 0);
        number(q + 28, z && z->loop ? (z->len - z->loop) / 2 : 1);
    }
    h[950] = npat; h[951] = 127;
    for(int p = 0; p < npat; p++) h[952 + p] = p;
    char sign[5];
    snprintf(sign, sizeof(sign), "%02dCH", nch);
    memcpy(h + 1080, sign, 4);
    return fseek(file, 0, SEEK_SET) == 0 && fwrite(h, 1, 1084, file) == 1084;
}

/* ---- a piece at a time ---- */
static void tidy(void) {
    band_tones(0);
    free(hit); free(fir); free(tone);
    hit = NULL; fir = NULL; tone = NULL; nhit = 0;
}
int export_mod(char *error) {
    if(file == NULL) return -1;
    int ok = 1;
    if(making < nsnd) {
        if(got < need) hear(); else ok = keep();
        if(ok) return 1;
    } else ok = finish();
    if(ferror(file)) ok = 0;
    if(fclose(file)) ok = 0;
    file = NULL;
    tidy();
    if(ok) return 0;
    remove(where);
    snprintf(error, 80, "The card would not take it");
    return -1;
}
void export_mod_stop(void) {
    if(file) { fclose(file); remove(where); }
    file = NULL;
    tidy();
}
int export_mod_done(void) {
    float all = 0, so_far = 0;
    for(int k = 0; k < nsnd; k++) { const float t = snd[k].vel ? snd[k].high + 0.1f : 0; all += t; if(k < making) so_far += t; }
    if(making < nsnd && need) so_far += snd[making].high * got / need;
    return all > 0 ? (int)(100 * so_far / all) : 0;
}
