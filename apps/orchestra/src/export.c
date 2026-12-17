/* export.c: songs as MIDI and WAV files (export.h). The MIDI file is host/arrange.py's, event for event.
   MIT License, as cmm2img.h. */
#include "export.h"
#include "band.h"
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* ---- MIDI ---- */
static sounded *heard;                                  /* one player's notes */
static int      nheard, room, want, undone, full;
static void on(int part, int32_t t, int note, int vel) {
    if(part != want || full) return;
    if(nheard == room) {
        sounded *more = realloc(heard, (room + 500) * sizeof(sounded));
        if(more == NULL) { full = 1; return; }
        heard = more; room += 500;
    }
    heard[nheard] = (sounded){t, -1, note, vel, nheard};
    nheard++;
}
static void off(int part, int32_t t, int note) {        /* (the first struck is the first to end) */
    if(part != want) return;
    while(undone < nheard && heard[undone].n >= 0) undone++;
    for(int i = undone; i < nheard; i++) if(heard[i].n < 0 && heard[i].note == note) { heard[i].n = t - heard[i].t; return; }
}
static int by_time(const void *a, const void *b) {
    const sounded *x = a, *y = b;
    return x->t != y->t ? (x->t < y->t ? -1 : 1) : (int)x->order - (int)y->order;
}

int notes_of(arranger *a, const song_t *s, const style_t *st, const uint8_t *level, int p, const sounded **out) {
    nheard = undone = full = 0;
    want = p;
    a->song = s; a->style = st; a->on = on; a->off = off; a->loop = 0;
    for(int i = 0; i < MAXPARTS; i++) a->level[i] = level[i];
    arr_order(a, -1);
    if(p < st->nparts) {
        arr_start(a);
        for(int i = 0; i < a->nsteps; i++) arr_bar(a, i);
        arr_end(a, a->nsteps);
    } else for(int b = 0; b < a->nsteps; b++) {         /* the tune, each time through */
        const int size = st->beats * UNITS, from = b * st->beats * TPB, bar = a->step[b].bar;
        if(a->step[b].section == S_INTRO || bar < 0) continue;
        for(int i = 0; i < s->nnotes; i++) {
            const note_t *n = &s->note[i];
            if(n->at < bar * size || n->at >= (bar + 1) * size) continue;
            const int32_t t = from + (n->at - bar * size) * (TPB / UNITS);
            const double t0 = arr_swing(st, t), t1 = arr_swing(st, t + n->len * (TPB / UNITS));
            on(p, (int32_t)t0, n->pitch, n->vel);
            if(nheard) heard[nheard - 1].n = (int32_t)((t1 - t0) * 0.97);
        }
    }
    if(full) return -1;
    int32_t next[128];
    for(int i = 0; i < 128; i++) next[i] = 1 << 30;
    if(nheard) qsort(heard, nheard, sizeof(sounded), by_time);
    for(int i = nheard - 1; i >= 0; i--) {              /* (a note ends before it is struck again) */
        sounded *n = &heard[i];
        int32_t most = next[n->note] - n->t - 1;
        if(n->n > most) n->n = most;
        if(n->n < 1) n->n = 1;
        next[n->note] = n->t;
    }
    *out = heard;
    return nheard;
}
void notes_done(void) { free(heard); heard = NULL; room = 0; }

typedef struct { int32_t t; uint8_t kind, a, b, c; } event;     /* kind: the order at one tick; 2 a note's end, 3 its start */
static int by_event(const void *a, const void *b) {
    const event *x = a, *y = b;
    if(x->t != y->t) return x->t < y->t ? -1 : 1;
    if(x->kind != y->kind) return x->kind - y->kind;
    return x->b - y->b;
}

static FILE *file;
static uint32_t length;                                 /* of the track being written */
static void byte(int c) { putc(c, file); length++; }
static void bytes(const void *p, int n) { for(int i = 0; i < n; i++) byte(((const uint8_t *)p)[i]); }
static void number(uint32_t v, int n) { while(n--) byte(v >> (8 * n) & 255); }
static void wait(uint32_t v) { for(int k = 3; k > 0; k--) if(v >> (7 * k)) byte((v >> (7 * k) & 127) | 128); byte(v & 127); }
static void named(const char *s) { wait(0); byte(0xFF); byte(3); wait(strlen(s)); bytes(s, strlen(s)); }
static long track(void) { long at; bytes("MTrk", 4); at = ftell(file); number(0, 4); length = 0; return at; }
static void track_end(long at) {
    number(0x00FF2F00, 4);
    const uint32_t n = length;
    fseek(file, at, SEEK_SET); number(n, 4); fseek(file, 0, SEEK_END);
}

int export_midi(const char *path, const song_t *s, const style_t *st, const uint8_t *level, const uint8_t *volume, int tune, char *error) {
    arranger *a = malloc(sizeof(arranger));
    int tracks = 1, bad = a == NULL;
    if(tune) tune = s->nnotes > 0;
    for(int p = 0; p < st->nparts; p++) tracks += volume[p] > 0;
    tracks += tune;
    file = bad ? NULL : fopen(path, "wb");
    if(file == NULL) { snprintf(error, 80, bad ? "There is no memory for it" : "It could not be written"); free(a); return -1; }
    bytes("MThd", 4); number(6, 4); number(1, 2); number(tracks, 2); number(TPB, 2);
    long at = track();
    const uint32_t beat = 60000000 / (s->tempo ? s->tempo : st->usual);
    named(s->title);
    wait(0); number(0xFF5103, 3); number(beat, 3);
    wait(0); number(0xFF5804, 3); number(st->beats, 1); number(0x021808, 3);
    track_end(at);
    for(int p = 0, k = 0; p <= st->nparts && !bad; p++) {
        const part_t *x = p < st->nparts ? &st->part[p] : NULL;
        if(x ? volume[p] == 0 : !tune) continue;
        const int drums = x && x->kind == DRUMS, ch = drums ? 9 : k < 9 ? k : k + 1, v = x ? volume[p] : s->loudness;
        const int low = x && x->kind == LINE && x->low < 45, program = x ? x->program : s->melody;
        k++;
        const sounded *heard;
        const int nheard = notes_of(a, s, st, level, p, &heard);
        event *e = nheard < 0 ? NULL : malloc((2 * nheard + 1) * sizeof(event));
        if(e == NULL) { bad = 1; break; }
        int ne = 0;
        for(int i = 0; i < nheard; i++) {
            int loud = heard[i].vel;
            if(drums) { loud = loud * v / 80; loud = loud < 1 ? 1 : loud > 127 ? 127 : loud; }     /* (two kits share channel 10) */
            e[ne++] = (event){heard[i].t, 3, 0x90 | ch, heard[i].note, loud};
            e[ne++] = (event){heard[i].t + heard[i].n, 2, 0x80 | ch, heard[i].note, 0};
        }
        qsort(e, ne, sizeof(event), by_event);
        at = track();
        named(x ? x->name : "melody");
        wait(0); byte(0xC0 | ch); byte(program > 127 ? program - 128 : program);
        wait(0); byte(0xB0 | ch); byte(7); byte(drums ? 100 : v * 127 / 100);
        wait(0); byte(0xB0 | ch); byte(10); byte(drums || !x ? 64 : 64 + x->pan * 63 / 100);
        wait(0); byte(0xB0 | ch); byte(91); byte(drums || low ? 0 : 64);
        int32_t now = 0;
        for(int i = 0; i < ne; i++) { wait(e[i].t - now); now = e[i].t; byte(e[i].a); byte(e[i].b); byte(e[i].c); }
        track_end(at);
        free(e);
    }
    notes_done(); free(a);
    if(ferror(file)) { bad = 1; snprintf(error, 80, "The card would not take it"); } else if(bad) snprintf(error, 80, "There is no memory for it");
    if(fclose(file) && !bad) { bad = 1; snprintf(error, 80, "The card would not take it"); }
    if(bad) remove(path);
    return bad ? -1 : 0;
}

/* ---- WAV ---- */
#define FRAMES 8192                                     /* 32 KB at a time, in step with the card's sectors */
#define HEAD   512                                      /* so the header is a sector, most of it a chunk that says nothing */
static char     wav_path[300];
static int      wav = -1;
static int16_t *piece;
static uint32_t frames;

static void header(uint8_t *h) {
    const uint32_t data = frames * 4, rate = 44100, quick = 176400, riff = HEAD - 8 + data, fmt = 16, junk = HEAD - 36 - 8 - 8;
    memset(h, 0, HEAD);
    memcpy(h, "RIFF", 4); memcpy(h + 4, &riff, 4); memcpy(h + 8, "WAVEfmt ", 8); memcpy(h + 16, &fmt, 4);
    h[20] = 1; h[22] = 2; memcpy(h + 24, &rate, 4); memcpy(h + 28, &quick, 4); h[32] = 4; h[34] = 16;
    memcpy(h + 36, "JUNK", 4); memcpy(h + 40, &junk, 4);
    memcpy(h + HEAD - 8, "data", 4); memcpy(h + HEAD - 4, &data, 4);
}

int export_wav_start(const char *path, const song_t *s, char *error) {
    export_wav_stop();
    frames = 0;
    piece = malloc(FRAMES * 4);
    if(piece == NULL) { snprintf(error, 80, "There is no memory for it"); return -1; }
    snprintf(wav_path, sizeof(wav_path), "%s", path);
    wav = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    header((uint8_t *)piece);
    if(wav < 0 || write(wav, piece, HEAD) != HEAD) { export_wav_stop(); snprintf(error, 80, "It could not be written"); return -1; }
    if(band_export(s)) { export_wav_stop(); snprintf(error, 80, "The band is not ready"); return -1; }
    return 0;
}

int export_wav(char *error) {
    if(wav < 0) return -1;
    const int n = band_export_piece(piece, FRAMES);
    if(n && write(wav, piece, n * 4) != n * 4) { export_wav_stop(); snprintf(error, 80, "The card is full"); return -1; }
    frames += n;
    if(n == FRAMES) return 1;
    header((uint8_t *)piece);                           /* (now its length is known) */
    const int good = lseek(wav, 0, SEEK_SET) == 0 && write(wav, piece, HEAD) == HEAD;
    const int shut = close(wav);
    wav = -1;
    band_export_end();
    free(piece); piece = NULL;
    if(good && shut == 0) return 0;
    remove(wav_path);
    snprintf(error, 80, "The card would not take it");
    return -1;
}

void export_wav_stop(void) {
    if(wav >= 0) { close(wav); remove(wav_path); band_export_end(); }
    wav = -1;
    free(piece);
    piece = NULL;
}
uint32_t export_wav_ms(void) { return (uint32_t)((uint64_t)frames * 1000 / 44100); }
