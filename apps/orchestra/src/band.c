/* band.c: the band playing live (band.h). MIT License, as cmm2img.h.

   A style can be changed while the music plays. The new one's drums, bass and first chords player load as the old band plays
   on, and it comes in at the next bar after that; its other players join as their instruments come. At that bar, what the old band had ready for that bar and beyond is thrown away. The two have channels of their own in the mixer (a bank each), as the notes of
   the old one's last bars are still waiting in the queue then. If the memory will not hold both, the old band's players
   leave one by one, the strings and solo instruments first, the bass and drums last. An instrument nobody needs any more is
   given back a few seconds later, when its last note has died away. */
#include "band.h"
#include "plat.h"
#include "sampler.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TUNE  13                                        /* the mixer's channel for the tune */
#define HEAR  14                                        /* and for a chord tapped on the screen; the players': 0 up, and 16 up */
#define QUEUE 4096
#define SPARE 160000                                    /* memory the instruments leave for the rest of the program */
#define PIECE 32768                                     /* read from the card at a time */

typedef struct { uint32_t at; uint8_t ch, note, vel; } event;   /* vel 0: the note's end */
static event    q[QUEUE];                               /* in order of time, from head to tail */
static volatile uint32_t head, tail;                    /* (the interrupt moves head, the main code tail) */
static volatile uint32_t now;                           /* the sample being made */

typedef struct { const style_t *st; int bank; uint8_t vol[MAXPARTS], level[MAXPARTS]; } outfit;
static outfit         cur, next;                        /* the style playing, and the one to come (st NULL: none) */
static const song_t  *song;
static arranger       arr;
static uint32_t       rate;
static int            voices_allowed;
static char           folder[200], problem[80];
static const char    *inst = "inst";
const char *band_inst(void) { return inst; }
static int            pace;                             /* the tempo the bars are made at */
static int            playing, made, ended, first_heard, recording, once;
static int            tune_program = -1, tune_volume = 80, tune_silent;
static uint32_t       barat[MAXBARS * 9 + 18];          /* the sample each bar made starts on, and the one after */
static double         spt[MAXBARS * 9 + 18];            /* samples a tick in it */
static uint32_t       lastnote;                         /* the last event's sample */

static int channel_of(const outfit *o, int part) { return part + 16 * o->bank; }

/* ---- the instruments ---- */
/* Each recording of an instrument has a block of memory of its own, 250 KB at the most: in one piece the strings are 2 MB,
   and after a few changes of style there was no such piece left on the G3 with 2.7 MB free. */
typedef struct {
    int      program;
    uint32_t size, got;                                 /* of the file, and how much of it is in memory */
    ins_file *head;                                     /* its header and zones */
    int16_t **piece;                                    /* each zone's samples */
    int      zone;                                      /* the one being read */
    uint32_t start;                                     /* where in the file it starts */
    int      f;                                         /* the open file, and 1; 0: none */
    int      failed;                                    /* 1 not to be had; 2 given up for the next style's; 3 no room while it plays */
    int      dying;                                     /* needed no more: freed at the sample when */
    uint32_t when;
} tool;
static tool tools[40];
static int  tidied;                                     /* 1 once the memory has been put in order for this style */
static int  ntools;

static int in_style(const style_t *st, int program) {
    if(st) for(int p = 0; p < st->nparts; p++) if(st->part[p].program == program) return 1;
    return 0;
}
static int whole(const tool *t) { return t->head && !t->failed && t->got == t->size; }
static tool *tool_of(int program) {
    for(int t = 0; t < ntools; t++) if(tools[t].program == program) return &tools[t];
    return NULL;
}

static int essential(const style_t *st, int program) {  /* the players a style can come in with: its drums, bass and chords */
    int drums = -1, bass = -1, chords = -1;
    for(int p = 0; st && p < st->nparts; p++) {
        const part_t *x = &st->part[p];
        if(x->kind == DRUMS && drums < 0) drums = x->program;
        if(x->kind == LINE && x->low < 45 && bass < 0) bass = x->program;
        if(x->kind == CHORDS && !x->legato && chords < 0) chords = x->program;
    }
    return program == drums || program == bass || program == chords || program == tune_program;
}
static int later(const tool *t) { return t->dying || t->failed == 2 || (next.st && !essential(next.st, t->program)); }

static void ask_for(int program) {
    if(program < 0 || tool_of(program) || ntools == (int)(sizeof(tools) / sizeof(tools[0]))) return;
    memset(&tools[ntools], 0, sizeof(tool));
    tools[ntools++].program = program;
}

static void drop(int t) {                               /* an instrument given back: nothing in the mixer may use it after */
    tool *x = &tools[t];
    if(x->head) {
        plat_lock(); smp_forget(x->head); plat_unlock();
        for(int i = 0; i < x->head->zones; i++) free(x->piece[i]);
        free(x->piece);
        free(x->head);
    }
    if(x->f) close(x->f - 1);
    x->head = NULL; x->piece = NULL; x->f = 0; x->got = 0; x->zone = 0;
}

static void refit(void) {                               /* the list made what the two styles and the tune need */
    const uint32_t when = playing ? barat[made] + 3 * rate : now;
    tidied = 0;
    const style_t *const of[] = {next.st ? next.st : cur.st, cur.st};
    for(int t = 0; t < ntools; t++) {
        tool *x = &tools[t];
        if(in_style(cur.st, x->program) || in_style(next.st, x->program) || x->program == tune_program) {
            x->dying = 0;
            if((x->failed & 1) || (x->failed == 2 && !next.st)) { drop(t); x->failed = 0; }   /* (it may be had now) */
        } else if(!x->dying) { x->dying = 1; x->when = when; }
    }
    for(int k = 0; k < 2; k++) for(int pass = 0; of[k] && pass < 3; pass++)      /* a chords player first: taps are heard by it */
        for(int p = 0; p < of[k]->nparts; p++) {
            const int program = of[k]->part[p].program, main = essential(of[k], program);
            if((pass == 0 && main && of[k]->part[p].kind == CHORDS) || (pass == 1 && main) || pass == 2) ask_for(program);
        }
    ask_for(tune_program);
}

static int bury(void) {                                 /* those whose time has come: 1 if any is still waiting */
    int waiting = 0;
    for(int t = 0; t < ntools; t++) {
        if(tools[t].failed == 2 && tools[t].head) { if((int32_t)(now - tools[t].when) < 0) waiting = 1; else drop(t); }   /* (make_room's) */
        if(!tools[t].dying) continue;
        if(playing && (int32_t)(now - tools[t].when) < 0) { waiting = 1; continue; }
        drop(t);
        tools[t--] = tools[--ntools];
    }
    return waiting;
}

static int make_room(void) {                            /* for the next style: one of this one's players leaves. 0: none can */
    int worst = -1, least = 1 << 30;
    for(int t = 0; next.st && t < ntools; t++) {
        if(!whole(&tools[t]) || in_style(next.st, tools[t].program) || tools[t].program == tune_program) continue;
        for(int p = 0; p < cur.st->nparts; p++) if(cur.st->part[p].program == tools[t].program) {
            const part_t *x = &cur.st->part[p];
            int worth = x->kind == DRUMS ? 4 : x->kind == LINE && x->low < 45 ? 3 : x->kind == LINE ? 1 : x->legato ? 0 : 2;
            if(worth < least) { least = worth; worst = t; }
        }
    }
    if(worst < 0) return 0;
    for(int p = 0; p < cur.st->nparts; p++) if(cur.st->part[p].program == tools[worst].program) {
        plat_lock();
        smp_let(channel_of(&cur, p));                   /* (its notes fade, and its samples go after them) */
        smp_instrument(channel_of(&cur, p), NULL, 0);
        plat_unlock();
    }
    tools[worst].failed = 2;
    tools[worst].when = now + rate / 3;
    return 1;
}

static void hand_out(int ch, int program) {             /* a channel its instrument, if it is there */
    const tool *t = tool_of(program);
    if(t && whole(t)) { plat_lock(); smp_pieces(ch, t->head, (const int16_t *const *)t->piece); plat_unlock(); }
}
static void give(void) {                                /* every channel what it plays, as it comes */
    const style_t *st = next.st ? next.st : cur.st;
    int tap = -1;
    for(int p = 0; cur.st && p < cur.st->nparts; p++) hand_out(channel_of(&cur, p), cur.st->part[p].program);
    for(int legato = 0; legato < 2; legato++) for(int p = 0; st && p < st->nparts && tap < 0; p++) {
        const tool *t = tool_of(st->part[p].program);
        if(st->part[p].kind == CHORDS && st->part[p].legato == legato && t && whole(t)) tap = st->part[p].program;
    }
    hand_out(HEAR, tap);
    hand_out(TUNE, tune_program);
}

static void mix_part(const outfit *o, int p) {
    const part_t *x = &o->st->part[p];
    smp_channel(channel_of(o, p), o->vol[p] * 127 / 100, 64 + x->pan * 63 / 100, !(x->kind == DRUMS || (x->kind == LINE && x->low < 45)));
}
static void mix_tune(int louder) { smp_channel(TUNE, louder && tune_volume < 40 ? 50 : tune_silent && !louder ? 0 : tune_volume * 127 / 100, 68, 1); }

static void come_in(void) {                             /* cur's players take their channels */
    for(int p = 0; p < cur.st->nparts; p++) {
        int ch = channel_of(&cur, p);
        plat_lock();
        smp_instrument(ch, NULL, 0);
        smp_kit(ch, cur.st->part[p].kind == DRUMS);
        plat_unlock();
        arr.level[p] = cur.level[p];
        mix_part(&cur, p);
    }
    give();
}

static void dress(outfit *o, const style_t *st) {
    o->st = st;
    for(int p = 0; p < st->nparts; p++) { o->vol[p] = st->part[p].volume; o->level[p] = NORMAL; }
}

void band_style(const style_t *st) {
    if(playing && cur.st && !recording) {               /* (it comes in when it is ready: make_bar) */
        next.bank = !cur.bank;
        dress(&next, st);
        refit();
        return;
    }
    band_stop();
    next.st = NULL;
    dress(&cur, st);
    refit();
    bury();
    come_in();
}
static int came;
int band_waiting(void) { return next.st != NULL; }
int band_came(void) { return came; }
int band_uses(const style_t *st) { return st == cur.st || st == next.st; }
void band_refit(void) { refit(); give(); }

int band_loading(int *of) {
    int n = 0, all = 0;
    for(int t = 0; t < ntools; t++) if(!later(&tools[t])) { all++; if(!tools[t].failed && !whole(&tools[t])) n++; }
    if(of) *of = all;
    return n;
}

const char *band_error(void) {
    static char said[80];
    if(!problem[0]) return NULL;
    strcpy(said, problem);
    problem[0] = 0;
    return said;
}

enum { READ, NO_ROOM, NO_GOOD };
static void *room_for(uint32_t n) {                     /* n bytes, if SPARE are free after them (a song must always save) */
    void *p = malloc(n);
    void *volatile spare = p ? malloc(SPARE) : NULL;    /* (volatile: else gcc, seeing it freed unused, never asks) */
    const int enough = spare != NULL;
    free(spare);
    if(!enough) { free(p); p = NULL; }
    return p;
}
static int take_in(tool *x, const uint8_t *from, uint32_t n) {     /* n bytes of its file, from x->got on, to where they belong */
    if(x->got == 0) {
        const ins_file *h = (const ins_file *)from;
        const uint32_t top = sizeof(ins_file) + (n < sizeof(ins_file) ? 0 : h->zones) * sizeof(ins_zone);
        if(n < sizeof(ins_file) || n < top || h->magic != INS_MAGIC || h->version != INS_VERSION || h->zones == 0 || x->size < top + h->samples * 2) return NO_GOOD;
        ins_file *head = room_for(top);
        int16_t **piece = calloc(h->zones, sizeof(*piece));
        if(head == NULL || piece == NULL) { free(head); free(piece); return NO_ROOM; }
        memcpy(head, from, top);
        x->head = head; x->piece = piece; x->zone = 0;
        x->got = x->start = top;
        from += top; n -= top;
    }
    while(n && x->zone < x->head->zones) {
        const ins_zone *z = &x->head->zone[x->zone];
        const uint32_t len = (z->end - z->start + 2) * 2, at = x->got - x->start, some = n < len - at ? n : len - at;
        if(z->end < z->start || len > x->size || x->start != sizeof(ins_file) + x->head->zones * sizeof(ins_zone) + z->start * 2) return NO_GOOD;   /* (mkinst.py puts them in order) */
        if(x->piece[x->zone] == NULL && (x->piece[x->zone] = room_for(len)) == NULL) return NO_ROOM;
        memcpy((uint8_t *)x->piece[x->zone] + at, from, some);
        x->got += some; from += some; n -= some;
        if(at + some == len) { x->start += len; x->zone++; }
    }
    x->got += n;                                        /* (nothing comes after the last) */
    if(x->got == x->size) {
        if(x->zone < x->head->zones) return NO_GOOD;
        for(int i = 0; i < x->head->zones; i++) {       /* (counted from their own beginnings now) */
            ins_zone *z = &x->head->zone[i];
            z->end -= z->start;
            if(z->loop != 0xFFFFFFFFu) z->loop -= z->start;
            z->start = 0;
        }
    }
    return READ;
}

static int load_piece(void) {                           /* 1 if it read something */
    static uint8_t block[PIECE] __attribute__((aligned(32)));
    int waiting = bury();
    for(int t = 0; t < ntools; t++) {
        tool *x = &tools[t];
        char path[260];
        if(x->failed || later(x) || whole(x)) continue;
        if(!x->f) {
            snprintf(path, sizeof(path), "%s%s/%s.ins", folder, inst, program_name(x->program));
            x->f = open(path, O_RDONLY) + 1;            /* (not fopen: the C library reads a block in 1 KB steps, or bytes) */
            if(x->f <= 0) { x->f = 0; snprintf(problem, sizeof(problem), "%s.ins is not on the card", program_name(x->program)); x->failed = 1; return 1; }
            x->size = (uint32_t)lseek(x->f - 1, 0, SEEK_END);
        }
        const uint32_t from = x->got & ~(uint32_t)(PIECE - 1), n = x->size - from < PIECE ? x->size - from : PIECE;
        int r = lseek(x->f - 1, from, SEEK_SET) == (off_t)from && read(x->f - 1, block, n) == (ssize_t)n ? take_in(x, block + (x->got - from), n - (x->got - from)) : NO_GOOD;
        if(r == NO_ROOM) {
            if(waiting || make_room()) return 1;        /* (tried again, from where it is) */
            if(!playing && !tidied) {                   /* (there may be room, but in pieces: all of them loaded again) */
                for(int i = 0; i < ntools; i++) { drop(i); tools[i].failed = 0; }
                tidied = 1;
                give();
                return 1;
            }
            snprintf(problem, sizeof(problem), "No memory for %s", program_name(x->program));
            drop(t);
            x->failed = playing ? 3 : 1;
        } else if(r == NO_GOOD) {
            snprintf(problem, sizeof(problem), "Could not read %s.ins", program_name(x->program));
            drop(t);
            x->failed = 1;
        } else if(x->got == x->size) { close(x->f - 1); x->f = 0; give(); }
        return 1;
    }
    return 0;
}

/* ---- the notes' queue ---- */
static void put(uint32_t at, int ch, int note, int vel) {
    plat_lock();
    if(tail - head < QUEUE - 1) {
        uint32_t i = tail;
        while(i != head && (int32_t)(q[(i - 1) % QUEUE].at - at) > 0) { q[i % QUEUE] = q[(i - 1) % QUEUE]; i--; }
        event *e = &q[i % QUEUE];
        e->at = at; e->ch = ch; e->note = note; e->vel = vel;
        tail++;
    }
    plat_unlock();
}

static volatile int exporting;
static void make(int16_t *buf, uint32_t frames) {
    while(frames) {
        int n = frames > SMP_BLOCK ? SMP_BLOCK : (int)frames;
        int32_t wait;
        while(head != tail && (int32_t)(q[head % QUEUE].at - now) < 4) {
            const event *e = &q[head % QUEUE];
            if(e->vel) smp_note_on(e->ch, e->note, e->vel); else smp_note_off(e->ch, e->note);
            head++;
        }
        if(head != tail && (wait = (int32_t)(q[head % QUEUE].at - now)) < n) n = (wait + 4) & ~7;
        if(n < 8) n = 8;
        smp_mix(buf, n);
        buf += 2 * n;
        now += n;
        frames -= n;
    }
}

void band_fill(int16_t *buf, uint32_t frames) { if(exporting) memset(buf, 0, frames * 4); else make(buf, frames); }

/* ---- playing ---- */
static uint32_t sample_of(int32_t tick) {               /* by the tempo of the bar it is in */
    int size = cur.st->beats * TPB, k = tick / size;
    if(k > made) k = made;                              /* (the bar being made is made - 1; its end is known) */
    return barat[k] + (int32_t)((tick - k * size) * spt[k]);
}
static int      leaving;                                /* 1 as a style gives out its last notes: none from here on */
static uint32_t line;
static void on(int part, int32_t tick, int note, int vel) {
    uint32_t at = sample_of(tick);
    if(!leaving || (int32_t)(at - line) < 0) put(at, channel_of(&cur, part), note, vel);
}
static void off(int part, int32_t tick, int note) {
    uint32_t at = sample_of(tick);
    if((int32_t)(at - lastnote) > 0) lastnote = at;
    put(at, channel_of(&cur, part), note, 0);
}
static int kit_channel(void) {
    for(int p = 0; p < cur.st->nparts; p++) if(cur.st->part[p].kind == DRUMS) return channel_of(&cur, p);
    return -1;
}

static void tune_bar(int k) {                           /* the tune's notes of a bar, or the ticks of a recording's */
    const step_t *at = &arr.step[k];
    const int size = cur.st->beats * UNITS, start = k * cur.st->beats * TPB;
    if(at->bar < 0 || at->section == S_INTRO) return;
    if(recording) {
        int kit = kit_channel();
        if(kit >= 0 && song_at(song, at->bar * song->beats + song->beats - 1) == NULL)
            for(int i = 0; i < cur.st->beats; i++) put(sample_of(start + i * TPB), kit, 37, i ? 70 : 100);
        return;
    }
    for(int i = 0; i < song->nnotes; i++) {
        const note_t *x = &song->note[i];
        if(x->at < at->bar * size || x->at >= (at->bar + 1) * size) continue;
        int32_t t = start + (x->at - at->bar * size) * (TPB / UNITS);
        int32_t t0 = (int32_t)arr_swing(cur.st, t), t1 = (int32_t)arr_swing(cur.st, t + x->len * (TPB / UNITS));
        uint32_t end = sample_of(t0 + (t1 - t0) * 97 / 100);
        put(sample_of(t0), TUNE, x->pitch, x->vel);
        put(end, TUNE, x->pitch, 0);
        if((int32_t)(end - lastnote) > 0) lastnote = end;
    }
}

static void cut(int k) {                                /* the bars from k on unmade: their notes out of the queue */
    static uint8_t gone[32][128];
    memset(gone, 0, sizeof(gone));
    line = barat[k] - (uint32_t)(spt[k] * TPB / 16);    /* (a player can be a little before the beat) */
    plat_lock();
    uint32_t k2 = head;
    for(uint32_t i = head; i != tail; i++) {
        event e = q[i % QUEUE];
        if(e.ch == HEAR) { q[k2++ % QUEUE] = e; continue; }
        if(e.vel) {
            gone[e.ch][e.note] = (int32_t)(e.at - (e.ch == TUNE ? barat[k] - 8 : line)) >= 0;
            if(gone[e.ch][e.note]) continue;
        } else if(gone[e.ch][e.note]) continue;         /* (the end of a note that will not start) */
        q[k2++ % QUEUE] = e;
    }
    tail = k2;
    plat_unlock();
    made = k;
    ended = 0;
    lastnote = barat[k];
}

static void change_style(void) {                        /* between two bars: the old style's last notes ended, the new one in */
    line = barat[made] - (uint32_t)(spt[made] * TPB / 16);
    leaving = 1;
    arr_end(&arr, made);
    leaving = 0;
    came = made + 1;
    cur = next;
    next.st = NULL;
    arr.style = cur.st;
    arr_start(&arr);
    refit();                                            /* (what only the old one used goes, three seconds after this bar) */
    come_in();
}

static void make_bar(void) {
    if(next.st && band_loading(NULL) == 0) change_style();
    if(!next.st) pace = song->tempo ? song->tempo : cur.st->usual;         /* (the old band keeps its own to the end) */
    const double t = 60.0 * rate / (pace * (double)TPB);
    spt[made] = spt[made + 1] = t;
    barat[made + 1] = barat[made] + (uint32_t)(t * cur.st->beats * TPB + 0.5);
    made++;
    arr_bar(&arr, made - 1);
    tune_bar(made - 1);
    if(made == arr.nsteps) { arr_end(&arr, made); ended = 1; }
}

static void begin(const song_t *s, int from, int loop, int lo, int hi, int countin) {
    band_stop();
    if(cur.st == NULL || s->nbars == 0 || s->beats != cur.st->beats) return;
    song = s;
    arr.song = s; arr.style = cur.st; arr.on = on; arr.off = off;
    arr.loop = loop; arr.lo = lo; arr.hi = hi;
    arr_order(&arr, from);
    if(once && arr.nsteps > hi - from) arr.nsteps = hi - from;
    if(arr.nsteps == 0) return;
    arr_start(&arr);
    made = ended = 0;
    pace = s->tempo ? s->tempo : cur.st->usual;
    uint32_t start = now + rate / 10;
    if(countin) {
        double beat = 60.0 * rate / (s->tempo ? s->tempo : cur.st->usual);
        int kit = kit_channel();
        for(int i = 0; i < cur.st->beats && kit >= 0; i++) put(start + (uint32_t)(i * beat), kit, 37, i ? 95 : 115);
        start += (uint32_t)(cur.st->beats * beat);
    }
    barat[0] = lastnote = start;
    first_heard = 0;
    playing = 1;
    make_bar();
    if(!ended) make_bar();
}

void band_play(const song_t *s, int from, int loop, int lo, int hi, int countin) {
    recording = once = 0;
    begin(s, from, loop, lo, hi, countin);
}
void band_record(const song_t *s, int from) {
    band_stop();
    recording = once = 1;
    begin(s, from, 1, from, s->nbars, 1);
}

static void stopped(void) {                             /* a style still to come in is the one there is now */
    playing = recording = 0;
    int changes = next.st != NULL;
    if(changes) { cur = next; next.st = NULL; refit(); }
    bury();
    for(int t = 0; t < ntools; t++) if(tools[t].failed == 3) tools[t].failed = 0;      /* (there may be room now) */
    if(changes) come_in();
}

void band_stop(void) {
    if(!playing) return;
    plat_lock();
    head = tail;
    smp_quiet();
    plat_unlock();
    stopped();
}

int band_playing(void) { return playing; }

int band_where(step_t *at, int *beat) {
    uint32_t t = now - 1400;                            /* (what is heard was made a buffer and a half ago) */
    if(!playing || (int32_t)(t - barat[0]) < 0) return 0;
    while(first_heard + 1 < made && (int32_t)(t - barat[first_heard + 1]) >= 0) first_heard++;
    if((int32_t)(t - barat[first_heard + 1]) >= 0) return 0;
    *at = arr.step[first_heard];
    if(beat) { *beat = (int)((t - barat[first_heard]) / (spt[first_heard] * TPB)); if(*beat >= cur.st->beats) *beat = cur.st->beats - 1; }
    return 1;
}

void band_changed(void) {
    if(!playing || ended || once) return;               /* (a recording's bars are settled as it starts) */
    arr_replan(&arr, made);
    if(made >= arr.nsteps) { arr_end(&arr, made); ended = 1; }
}

void band_tick(void) {
    if(playing) {
        step_t at;
        band_where(&at, NULL);
        if(next.st && band_loading(NULL) == 0) {        /* the next style is ready: in at the next bar */
            int k = first_heard;
            while(k < made && (int32_t)(barat[k] - now) < (int32_t)(rate / 10)) k++;
            if(k && k < made) cut(k);
            if(k && !ended) { make_bar(); return; }
        }
        if(!ended && made < first_heard + 3) { make_bar(); return; }   /* (two bars beyond the one being heard) */
        if(ended && (int32_t)(now - lastnote) > (int32_t)(rate / 2)) stopped();
    }
    load_piece();
}

/* ---- into a file ---- */
static int quiet;                                       /* samples of silence since the last note */

int band_export(const song_t *s) {
    static int16_t lost[SMP_BLOCK * 2];
    band_stop();
    if(band_loading(NULL) || cur.st == NULL) return -1;
    plat_lock();
    exporting = 1;
    plat_unlock();
    for(int i = 0; i < (int)rate / 2; i += SMP_BLOCK) make(lost, SMP_BLOCK);       /* (what was still dying away) */
    recording = once = 0;
    begin(s, -1, 0, 0, 0, 0);
    quiet = 0;
    if(!playing) { band_export_end(); return -1; }
    return 0;
}

int band_export_piece(int16_t *buf, int frames) {       /* to its end, and until the last sound has gone */
    int n = 0;
    while(n < frames) {
        if(playing) {
            step_t at;
            band_where(&at, NULL);
            while(!ended && made < first_heard + 3) make_bar();
            if(ended && (int32_t)(now - lastnote) > 0) stopped();
        } else if(quiet > (int)rate / 4) break;
        make(buf + 2 * n, SMP_BLOCK);
        int loud = 0;
        for(int i = 0; i < 2 * SMP_BLOCK; i++) if(abs(buf[2 * n + i]) > 12) loud = 1;
        quiet = loud || playing ? 0 : quiet + SMP_BLOCK;
        n += SMP_BLOCK;
    }
    return n;
}

void band_export_end(void) {
    if(!exporting) return;
    band_stop();
    plat_lock();
    smp_quiet();
    exporting = 0;
    plat_unlock();
}

static int full_volume = 100;                           /* what band_master was given */
static int one_by_one;                                  /* 1 from band_tones(1) to band_tones(0) */
int band_tones(int on) {
    if(on) {
        band_stop();
        if(band_loading(NULL) || cur.st == NULL) return -1;
        plat_lock();
        exporting = one_by_one = 1;
        plat_unlock();
        smp_volume(1);
        for(int p = 0; p < cur.st->nparts; p++) smp_channel(channel_of(&cur, p), 64, 64, 0);
        smp_channel(TUNE, 64, 64, 0);
    } else if(one_by_one) {                             /* (a WAV file being made is not its business) */
        one_by_one = 0;
        for(int p = 0; p < cur.st->nparts; p++) mix_part(&cur, p);
        mix_tune(0);
        smp_volume(full_volume / 100.0f);
        band_export_end();
    }
    return 0;
}
void band_tone(int part, int note, int vel) {
    static int16_t lost[SMP_BLOCK * 2];
    smp_quiet();
    for(int i = 0; i < (int)rate / 12; i += SMP_BLOCK) make(lost, SMP_BLOCK);
    smp_note_on(part < 0 ? TUNE : channel_of(&cur, part), note, vel);
}
void band_tone_more(int16_t *buf, int frames) { make(buf, frames); }

void band_hear(const cell *c) {
    static int last[8], nlast;
    uint32_t t = now + 64, step = rate * 9 / 1000;
    int note[8], n;
    plat_lock();                                        /* (the ends still to come of the last chord tapped) */
    uint32_t k2 = head;
    for(uint32_t i = head; i != tail; i++) if(q[i % QUEUE].ch != HEAR) q[k2++ % QUEUE] = q[i % QUEUE];
    tail = k2;
    plat_unlock();
    smp_channel(HEAR, 114, 64, 1);
    for(int i = 0; i < nlast; i++) put(t, HEAR, last[i], 0);
    nlast = 0;
    if(c->what != CHORD) return;
    chord_notes(c, 55, 77, note, &n);
    note[n++] = 36 + (c->bass + 12 - 36 % 12) % 12 + (c->bass < 4 ? 12 : 0);
    for(int i = 0; i < n; i++) {
        int k = i == 0 ? n - 1 : i - 1;                 /* the bass first, then up the chord */
        put(t + i * step, HEAR, note[k], 84);
        put(t + rate * 6 / 5, HEAR, note[k], 0);
        last[nlast++] = note[k];
    }
}

int band_heard(double *units) {
    uint32_t t = now - 1400;
    step_t at;
    if(playing && (int32_t)(t - barat[0]) < 0) { *units = (int32_t)(t - barat[0]) / (spt[0] * TPB) * UNITS; return -2; }
    if(!band_where(&at, NULL)) return -1;
    *units = (t - barat[first_heard]) / (spt[first_heard] * TPB) * UNITS;
    return at.bar;
}

void band_tune(int program, int volume, int silent) {
    int new = program != tune_program;
    if(silent && !tune_silent) { plat_lock(); smp_let(TUNE); plat_unlock(); }
    tune_program = program; tune_volume = volume; tune_silent = silent;
    mix_tune(0);
    if(new && cur.st) {
        plat_lock();
        smp_instrument(TUNE, NULL, 0);
        plat_unlock();
        refit();
        give();
    }
}

void band_key(int note, int down) {
    if(down) mix_tune(1);                               /* (heard even when the tune is silent) */
    put(now + 64, TUNE, note, down ? 96 : 0);
    if(!down) mix_tune(0);
}

void band_mix(int part, int volume, int level) {
    outfit *o = next.st ? &next : &cur;
    if(o->st == NULL || part >= o->st->nparts) return;
    o->vol[part] = volume;
    o->level[part] = level;
    if(o == &next) return;
    arr.level[part] = level;
    mix_part(&cur, part);
    if(volume == 0) { plat_lock(); smp_let(channel_of(&cur, part)); plat_unlock(); }
}
void band_master(int volume) { full_volume = volume; smp_volume(volume / 100.0f); }

void band_init(int r, int voices, const char *where) {
    rate = r;
    voices_allowed = voices;
    snprintf(folder, sizeof(folder), "%s", where);
    if(!plat_big()) {                                   /* (one card for every machine) */
        char path[260];
        snprintf(path, sizeof(path), "%sinst_g1/kit-standard.ins", folder);
        const int f = open(path, O_RDONLY);
        if(f >= 0) { close(f); inst = "inst_g1"; }
    }
    smp_init(rate, voices_allowed, 1);
}
