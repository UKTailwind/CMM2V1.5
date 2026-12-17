/* ui.c: The Maximite Orchestra's screens: the chord sheet with its pads, the tune with its piano, and their panels, worked by
   touch, by mouse or by keyboard (docs/Orchestra_Plan.md, The screens). MIT License, as cmm2img.h.

   The screen is a list of widgets, made afresh each time round and compared with the last: only what differs is drawn. A
   finger and the mouse become one thing, a press that moves and lets go. Places are given on a screen of 1280 x 720 and
   scaled to the one there is. */
#include "ui.h"
#include "band.h"
#include "export.h"
#include "gfx.h"
#include "music.h"
#include "plat.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define X(v) ((v) * W / 1280)
#define Y(v) ((v) * H / 720)

enum { C_BACK = 0x12161C, C_PAD = 0x0D1014, C_BAR = 0x1B2129, C_BUTTON = 0x2A323D, C_DIM = 0x1D242C, C_ON = 0xF2B632, C_GO = 0x2F9E5B,
       C_STOP = 0xA8432F, C_TEXT = 0xE8EDF2, C_SOFT = 0xA9B4C0, C_FAINT = 0x697684, C_DARK = 0x15181C, C_PLAY = 0x23452F, C_PICK = 0x2E4560,
       C_IDEA = 0x31566E, C_PANEL = 0x222A34 };

enum { W_BUTTON, W_BAR, W_LABEL, W_PANEL, W_GRID, W_PIANO, W_SLIDER, W_FORM, W_CAPTION };
enum { ON = 1, DIM = 2, BIG = 4, NOW = 8, IDEA = 16, LEFTLY = 32, PICKED = 64, PLAYING = 128, CURSOR = 256, SMALL = 512 };
enum { NONE, SHIELD, TITLE, KEY, TEMPO, STYLE, TAB1, TAB2, TAB3, TAB4, PLAY, HERE, LOOP, COUNT, UNDO, REDO, QUIT, SCROLLUP, SCROLLDOWN,
       REST1, STOP1, RING1, EARLY1, BACK, NEXT, CLEAR, ANY, SUGGEST, CLOSE, LENGTH = 40, PAD = 50, NEAR = 60, KIND = 70, MARK = 90, TOOL = 100,
       SONG = 120, KEYS = 150, TEMPOS = 180, ROOT = 190, KINDS = 210, FILES = 250, LETTER = 300, TUNES = 400, NTOOL = 420, TUNER = 440,
       FIND = 480, GRID = 498, PIANO, SLIDE = 520, MUTE = 540, SOLO = 560, LEVEL = 580, WHO = 600, STYLES = 620, HOW = 650, FORM = 690, BARS = 1000 };   /* (with room between
       for each one's buttons: a number used twice does two things) */
enum { P_NONE, P_OPEN, P_NAME, P_KEY, P_TEMPO, P_STYLE, P_ANY, P_BASS, P_QUIT, P_NEW, P_ALIGN, P_TUNER, P_FIND, P_EXPORT, P_MOD, P_MODGO, P_TROUBLE, P_DEMO };

typedef struct { int16_t x, y, w, h, id; uint16_t flags; uint8_t kind, a, b; uint32_t rgb; char text[44], sub[26]; } widget;
static widget wid[200], was[200];
static int    nwid, nwas, layout, waslayout = -1;

static song_t song, *history;
static int    hfirst, hcount, hat, hmost;               /* the songs as they were: a ring; hat: where undo has got to */
static style_t styles[3], *style = &styles[0];            /* the one shown: playing, or to come; the others spare */
static uint8_t own[MAXPARTS];                           /* what its players play of themselves */
static char    solo[16];                                /* the only player heard, or none */
static char    sfile[24][32], stitle[24][28];           /* the styles there are: their files, and what they call themselves */
static int     nstyles, spage, who_for = -1, sbeats[24];   /* (and their beats in a bar) */
static char   folder[200], file[32], message[60], typed[24], name[32];
static uint64_t message_till;
static int    chosen;                                   /* the length was set by its button: a tap then goes to its place in a bar,
                                                           chord or not, so that a bar can be split; else a tap picks a chord */
static int    changed, cursor, edit = -1, lasting = 4, pick_lo = -1, pick_hi = -1, top, panel, page, looping, counting = 1, ideas, leaving;
static int    transpose = 1, shift = 1, after_save;
static bar_t  clip[MAXBARS];
static int    nclip;
static cell   any = {CHORD, 0, 0, 0, 0, 0};
static int    tab;                                      /* 0 the chords, 1 the tune, 2 the band, 3 the song */
static int    tend = -1;                                /* the last of several notes picked, tsel the first; else below tsel */
static int    tcur, tsel = -1, tsize = 2, dotted, triplet, octave = 60, tview, tlo = -1, thi, snap = 12, keydown = -1;
static int    recording, rec_bars, rec_at, rec_notes, head_x = -1, heard_note = -1;
static uint64_t heard_till;
static note_t tclip[MAXNOTES], chord_clip[MAXNOTES];
static int    ntclip, tclip_bars, clip_notes;
static char   names[96][32];
static int    nnames;
static double line_up[4] = {1, 0, 1, 0};                /* the touch screen's x = ax + b, and y */
static int    cross, cross_x, cross_y;

static void say(const char *s) { snprintf(message, sizeof(message), "%.59s", s); message_till = plat_us() + 4000000; }
static char trouble[100], trouble_in[44];               /* a mistake in a song's or a style's file, to be shown in a window */
static void mistake(const char *sub, const char *n, const char *error) {
    snprintf(trouble_in, sizeof(trouble_in), "%s%.30s.txt", sub, n);
    snprintf(trouble, sizeof(trouble), "%s", error);
}
static int beats(void) { return song.beats; }
static int size(void) { return song.beats * UNITS; }       /* a bar, for the tune */

/* ---- files ---- */
static char *read_file(const char *sub, const char *n) {
    char path[300];
    snprintf(path, sizeof(path), "%s%s%s%s", folder, sub, n, strchr(n, '.') ? "" : ".txt");
    FILE *f = fopen(path, "rb");
    char *p = f ? malloc(60000) : NULL;
    if(p) p[fread(p, 1, 59999, f)] = 0;
    if(f) fclose(f);
    return p;
}

static void settings_save(void) {
    char path[300];
    snprintf(path, sizeof(path), "%sorchestra.ini", folder);
    FILE *f = fopen(path, "wb");
    if(!f) return;
    fprintf(f, "song %s\ntouch %.5f %.2f %.5f %.2f\n", file[0] ? file : "-", line_up[0], line_up[1], line_up[2], line_up[3]);
    fclose(f);
}

static int tune_off(void) { const mix_t *m = song_mix(&song, "melody", 0); return m && m->off; }

static void apply_mix(void) {                           /* the players' volumes and manners, as the song has them */
    for(int p = 0; p < style->nparts; p++) {
        const part_t *x = &style->part[p];
        const mix_t *m = song_mix(&song, x->name, 0);
        int quiet = (m && m->off) || (solo[0] && strcmp(solo, x->name));
        band_mix(p, quiet ? 0 : m && m->volume >= 0 ? m->volume : x->volume, m && m->level ? m->level : NORMAL);
    }
    band_tune(song.melody, song.loudness, tune_off() || (solo[0] && strcmp(solo, "melody")));
}

static int dress_up(void) {                             /* the players given the instruments the song says: 1 if one changed */
    int changes = 0;
    for(int p = 0; p < style->nparts; p++) {
        part_t *x = &style->part[p];
        const mix_t *m = song_mix(&song, x->name, 0);
        int program = m && m->program != 255 && (m->program > 127) == (x->kind == DRUMS) ? m->program : own[p];
        if(x->program != program) { x->program = program; changes = 1; }
    }
    return changes;
}

static int style_load(const char *n) {                  /* it comes in at the next bar if the music plays */
    char error[100], *t = read_file("styles/", n);
    style_t *fresh = NULL;
    for(int i = 0; i < 3; i++) if(!band_uses(&styles[i])) fresh = &styles[i];
    if(t == NULL || fresh == NULL) { free(t); snprintf(message, sizeof(message), "No style called %.30s", n); message_till = plat_us() + 6000000; return -1; }
    int r = style_read(fresh, t, error);
    free(t);
    if(r) { mistake("styles/", n, error); return -1; }
    if(fresh->beats != song.beats) { snprintf(message, sizeof(message), "%.20s is in %d/4, the song in %d/4", fresh->name, fresh->beats, song.beats); message_till = plat_us() + 6000000; return -1; }
    style = fresh;
    for(int p = 0; p < style->nparts; p++) own[p] = style->part[p].program;
    if(n != song.style) snprintf(song.style, sizeof(song.style), "%s", n);   /* (never onto itself: that can empty it) */
    dress_up();
    band_style(style);
    solo[0] = 0;
    apply_mix();
    if(song.tempo == 0) song.tempo = style->usual;
    return 0;
}

static void find_styles(void) {                         /* the styles on the card, and their names */
    char path[300];
    snprintf(path, sizeof(path), "%sstyles", folder);
    nstyles = plat_files(path, ".txt", sfile, 24);
    for(int i = 0; i < nstyles; i++) {
        char *t = read_file("styles/", sfile[i]), *p = t ? strstr(t, "\nstyle") : NULL;
        snprintf(stitle[i], sizeof(stitle[i]), "%.27s", sfile[i]);
        if(p) { p += 6; while(*p == ' ') p++; snprintf(stitle[i], sizeof(stitle[i]), "%.*s", (int)strcspn(p, "\r\n'") > 27 ? 27 : (int)strcspn(p, "\r\n'"), p); }
        for(int n = (int)strlen(stitle[i]); n && stitle[i][n - 1] == ' '; n--) stitle[i][n - 1] = 0;
        sbeats[i] = 4;
        if(t && (p = strstr(t, "\nmeter")) != NULL) { p += 6; while(*p == ' ') p++; if(*p == '3') sbeats[i] = 3; }
        free(t);
    }
}
static int any_style(void) {                            /* one in the song's time: bossa nova, or the first there is */
    if(song.beats == 4 && style_load("bossa") == 0) return 0;
    for(int i = 0; i < nstyles; i++) if(sbeats[i] == song.beats && style_load(sfile[i]) == 0) return 0;
    return -1;
}

static void fresh_start(void) { tcur = tview = 0; tsel = tlo = -1; chosen = 0; cursor = 0; lasting = beats(); edit = -1; pick_lo = pick_hi = -1; top = 0; hfirst = hcount = hat = 0; changed = 0; }

static int song_load(const char *n) {
    char error[100], *t = read_file("songs/", n);
    static song_t fresh;
    if(t == NULL) { say("It could not be opened"); return -1; }
    int r = song_read(&fresh, t, error);
    free(t);
    if(r) { mistake("songs/", n, error); return -1; }
    band_stop();
    char old[24];
    strcpy(old, song.style);
    song = fresh;
    solo[0] = 0;
    snprintf(file, sizeof(file), "%s", n);
    if(strcmp(old, song.style) || style->nparts == 0 || style->beats != song.beats) { if(style_load(song.style) && (style->nparts == 0 || style->beats != song.beats)) any_style(); }
    if(dress_up()) band_refit();
    apply_mix();
    if(song.tempo == 0) song.tempo = style->usual ? style->usual : 120;
    fresh_start();
    cursor = song.nbars * beats();
    top = song.nbars > 12 ? 0 : 0;
    cursor = 0;
    edit = song.nbars && song.bar[0].beat[0].what == CHORD ? 0 : -1;
    return 0;
}

static void song_save(void) {
    char path[300], *out = malloc(30000);
    snprintf(path, sizeof(path), "%ssongs/%s.txt", folder, file);
    FILE *f = out ? fopen(path, "wb") : NULL;
    if(f) {
        int n = song_write(&song, out, 30000);
        if((int)fwrite(out, 1, n, f) == n) { changed = 0; say("Saved"); } else say("The card would not take it");
        fclose(f);
        settings_save();
    } else say("It could not be saved");
    free(out);
}

/* ---- changing the song ---- */
/* the song in three or in four: each bar keeps its first beats, chords and tune */
static void remember(void);
static int  in_time(int t, int was, int to) { return t / was * to + (t % was < to ? t % was : to); }
static void set_meter(int to) {
    static note_t kept[MAXNOTES];
    int n = 0, found = 0;
    if(to == song.beats) return;
    for(int i = 0; i < nstyles; i++) if(sbeats[i] == to) found = 1;
    if(!found) { snprintf(message, sizeof(message), "There is no style in %d/4 on the card", to); message_till = plat_us() + 6000000; return; }
    band_stop();
    remember();
    const int was = size(), will = to * UNITS;
    for(int i = 0; i < song.nnotes; i++) {
        note_t x = song.note[i];
        const int end = in_time(x.at + x.len, was, will);
        if(x.at % was >= will) continue;
        x.at = in_time(x.at, was, will);
        x.len = end - x.at;
        kept[n++] = x;
    }
    memcpy(song.note, kept, n * sizeof(note_t));
    song.nnotes = n;
    if(to == 3) for(int b = 0; b < song.nbars; b++) {
        cell *c = song.bar[b].beat;
        if(c[3].what && !c[2].what) c[2] = c[3];        /* (a chord on the fourth beat comes on the third) */
        memset(&c[3], 0, sizeof(cell));
    }
    song.beats = to;
    cursor = 0; edit = -1; tcur = tview = top = 0; tsel = tlo = pick_lo = pick_hi = -1;
    lasting = to;
    if(any_style() == 0 && (song.tempo < style->slowest || song.tempo > style->fastest)) song.tempo = style->usual;
}
static void remember(void) {                            /* before each change: the song as it is */
    hcount = hat;
    if(hcount == hmost) { hfirst = (hfirst + 1) % hmost; hcount--; }
    history[(hfirst + hcount) % hmost] = song;
    hat = ++hcount;
    changed = 1;
}
static void back_to(int step) {                         /* -1 undo, 1 redo */
    if(step < 0 ? hat == 0 : hat + 1 >= hcount) return;
    if(step < 0 && hat == hcount) {                     /* (the song now, to come back to) */
        if(hcount == hmost) { hfirst = (hfirst + 1) % hmost; hcount--; hat--; }
        history[(hfirst + hcount++) % hmost] = song;
    }
    hat += step;
    char old[24];
    strcpy(old, song.style);
    if(history[(hfirst + hat) % hmost].beats != song.beats) { band_stop(); lasting = history[(hfirst + hat) % hmost].beats; tcur = 0; tview = 0; }
    song = history[(hfirst + hat) % hmost];
    tsel = tlo = -1;
    if(strcmp(old, song.style)) style_load(song.style);
    if(dress_up()) band_refit();
    apply_mix();
    if(cursor > song.nbars * beats()) cursor = song.nbars * beats();
    edit = -1;
    pick_lo = pick_hi = -1;
    changed = 1;
    band_changed();
}

static cell *at_beat(int b) { return b >= 0 && b < song.nbars * beats() ? &song.bar[b / beats()].beat[b % beats()] : NULL; }
static void show_cursor(void) {
    int row = cursor / beats() / 4;
    if(row < top) top = row;
    if(row > top + 3) top = row - 3;
}

static void put_in(const cell *c) {
    int lasts = lasting, left = beats() - cursor % beats();
    if(cursor % beats() && lasts > left) lasts = left;  /* (from the middle of a bar, to its end at most) */
    if(cursor + lasts > MAXBARS * beats()) { say("The song is as long as it can be"); return; }
    remember();
    song_put(&song, cursor, lasts, c);
    edit = c->what == CHORD ? cursor : -1;
    cursor += lasts;
    show_cursor();
    band_changed();
    if(!band_playing()) band_hear(c);
}

static cell *edited(void) {                             /* the chord that Make it and the accents change */
    cell *c = at_beat(edit);
    return c && c->what == CHORD ? c : NULL;
}

static void make_it(int i) {
    static const uint8_t major[] = {0, 2, 3, 5, 7, 14, 1, 18, 21, 20}, minor[] = {1, 4, 26, 6, 9, 14, 0, 18, 21, 20};
    static const uint8_t other[][2] = {{0, 1}, {2, 4}, {3, 26}, {5, 6}, {7, 9}};
    cell *c = edited();
    if(c == NULL) { say("Tap a chord first"); return; }
    if(i == 10) { panel = P_BASS; return; }
    int kind = (kind_minor(c->kind) ? minor : major)[i];
    if(i == 6) for(unsigned k = 0; k < sizeof(other) / 2; k++) for(int m = 0; m < 2; m++) if(c->kind == other[k][m]) kind = other[k][!m];
    remember();
    c->kind = kind;
    band_changed();
    if(!band_playing()) band_hear(c);
}

static void accent(int what) {
    cell *c = edited();
    if(c == NULL) { say("Tap a chord first"); return; }
    remember();
    if(what == EARLY1) c->early = !c->early;
    else { int a = what == STOP1 ? STOP : RING; c->accent = c->accent == a ? PLAIN : a; }
    band_changed();
}

static void place(int b) {                              /* the cursor at a beat, whether a chord starts there or not */
    int most = song.nbars * beats() + beats() - 1;
    cursor = b < 0 ? 0 : b > most ? most : b;
    edit = at_beat(cursor) && at_beat(cursor)->what == CHORD ? cursor : -1;
    show_cursor();
}

static void go_to(int b) {                              /* the chord at a beat picked: its length becomes the one set */
    int end = song.nbars * beats();
    if(b > end) b = end;
    while(b > 0 && b < end && b % beats() && at_beat(b)->what == EMPTY) b--;
    cursor = b;
    edit = b < end && at_beat(b)->what == CHORD ? b : -1;
    if(edit >= 0) {
        int n = 1;
        while(b + n < end && at_beat(b + n)->what == EMPTY) n++;
        chosen = 0;
        lasting = n >= 2 * beats() && b % beats() == 0 ? 2 * beats() : n >= beats() && b % beats() == 0 ? beats() : n >= 2 && b % beats() % 2 == 0 ? 2 : 1;
    }
    show_cursor();
}

static void clear_bar(void) {
    int b = (cursor < song.nbars * beats() ? cursor : cursor - 1) / beats();
    if(song.nbars == 0) return;
    remember();
    if(b == song.nbars - 1 && tune_end(&song) <= b * size()) song.nbars--;               /* the last one goes; another becomes empty */
    else { char m = song.bar[b].mark; memset(&song.bar[b], 0, sizeof(bar_t)); song.bar[b].mark = m; }
    cursor = b * beats();
    edit = -1;
    band_changed();
}

static void take_out(int lo, int hi) {
    char m = song.bar[lo].mark;
    tune_shift(&song, hi * size(), -(hi - lo) * size());
    memmove(&song.bar[lo], &song.bar[hi], (song.nbars - hi) * sizeof(bar_t));
    song.nbars -= hi - lo;
    if(m && lo < song.nbars && !song.bar[lo].mark) song.bar[lo].mark = m;
}
static int bring_in(int at, const bar_t *b, int n) {
    if(song.nbars + n > MAXBARS) { say("The song would be too long"); return -1; }
    memmove(&song.bar[at + n], &song.bar[at], (song.nbars - at) * sizeof(bar_t));
    if(b) memcpy(&song.bar[at], b, n * sizeof(bar_t)); else memset(&song.bar[at], 0, n * sizeof(bar_t));
    song.nbars += n;
    tune_shift(&song, at * size(), n * size());
    return 0;
}

static int lift(note_t *to, int lo, int hi) {           /* the tune of some bars copied out: how many notes */
    int n = 0;
    for(int i = 0; i < song.nnotes; i++)
        if(song.note[i].at >= lo * size() && song.note[i].at < hi * size()) { to[n] = song.note[i]; to[n++].at -= lo * size(); }
    return n;
}
static void lay(const note_t *from, int n, int at) {    /* and put in, from a bar on */
    for(int i = 0; i < n; i++) tune_put(&song, from[i].at + at * size(), from[i].len, from[i].pitch, from[i].vel);
}

static void tool(int i) {                               /* the panel for the bars picked */
    int lo = pick_lo, hi = pick_hi + 1;
    if(hi > song.nbars) hi = song.nbars;
    if(lo < 0 || lo >= hi) { pick_lo = pick_hi = -1; return; }
    switch(i) {
    case 0: case 1: case 2: case 3: case 11:
        remember();
        song.bar[lo].mark = i < 4 ? 'A' + i : 0;
        break;
    case 4:
        nclip = hi - lo;
        memcpy(clip, &song.bar[lo], nclip * sizeof(bar_t));
        clip_notes = lift(chord_clip, lo, hi);
        say(nclip == 1 ? "A bar copied" : "The bars copied");
        return;
    case 5:
        if(nclip == 0) { say("Copy some bars first"); return; }
        remember();
        if(bring_in(lo, clip, nclip) == 0) { lay(chord_clip, clip_notes, lo); pick_lo = lo; pick_hi = lo + nclip - 1; }
        break;
    case 6: {
        static bar_t same[MAXBARS];
        static note_t notes[MAXNOTES];
        int n = lift(notes, lo, hi);
        remember();
        memcpy(same, &song.bar[lo], (hi - lo) * sizeof(bar_t));
        for(int k = 0; k < hi - lo; k++) same[k].mark = 0;
        if(bring_in(hi, same, hi - lo) == 0) { lay(notes, n, hi); pick_lo = hi; pick_hi = hi + hi - lo - 1; }
        break; }
    case 7:
        remember();
        bring_in(lo, NULL, 1);
        pick_hi = lo;
        break;
    case 8:
        remember();
        take_out(lo, hi);
        pick_lo = pick_hi = -1;
        cursor = lo * beats();
        edit = -1;
        break;
    case 9:
        looping = 1;
        band_play(&song, lo, 1, lo, hi, counting);
        return;
    case 10: pick_lo = pick_hi = -1; return;
    }
    if(pick_lo >= 0) cursor = pick_lo * beats();
    show_cursor();
    band_changed();
}

static void play(int from) {
    if(song.nbars == 0) { say("Tap some chords first"); return; }
    int lo = pick_lo >= 0 ? pick_lo : 0, hi = pick_lo >= 0 && pick_hi + 1 < song.nbars ? pick_hi + 1 : song.nbars;
    band_play(&song, looping && from >= 0 ? from : looping ? lo : from, looping, lo, hi, counting);
}

static void set_key(int k) {
    int to = k % 12, by = (to - song.key + 12) % 12;
    remember();
    if(transpose) for(int b = 0; b < song.nbars * beats(); b++) {
        cell *c = at_beat(b);
        if(c->what == CHORD) { c->root = (c->root + by) % 12; c->bass = (c->bass + by) % 12; }
    }
    if(transpose) for(int i = 0; i < song.nnotes; i++) song.note[i].pitch += by > 6 ? by - 12 : by;
    song.key = to;
    song.minor = k >= 12;
    band_changed();
}

/* ---- the tune ---- */
static int note_len(void) {
    int n = 4 * UNITS >> tsize;
    return dotted ? n * 3 / 2 : triplet ? n * 2 / 3 : n;
}
static void show_tcur(void) {
    int b = tcur / size();
    if(b < tview) tview = b;
    if(b > tview + 3) tview = b - 3;
}
static void hear_note(int pitch) {                      /* a short sound of a note that was changed, not played; -1: no more */
    if(heard_note >= 0) band_key(heard_note, 0);
    heard_note = pitch;
    heard_till = plat_us() + 450000;
    if(pitch >= 0) band_key(pitch, 1);
}
static int before(int at) {                             /* the last note begun before */
    int i = song.nnotes;
    while(i > 0 && song.note[i - 1].at >= at) i--;
    return i - 1;
}

static int picked(void) { return tsel < 0 || tsel >= song.nnotes ? 0 : tend > tsel && tend < song.nnotes ? tend - tsel + 1 : 1; }
static int picked_end(void) { const note_t *x = &song.note[tsel + picked() - 1]; return x->at + x->len; }
static int move_picked(int by) {                        /* up or down, all of them or none: 1 if they went */
    const int n = picked();
    for(int i = 0; i < n; i++) if(song.note[tsel + i].pitch + by < 24 || song.note[tsel + i].pitch + by > 108) return 0;
    for(int i = 0; i < n; i++) song.note[tsel + i].pitch += by;
    return n > 0;
}
static void put_back(const note_t *x, int n) {          /* the picked notes in their new places, over what comes after them */
    const int from = x[0].at, to = x[n - 1].at + x[n - 1].len, old = picked_end();
    tune_clear(&song, from, to > old ? to : old);
    for(int i = 0; i < n; i++) tune_put(&song, x[i].at, x[i].len, x[i].pitch, x[i].vel);
    tsel = tune_at(&song, from);
    tend = tsel + n - 1;
}
static note_t some[MAXNOTES];

static void note_in(int pitch) {                        /* a key of the piano: a note, or the picked one's new pitch (the
                                                           first of several: the others move with it) */
    message_till = 0;
    remember();
    if(tsel >= 0) move_picked(pitch - song.note[tsel].pitch);
    else {
        if(tune_put(&song, tcur, note_len(), pitch, 92) < 0) { say("The tune is as long as it can be"); return; }
        tcur += note_len();
        show_tcur();
    }
    band_changed();
}
static void grow(int to) { while(song.nbars * size() < to && song.nbars < MAXBARS) memset(&song.bar[song.nbars++], 0, sizeof(bar_t)); }
static int lengthen(int i, int to) {                    /* note i to end there, over what comes after: its number now */
    int at = song.note[i].at, old = at + song.note[i].len;
    if(to > old) tune_clear(&song, old, to);
    if((i = tune_at(&song, at)) >= 0) song.note[i].len = to - at;
    grow(to);
    return i;
}
static void pick_note(int i);
static void triplets(void) {
    /* Even notes, two by two: three in the time of each two, the third a repeat of the second, to be given its own pitch (Peter:
       "I expected to get the three replace the two"); and three by three back to two. Others: all in two thirds of their time, or
       back, and what is left over is where the next one goes */
    const int n = picked(), from = song.note[tsel].at, old = picked_end();
    int back = 0, even = 1;
    memcpy(some, &song.note[tsel], n * sizeof(note_t));
    for(int i = 0; i < n; i++) {
        if((some[i].at - from) % 6 || some[i].len % 6) back = 1;         /* (they are triplets already) */
        if(some[i].len != some[0].len || some[i].at != from + i * some[0].len) even = 0;
    }
    if(even && n % (back ? 3 : 2) == 0 && (back ? some[0].len % 2 == 0 : some[0].len % 3 == 0)) {
        const int m = back ? n / 3 * 2 : n / 2 * 3, len = back ? some[0].len * 3 / 2 : some[0].len * 2 / 3;
        if(song.nnotes - n + m > MAXNOTES) { say("The tune is as long as it can be"); return; }
        static note_t three[MAXNOTES];
        for(int i = 0; i < m; i++) {
            three[i] = some[back ? i / 2 * 3 + i % 2 : i / 3 * 2 + (i % 3 ? 1 : 0)];
            three[i].at = from + i * len;
            three[i].len = len;
        }
        remember();
        put_back(three, m);
        const int first = tsel, last = tend;
        pick_note(last);
        if(back || m > 3) { tsel = first; tend = last; tcur = from; }
        else { snprintf(message, sizeof(message), "Tap a key to change the third note"); message_till = plat_us() + 6000000; }
        show_tcur();
        band_changed();
        return;
    }
    const int up = back ? 3 : 2, down = back ? 2 : 3;
    for(int i = 0; i < n; i++) {
        if((some[i].at - from) * up % down || some[i].len * up % down) { say("Those do not go into triplets"); return; }
        some[i].at = from + (some[i].at - from) * up / down;
        some[i].len = some[i].len * up / down;
    }
    const int to = some[n - 1].at + some[n - 1].len;
    if(to > MAXBARS * size()) return;
    remember();
    put_back(some, n);
    const int first = tsel, last = tend;
    pick_note(last);                                    /* (the length set is theirs now) */
    tsel = first; tend = last; tcur = from;
    if(!back) {                                         /* what is left over is where the next one goes */
        tsel = -1; tcur = to;
        snprintf(message, sizeof(message), (old - to) / note_len() > 1 ? "Room for %d more: tap the keys" : "Now tap a key for the next one", (old - to) / note_len());
        message_till = plat_us() + 6000000;
    }
    show_tcur();
    band_changed();
}
static void note_length(void) {                         /* the picked note made as long as is now set; several, each, end to end */
    if(picked() > 1) {
        const int n = picked(), from = song.note[tsel].at;
        if(from + n * note_len() > MAXBARS * size()) return;
        remember();
        memcpy(some, &song.note[tsel], n * sizeof(note_t));
        for(int i = 0; i < n; i++) { some[i].at = from + i * note_len(); some[i].len = note_len(); }
        put_back(some, n);
        band_changed();
        return;
    }
    if(tsel < 0 || song.note[tsel].at + note_len() > MAXBARS * size()) return;
    remember();
    tsel = lengthen(tsel, song.note[tsel].at + note_len());
    band_changed();
}
static void take_note(int i) {                          /* (all that are picked, if it is one of them) */
    const int n = i == tsel ? picked() : 1;
    remember();
    tcur = song.note[i].at;
    memmove(&song.note[i], &song.note[i + n], (song.nnotes - i - n) * sizeof(note_t));
    song.nnotes -= n;
    tsel = -1;
    show_tcur();
    band_changed();
}
static void pick_note(int i) {                          /* its length becomes the one set */
    tsel = i; tend = -1;
    tcur = song.note[i].at;
    for(int t = 0; t < 5; t++) for(int m = 0; m < 3; m++) {
        int n = 4 * UNITS >> t;
        if((m == 1 ? n * 3 / 2 : m == 2 ? n * 2 / 3 : n) == song.note[i].len) { tsize = t; dotted = m == 1; triplet = m == 2; }
    }
}
static void tune_key_press(int note) {                  /* a key of the piano goes down */
    double u = 0;
    hear_note(-1);
    keydown = note;
    band_key(note, 1);
    if(!recording) { note_in(note); return; }
    int b = band_heard(&u);
    if(b == -2 && u > -12) { b = tcur / size(); u = 0; }                 /* (a little before the first beat) */
    if(b < 0) { rec_at = -1; return; }
    double at = b * size() + u - 0.02 * song.tempo / 60 * UNITS;         /* (a finger is seen a fiftieth of a second late) */
    rec_at = (int)(at / snap + 0.5) * snap;
    if(rec_at < 0) rec_at = 0;
    if(tune_put(&song, rec_at, snap, note, 92) >= 0) rec_notes++; else rec_at = -1;
}
static void tune_key_release(void) {
    double u = 0;
    int b;
    if(keydown < 0) return;
    band_key(keydown, 0);
    keydown = -1;
    if(!recording || rec_at < 0 || (b = band_heard(&u)) < 0) return;
    int n = (int)((b * size() + u - rec_at) / snap + 0.5) * snap, i = tune_at(&song, rec_at);
    if(n > snap && i >= 0 && rec_at + n <= MAXBARS * size()) lengthen(i, rec_at + n);
}
static void record_stop(void) {
    int need = (tune_end(&song) + size() - 1) / size();
    if(!recording) return;
    tune_key_release();
    recording = 0;
    band_stop();
    if(need < rec_bars) need = rec_bars;
    if(song.nbars > need) song.nbars = need;            /* (the empty bars it was given to record in) */
    if(rec_notes) {
        char t[40];
        tcur = tune_end(&song);
        show_tcur();
        snprintf(t, sizeof(t), "%d notes recorded", rec_notes);
        say(t);
    }
}
static void record_start(void) {
    int from = tcur / size(), chords = 0;
    if(from > MAXBARS - 2) from = MAXBARS - 2;
    tcur = from * size();
    remember();
    rec_bars = song.nbars;
    rec_notes = 0; rec_at = -1; tsel = -1;
    for(int b = from; b < song.nbars; b++) for(int k = 0; k < beats(); k++) if(song.bar[b].beat[k].what) chords = 1;
    if(!chords) grow((from + 16) * size());             /* (nothing to play along with: sixteen bars and a tick) */
    band_record(&song, from);
    recording = band_playing();
}

static void tune_tool(int i) {                          /* the panel for the tune's bars picked */
    int lo = tlo, hi = thi + 1;
    static const int by[] = {12, -12, 1, -1};
    switch(i) {
    case 0: ntclip = lift(tclip, lo, hi); tclip_bars = hi - lo; say(ntclip ? "Copied" : "There is no tune there"); return;
    case 1:
        if(!tclip_bars) { say("Copy some bars first"); return; }
        if(lo + tclip_bars > MAXBARS) return;
        remember();
        tune_clear(&song, lo * size(), (lo + tclip_bars) * size());
        lay(tclip, ntclip, lo);
        thi = lo + tclip_bars - 1;
        break;
    case 2: {
        static note_t same[MAXNOTES];
        int n = lift(same, lo, hi);
        if(hi + hi - lo > MAXBARS) return;
        remember();
        tune_clear(&song, hi * size(), (hi + hi - lo) * size());
        lay(same, n, hi);
        tlo = hi; thi = hi + hi - lo - 1;
        break; }
    case 3: remember(); tune_clear(&song, lo * size(), hi * size()); break;
    case 4: case 5: case 6: case 7:
        remember();
        for(int k = 0; k < song.nnotes; k++) {
            note_t *x = &song.note[k];
            int p = x->pitch + by[i - 4];
            if(x->at >= lo * size() && x->at < hi * size() && p >= 24 && p <= 108) x->pitch = p;
        }
        break;
    case 8:
        if(lo >= song.nbars) return;
        looping = 1;
        band_play(&song, lo, 1, lo, hi < song.nbars ? hi : song.nbars, counting);
        return;
    case 9: tlo = -1; return;
    }
    tcur = tlo * size();
    show_tcur();
    band_changed();
}

/* ---- names for people ---- */
static void pretty(const char *s, char *out, int size) {   /* a chord's or a key's # and b as the signs */
    int n = 0;
    for(int i = 0; s[i] && n < size - 1; i++) {
        char c = s[i];
        if(c == '#') c = SHARP[0];
        else if(c == 'b' && i > 0 && (strchr("ABCDEFG", s[i - 1]) || isdigit((unsigned char)s[i + 1]))) c = FLAT[0];
        else if(c == '<') c = LEFT[0];
        else if(c == '_') c = '~';
        out[n++] = c;
    }
    out[n] = 0;
}
static char *label(const cell *c, char *out, int size) {
    char t[16];
    int up = (c->root - song.key + 12) % 12;            /* (the chords borrowed from the minor are flat in any key: Bb in G) */
    if(c->what == REST) snprintf(out, size, "rest");
    else { chord_write(c, song_flats(&song) || up == 1 || up == 3 || up == 8 || up == 10, t); pretty(t, out, size); }
    return out;
}
static void capital(const char *s, char *out, int size) {  /* a file's name as a title: my_song -> My song */
    int n = 0;
    for(; s[n] && n < size - 1; n++) out[n] = s[n] == '_' ? ' ' : n == 0 ? toupper((unsigned char)s[n]) : s[n];
    out[n] = 0;
}

/* ---- the widgets ---- */
static widget *put_w(int kind, int x, int y, int w, int h, const char *text, const char *sub, int id, int flags, uint32_t rgb) {
    static widget spare;
    widget *q = nwid < (int)(sizeof(wid) / sizeof(wid[0])) ? &wid[nwid++] : &spare;
    memset(q, 0, sizeof(*q));
    q->x = X(x); q->y = Y(y); q->w = X(x + w) - q->x; q->h = Y(y + h) - q->y;
    q->kind = kind; q->id = id; q->flags = flags; q->rgb = rgb;
    if(text) snprintf(q->text, sizeof(q->text), "%s", text);
    if(sub) snprintf(q->sub, sizeof(q->sub), "%s", sub);
    return q;
}
static void button(int x, int y, int w, int h, const char *text, const char *sub, int id, int flags) {
    put_w(W_BUTTON, x, y, w, h, text, sub, id, flags, flags & ON ? C_ON : flags & DIM ? C_DIM : C_BUTTON);
}
static void words(int x, int y, const char *text, int flags) {
    widget *q = put_w(W_LABEL, x, y, 10, 24, text, NULL, NONE, flags, C_SOFT);
    q->w = gfx_width(flags & BIG ? &font_big : flags & SMALL ? &font_small : &font_mid, q->text) + 2;
}

static uint32_t lighter(uint32_t c, int by) {
    int r = (c >> 16) + by, g = (c >> 8 & 255) + by, b = (c & 255) + by;
    return (uint32_t)(r > 255 ? 255 : r) << 16 | (g > 255 ? 255 : g) << 8 | (b > 255 ? 255 : b);
}

#define VIEW (4 * size())                               /* what the grid shows: four bars */
static const char is_black[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
static int grid_x(int at) { return X(60) + (at - tview * size()) * (X(1272) - X(60)) / VIEW; }
static int row_y(int pitch) { return pitch < octave ? Y(358) : Y(72) + (octave + 24 - pitch) * (Y(358) - Y(72)) / 25; }   /* a note's row */
static void rows(int a, int b, uint32_t white, uint32_t black) {       /* the rows between two columns */
    for(int p = octave; p <= octave + 24; p++) gfx_box(a, row_y(p), b - a, row_y(p - 1) - row_y(p) - 1, is_black[p % 12] ? black : white);
}

static void draw_grid(int x0, int x1) {                 /* the tune, between two columns */
    const int left = X(60), right = X(1272), top_y = Y(72), bottom = Y(358), cur = tsel < 0 && tlo < 0 && !recording;
    char s[16], t[16];
    gfx_clip(x0, x1);
    gfx_box(0, top_y, W, bottom - top_y, C_BACK);
    rows(left, right, 0x212832, 0x171C23);
    for(int p = octave; p <= octave + 24; p += 12) {
        gfx_box(left, row_y(p - 1) - 1, right - left, 1, 0x4A5561);
        gfx_text(&font_small, X(18), (row_y(p) + row_y(p - 1) - font_small.height) / 2, pitch_write(p, 1, s), 0x8B97A4, C_BACK);
    }
    for(int b = tlo; tlo >= 0 && b <= thi; b++) if(b >= tview && b < tview + 4) rows(grid_x(b * size()), grid_x((b + 1) * size()), 0x2E4560, 0x25384E);
    if(cur && tcur >= tview * size() && tcur < (tview + 4) * size()) {   /* where the next note goes */
        int b = grid_x(tcur + note_len());
        rows(grid_x(tcur), b > right ? right : b, 0x35342A, 0x2B2A1E);
    }
    for(int k = 0; k <= 4 * beats(); k++) {
        int bar = k % beats() == 0;
        gfx_box(grid_x(tview * size() + k * UNITS) - bar, top_y, 1 + bar, bottom - top_y, bar ? 0x667380 : 0x333D48);
    }
    for(int b = tview; b < tview + 4; b++) {            /* (the bars' numbers, under the notes) */
        snprintf(s, sizeof(s), "%d", b + 1);
        gfx_text(&font_small, grid_x(b * size()) + 5, bottom - font_small.height, s, b < song.nbars ? 0x8B97A4 : 0x4A5561, 0x212832);
    }
    for(int i = 0; i < song.nnotes; i++) {
        const note_t *n = &song.note[i];
        if(n->at + n->len <= tview * size() || n->at >= (tview + 4) * size()) continue;
        int a = grid_x(n->at), b = grid_x(n->at + n->len), y = row_y(n->pitch), h = row_y(n->pitch - 1) - y;
        const int on = tsel >= 0 && i >= tsel && i < tsel + picked();
        uint32_t c = on ? C_ON : 0x4BA3D8;
        if(a < left) a = left;
        if(b > right) b = right;
        if(n->pitch > octave + 24 || n->pitch < octave) {   /* above or below what is shown: a sign of it at the edge */
            gfx_box(a + 1, n->pitch < octave ? bottom - 4 : top_y, b - a - 2, 4, on ? C_ON : 0x2F6C93);
            continue;
        }
        gfx_box(a + 1, y - 1, b - a - 2, h + 1, c);
        gfx_box(a + 1, y - 1, 2, h + 1, lighter(c, 60));
    }
    for(int b = tview; b < tview + 4; b++) {
        for(int k = 0; b < song.nbars && k < beats(); k++) if(song.bar[b].beat[k].what) {
            label(&song.bar[b].beat[k], t, sizeof(t));
            int x = grid_x(b * size() + k * UNITS) + 5;
            gfx_box(x - 2, top_y, gfx_width(&font_mid, t) + 4, font_mid.height, C_BACK);
            gfx_text(&font_mid, x, top_y, t, C_ON, C_BACK);
        }
    }
    if(cur && tcur >= tview * size() && tcur <= (tview + 4) * size()) gfx_box(grid_x(tcur) - 1, top_y, 3, bottom - top_y, C_ON);
    if(head_x >= 0) gfx_box(head_x, top_y, 3, bottom - top_y, 0x37C871);
    gfx_clip(0, W);
}

static const uint8_t whites[7] = {0, 2, 4, 5, 7, 9, 11};
static int key_x(int white) { return X(8) + white * (X(1272) - X(8)) / 15; }
static int black_x(int i, int *w) { *w = (key_x(1) - key_x(0)) * 5 / 8; return key_x(i + 1) - *w / 2 - 1; }   /* after white key i */

static void draw_piano(uint32_t tones) {                /* tones: the notes of the chord sounding there, a bit each */
    const int y = Y(428), h = Y(580) - y, bh = h * 3 / 5;
    char t[8];
    gfx_box(0, y, W, h, C_PAD);
    for(int i = 0; i < 15; i++) {
        int p = octave + i / 7 * 12 + whites[i % 7], x = key_x(i), w = key_x(i + 1) - x - 2;
        uint32_t c = p == keydown || (tsel >= 0 && song.note[tsel].pitch == p) ? C_ON : 0xE9EDF1;
        gfx_round(x, y, w, h, 5, c, C_PAD);
        gfx_box(x, y, w, 5, c);
        if(i % 7 == 0) pitch_write(p, 1, t); else { t[0] = "CDEFGAB"[i % 7]; t[1] = 0; }
        gfx_text(&font_mid, x + (w - gfx_width(&font_mid, t)) / 2, y + h - font_mid.height - 4, t, 0x39424D, c);
        if(tones >> (p % 12) & 1) gfx_round(x + w / 2 - 6, y + h - font_mid.height - 18, 12, 12, 6, 0x2F9E5B, c);
    }
    for(int i = 0; i < 14; i++) if(i % 7 != 2 && i % 7 != 6) {
        int w, x = black_x(i, &w), p = octave + i / 7 * 12 + whites[i % 7] + 1;
        uint32_t c = p == keydown || (tsel >= 0 && song.note[tsel].pitch == p) ? C_ON : 0x1D232B;
        gfx_box(x - 2, y, w + 4, bh + 2, 0x9AA5B1);
        gfx_box(x, y, w, bh, c);
        if(tones >> (p % 12) & 1) gfx_round(x + w / 2 - 6, y + bh - 20, 12, 12, 6, 0x2F9E5B, c);
    }
}
static int piano_at(int px, int py) {                   /* the key there */
    const int y = Y(428), bh = (Y(580) - y) * 3 / 5;
    if(py < y + bh) for(int i = 0; i < 14; i++) if(i % 7 != 2 && i % 7 != 6) {
        int w, x = black_x(i, &w);
        if(px >= x - 2 && px < x + w + 2) return octave + i / 7 * 12 + whites[i % 7] + 1;
    }
    for(int i = 14; i >= 0; i--) if(px >= key_x(i)) return octave + i / 7 * 12 + whites[i % 7];
    return octave;
}

static uint32_t mark_colour(int m) { return m == 'A' ? 0x2C6FB3 : m == 'B' ? 0xA8477C : m == 'C' ? 0x7C6A2C : 0x2A7F78; }
/* the whole song along one line: the intro, each time through in its parts, the ending. mark: the bar being heard, or -1 */
static int form_bars(void) { return (song.intro < song.nbars ? song.intro : song.nbars) + song.choruses * song.nbars + (song.ending != 0); }
static uint32_t song_ms(void) { return song.tempo ? (uint32_t)((uint64_t)form_bars() * beats() * 60000 / song.tempo) : 0; }
static int form_mark(void) {
    step_t at;
    const int intro = song.intro < song.nbars ? song.intro : song.nbars;
    if(!band_where(&at, NULL)) return -1;
    return at.section == S_INTRO ? at.place : at.section == S_ENDING ? form_bars() - 1 : intro + (at.chorus - 1) * song.nbars + at.bar;
}
static int form_x(const widget *q, int bar) { const int n = form_bars(); return q->x + 8 + (n ? bar * (q->w - 16) / n : 0); }
static void form_block(const widget *q, int from, int to, const char *name, const char *under, uint32_t c) {
    const int a = form_x(q, from), b = form_x(q, to) - 2, h = q->h - 26;
    if(b <= a) return;
    if(b - a > 12) gfx_round(a, q->y + 6, b - a, h, 5, c, C_BAR); else gfx_box(a, q->y + 6, b - a, h, c);
    const font_t *f = gfx_width(&font_mid, name) < b - a - 4 ? &font_mid : &font_small;
    if(gfx_width(f, name) < b - a) gfx_text(f, a + (b - a - gfx_width(f, name)) / 2, q->y + 6 + (h - f->height) / 2, name, C_TEXT, c);
    if(under && gfx_width(&font_small, under) < q->x + q->w - a) gfx_text(&font_small, a + 2, q->y + q->h - 19, under, 0x8B97A4, C_BAR);
}
static void draw_form(const widget *q) {
    const int intro = song.intro < song.nbars ? song.intro : song.nbars;
    char name[16], under[20];
    gfx_round(q->x, q->y, q->w, q->h, 10, C_BAR, C_BACK);
    if(song.nbars == 0) { gfx_text(&font_mid, q->x + 16, q->y + (q->h - font_mid.height) / 2, "The song is empty: put some chords in, or a tune", C_SOFT, C_BAR); return; }
    if(intro) form_block(q, 0, intro, "Intro", NULL, 0x4A5561);
    for(int c = 0; c < song.choruses; c++) for(int b = 0, sec = 'A'; b < song.nbars;) {
        int e = b + 1;
        if(song.bar[b].mark) sec = song.bar[b].mark;
        while(e < song.nbars && !song.bar[e].mark) e++;
        snprintf(name, sizeof(name), "%c", sec);
        snprintf(under, sizeof(under), song.choruses > 5 ? "%d" : "time %d", c + 1);
        form_block(q, intro + c * song.nbars + b, intro + c * song.nbars + e, name, b == 0 ? under : NULL, mark_colour(sec));
        b = e;
    }
    if(song.ending) form_block(q, form_bars() - 1, form_bars(), "", NULL, 0x4A5561);
    const int m = form_mark();
    if(m >= 0) gfx_box(form_x(q, m), q->y + 2, 4, q->h - 18, 0x37C871);
}

static void go_tab(int t);
static void new_song(void);
/* ---- the demonstration: demo.txt, a script of what a finger does on these screens and what is said about it meanwhile.
   A line is WHEN, WHAT. When: +2.5, so many seconds after the line before; or 53.3, at the third beat of bar 53 of what is
   being played (counted through the whole song). What:
     say TEXT                   a caption; a / starts its second line
     tap NAME                   the button with that name; "Solo", "Off" or "Plays" and a player's name: his, on the Band screen
     slide PLAYER 60            his volume drawn there
     open SONG, new, style NAME, stop       with no finger to be seen
   A tap's time is when the finger comes down: it sets off a little before. Any real touch, key or click ends it ---- */
typedef struct { float at; uint8_t after; char what[136]; } step_d;
static step_d  *demo;                                   /* NULL: none is on */
static int      ndemo, demo_at, demo_again;             /* the step waited for; 1: round and round */
static uint64_t demo_since;                             /* when the last one was done */
static char     caption[2][64];
static struct { int on, rest, x0, y0, x1, y1, x, y, id, to; uint64_t start, down; } finger;       /* on 1: going there, 2: pressing, 3: drawing to y = to */
static int      real_x, real_y;

static void demo_stop(void) {
    free(demo);
    demo = NULL;
    finger.on = 0;
    gfx_finger(0);
}
static int demo_load(void) {
    char *t = read_file("", "demo"), *l = t;
    step_d *d = malloc(90 * sizeof(step_d));
    int n = 0;
    while(t && d && l && *l && n < 90) {
        char *e = strchr(l, '\n');
        if(e) *e++ = 0;
        l[strcspn(l, "\r")] = 0;
        while(*l == ' ') l++;
        if(*l && *l != '\'') {
            char *p;
            d[n].after = *l == '+';
            d[n].at = strtof(l + d[n].after, &p);
            while(*p == ' ') p++;
            if(p != l) snprintf(d[n++].what, sizeof(d[0].what), "%s", p);
        }
        l = e;
    }
    free(t);
    if(n == 0) { free(d); say("demo.txt is not on the card"); return -1; }
    demo = d; ndemo = n;
    return 0;
}
static void demo_start(void) {
    pointer_t p;
    if(demo || demo_load()) return;
    plat_pointer(&p);
    real_x = p.x; real_y = p.y;
    band_stop();
    panel = P_NONE;
    demo_at = 0; demo_since = plat_us();
    caption[0][0] = caption[1][0] = 0;
    looping = 0; counting = 1;
    finger.on = finger.rest = 0; finger.x = W / 2; finger.y = H * 2 / 3;
    gfx_finger(1);
}
static double demo_beat(void) {                         /* how far the music is, in beats from the start of the song; -1: not playing */
    double u = 0;
    const int bar = form_mark();
    if(bar < 0 || band_heard(&u) == -2) return -1;
    return (bar + (band_heard(&u) >= 0 ? u / size() : 0)) * beats();
}
static const char *who_is(int i);
static int demo_find(const char *name) {                /* the widget with that name */
    char first[12] = "", who[20] = "";
    if(sscanf(name, "%11s %19s", first, who) == 2) {
        const int base = !strcmp(first, "Solo") ? SOLO : !strcmp(first, "Off") ? MUTE : !strcmp(first, "Plays") ? LEVEL : 0;
        for(int i = 0; base && i <= style->nparts; i++) if(!strcmp(who_is(i), who)) for(int k = 0; k < nwid; k++) if(wid[k].id == base + i) return k;
    }
    for(int i = 0; i < nwid; i++) if(wid[i].kind == W_BUTTON && wid[i].id != NONE) {
        const char *t = wid[i].text;
        if(*t && !isgraph((unsigned char)*t) && strchr(t, ' ')) t = strchr(t, ' ') + 1;      /* (after a sign, as Play's) */
        if(!strcmp(t, name)) return i;
    }
    return -1;
}
static void set_off(int k, int to) {                    /* the finger on its way to a widget */
    finger.on = 1;
    finger.x0 = finger.x; finger.y0 = finger.y;
    finger.id = wid[k].id; finger.to = to;
    finger.start = plat_us();
}
#define TRAVEL 700000                                   /* us from one place to the next */
static void demo_step(void) {
    if(!demo || finger.on) return;
    if(demo_at == ndemo) {
        if(demo_again) { demo_at = 0; demo_since = plat_us(); return; }
        demo_stop();
        return;
    }
    const step_d *d = &demo[demo_at];
    const char *w = d->what;
    const int moves = !strncmp(w, "tap ", 4) || !strncmp(w, "slide ", 6);
    const double ahead = moves ? TRAVEL / 1e6 : 0;
    const double since = plat_us() < demo_since ? 0 : (double)(plat_us() - demo_since) / 1e6;
    if(!strcmp(w, "tap Play") && band_loading(NULL) && since < 15) return;             /* (the band all there first) */
    if(d->after) { if(since < d->at - ahead) return; }
    else {
        const double now = demo_beat(), bar = floor(d->at + 0.001), beat = floor((d->at - bar) * 10 + 0.5);
        if(now >= 0 ? now < (bar - 1) * beats() + (beat > 1 ? beat - 1 : 0) - ahead * song.tempo / 60 : band_playing() || since < 0.5) return;
    }                                                   /* (the music over, what is left of its bars is done at once) */
    demo_at++;
    demo_since = plat_us() + (uint64_t)(ahead * 1e6);
    if(!strncmp(w, "say", 3)) {
        const char *t = w + 3, *two;
        while(*t == ' ') t++;
        two = strchr(t, '/');
        snprintf(caption[0], sizeof(caption[0]), "%.*s", two ? (int)(two - t) : 63, t);
        while(two && *++two == ' ') ;
        snprintf(caption[1], sizeof(caption[1]), "%.63s", two ? two : "");
    } else if(!strncmp(w, "tap ", 4)) {
        const int k = demo_find(w + 4);
        if(k >= 0) set_off(k, -1);
    } else if(!strncmp(w, "slide ", 6)) {
        char who[20] = "";
        int v = 0;
        if(sscanf(w + 6, "%19s %d", who, &v) == 2) for(int k = 0; k < nwid; k++)
            if(wid[k].kind == W_SLIDER && !strcmp(who_is(wid[k].id - SLIDE), who)) { set_off(k, wid[k].y + wid[k].h - 15 - v * (wid[k].h - 30) / 100); break; }
    } else if(!strncmp(w, "open ", 5)) { changed = 0; song_load(w + 5); go_tab(0); }
    else if(!strcmp(w, "new")) { changed = 0; new_song(); go_tab(0); }
    else if(!strncmp(w, "style ", 6)) { if(style_load(w + 6) == 0) song.tempo = style->usual; changed = 0; }
    else if(!strcmp(w, "stop")) band_stop();
}
/* a touch, a key or a click in the middle of it: everything stops, the music too, and what stopped it does nothing else (Peter, 17 Dec
   2026: "I can't stop the demo"; the music had gone on to the end of the song, and the touch had pressed what was under it) */
static int swallow;                                     /* 1 until the touch that stopped it is let go */
static void demo_break(void) {
    demo_stop();
    demo_again = 0;
    band_stop();
    solo[0] = 0;
    apply_mix();
    changed = 0;                                        /* (what the demonstration did to the song is not the user's to save) */
    swallow = 1;
    say("The demo has stopped: your turn");
}

/* the finger as a pointer: it goes to the middle of its widget, wherever that is by now, presses, and lets go */
static void demo_pointer(pointer_t *p) {
    const int moved_it = p->mouse && (abs(p->x - real_x) > 12 || abs(p->y - real_y) > 12);
    if(p->down || p->right || moved_it) { demo_break(); return; }
    const uint64_t t = plat_us();
    if(finger.on) {
        int k = 0;
        while(k < nwid && wid[k].id != finger.id) k++;
        const int x = k < nwid ? wid[k].x + wid[k].w / 2 : finger.x;
        int y = k < nwid ? wid[k].y + wid[k].h / 2 : finger.y;
        if(k < nwid && wid[k].kind == W_SLIDER) y = wid[k].y + wid[k].h - 15 - wid[k].a * (wid[k].h - 30) / 100;
        if(finger.on == 1) {
            double f = (double)(t - finger.start) / TRAVEL;
            if(f >= 1) { f = 1; finger.on = k < nwid ? 2 : 0; finger.down = t; finger.y0 = y; }
            else f = f * f * (3 - 2 * f);
            finger.x = finger.x0 + (int)((x - finger.x0) * f);
            if(finger.on == 1) finger.y = finger.y0 + (int)((y - finger.y0) * f); else finger.y = y;
        } else if(finger.to >= 0) {                     /* (a slider drawn, in as long again) */
            const double f = (double)(t - finger.down) / TRAVEL;
            finger.y = finger.y0 + (int)((finger.to - finger.y0) * (f > 1 ? 1 : f));
            if(f > 1.2) finger.on = 0;
        } else if(t - finger.down > 160000) { finger.on = 0; finger.rest = 1; finger.x0 = finger.x; finger.y0 = finger.y; finger.start = t; }
        if(finger.on == 1) finger.rest = 0;
        if(k < nwid && finger.rest) { finger.x1 = finger.x0 + (wid[k].w < 100 ? wid[k].w / 2 : 50); finger.y1 = wid[k].y + wid[k].h + (wid[k].y > H * 3 / 4 ? -wid[k].h - 16 : 18); }
    } else if(finger.rest) {                            /* (then off to one side, so that the button can be read) */
        double f = (double)(t - finger.start) / 400000;
        if(f > 1) f = 1;
        finger.x = finger.x0 + (int)((finger.x1 - finger.x0) * f);
        finger.y = finger.y0 + (int)((finger.y1 - finger.y0) * f);
    }
    memset(p, 0, sizeof(*p));
    p->x = finger.x; p->y = finger.y; p->mouse = 1;
    p->down = finger.on == 2;
    gfx_finger(p->down ? 2 : 1);
}

static uint32_t behind_of(int n) {
    const widget *q = &wid[n];
    for(int i = n - 1; i >= 0; i--) if(wid[i].kind == W_PANEL && wid[i].w > 0 && q->x >= wid[i].x && q->x < wid[i].x + wid[i].w && q->y >= wid[i].y && q->y < wid[i].y + wid[i].h) return wid[i].rgb;
    return tab < 2 && q->y >= Y(362) && q->y < Y(646) ? C_PAD : C_BACK;
}

static void draw(const widget *q, uint32_t behind) {
    if(q->kind == W_SLIDER) {                           /* a: how far up, 0 to 100 */
        int x = q->x + q->w / 2, kw = q->w - 12 < 64 ? q->w - 12 : 64, kh = 30, room = q->h - kh, y = q->y + room - room * q->a / 100;
        uint32_t c = q->flags & DIM ? 0x4A5561 : 0x4BA3D8;
        gfx_box(q->x, q->y, q->w, q->h, behind);
        gfx_round(x - 7, q->y + 4, 14, q->h - 8, 7, C_PAD, behind);
        gfx_round(x - 7, y + 6, 14, q->y + q->h - 4 - y - 6, 7, c, C_PAD);
        gfx_round(x - kw / 2, y, kw, kh, 6, q->flags & DIM ? 0x8B97A4 : C_TEXT, behind);
        gfx_text(&font_mid, x - gfx_width(&font_mid, q->text) / 2, y + (kh - font_mid.height) / 2, q->text, C_DARK, q->flags & DIM ? 0x8B97A4 : C_TEXT);
        return;
    }
    if(q->kind == W_FORM) { draw_form(q); return; }
    if(q->kind == W_CAPTION) {
        const font_t *f[2] = {&font_mid, &font_mid};
        gfx_round(q->x, q->y, q->w, q->h, 8, 0x2E4560, behind);
        for(int i = 0; i < 2; i++) if(gfx_width(f[i], caption[i]) > q->w - 24) f[i] = &font_small;
        int y = q->y + (q->h - f[0]->height - (caption[1][0] ? f[1]->height + 1 : 0)) / 2;
        gfx_text(f[0], q->x + 14, y, caption[0], C_ON, 0x2E4560);
        if(caption[1][0]) gfx_text(f[1], q->x + 14, y + f[0]->height + 1, caption[1], C_TEXT, 0x2E4560);
        return;
    }
    if(q->kind == W_GRID) { draw_grid(0, W); return; }
    if(q->kind == W_PIANO) { draw_piano((uint32_t)strtoul(q->sub, NULL, 10)); return; }
    if(q->w <= 0 || q->h <= 0) return;                  /* (the shield behind a window) */
    if(q->kind == W_PANEL) { gfx_round(q->x, q->y, q->w, q->h, 10, q->rgb, behind); return; }
    if(q->kind == W_LABEL) {
        const font_t *f = q->flags & BIG ? &font_big : q->flags & SMALL ? &font_small : &font_mid;
        gfx_box(q->x, q->y, q->w, q->h > f->height ? q->h : f->height, behind);       /* (it may have held larger letters) */
        gfx_text(f, q->x, q->y + (q->h > f->height ? (q->h - f->height) / 2 : 0), q->text, q->rgb, behind);
        return;
    }
    if(q->kind == W_BAR) {
        uint32_t back = q->flags & PLAYING ? C_PLAY : q->flags & PICKED ? C_PICK : C_BAR;
        const char *t = q->text;
        char part[16];
        gfx_box(q->x, q->y, q->w, q->h, back);
        gfx_box(q->x, q->y, 2, q->h, 0x55616E);
        gfx_text(&font_small, q->x + 6, q->y + 1, q->sub, 0x8B97A4, back);
        const int bb = beats();
        for(int b = 0; b < bb; b++) {                   /* the beats: a name, or nothing */
            int n = 0, next = b + 1;
            while(*t && *t != '\t') { if(n < 15) part[n++] = *t; t++; }
            part[n] = 0;
            if(*t) t++;
            if(b) gfx_box(q->x + b * q->w / bb, q->y + q->h - 9, 2, 7, 0x4A5561);
            if(n == 0) continue;
            const char *u = t;                          /* room until the next chord */
            while(next < bb && (*u == '\t' || *u == 0)) { next++; if(*u) u++; }
            int x = q->x + b * q->w / bb + (b ? 4 : 18), room = q->x + next * q->w / bb - x - 2;
            const font_t *f = gfx_width(&font_big, part) <= room ? &font_big : gfx_width(&font_mid, part) <= room ? &font_mid : &font_small;
            gfx_text(f, x, q->y + (q->h - f->height) / 2 + (f == &font_big ? 2 : 4), part, C_TEXT, back);
        }
        if(q->flags & CURSOR) gfx_frame(q->x + q->a * q->w / bb, q->y, (q->b - q->a) * q->w / bb, q->h - 1, 3, C_ON);
        return;
    }
    uint32_t rgb = q->rgb, ink = q->flags & ON ? C_DARK : q->flags & DIM ? C_FAINT : C_TEXT;
    if(q->flags & NOW) rgb = lighter(rgb, 34);
    gfx_round(q->x, q->y, q->w, q->h, 6, rgb, behind);
    if(q->flags & IDEA) gfx_frame(q->x, q->y, q->w, q->h, 3, C_ON);
    const font_t *f = q->flags & BIG ? &font_big : &font_mid;
    if(gfx_width(f, q->text) > q->w - 6) f = f == &font_big && gfx_width(&font_mid, q->text) <= q->w - 6 ? &font_mid : &font_small;
    int h = f->height + (q->sub[0] ? font_small.height - 2 : 0), y = q->y + (q->h - h) / 2;
    gfx_text(f, q->flags & LEFTLY ? q->x + 12 : q->x + (q->w - gfx_width(f, q->text)) / 2, y, q->text, ink, rgb);
    if(q->sub[0]) gfx_text(&font_small, q->x + (q->w - gfx_width(&font_small, q->sub)) / 2, y + f->height - 2, q->sub, q->flags & ON ? 0x4A3A10 : lighter(C_SOFT, 20), rgb);
}

/* ---- the screens ---- */
static void build_top(void) {
    char t[44], k[8], s[26];
    capital(song.title[0] ? song.title : "New song", t, 30);
    if(changed) strcat(t, " *");
    button(8, 8, 268, 52, t, "song: open, save, new", TITLE, 0);
    note_name(song.key, song_flats(&song), k);
    pretty(k, s, sizeof(s));
    snprintf(t, sizeof(t), "%s %s", s, song.minor ? "minor" : "major");
    button(284, 8, 120, 52, t, "key", KEY, 0);
    snprintf(t, sizeof(t), "%d", song.tempo);
    button(412, 8, 100, 52, t, "tempo", TEMPO, 0);
    button(520, 8, 220, 52, style->name[0] ? style->name : "No style", "style", STYLE, 0);
    button(760, 8, 121, 52, "Chords", NULL, TAB1, tab == 0 ? ON : 0);
    button(889, 8, 121, 52, "Melody", NULL, TAB2, tab == 1 ? ON : 0);
    button(1018, 8, 121, 52, "Band", NULL, TAB3, tab == 2 ? ON : 0);
    button(1147, 8, 121, 52, "Song", NULL, TAB4, tab == 3 ? ON : 0);
}

static void build_sheet(void) {
    step_t at;
    int heard = band_where(&at, NULL) ? at.bar : -1, cb = cursor / beats();
    static int followed = -1;
    if(heard >= 0 && heard != followed) { followed = heard; if(heard / 4 < top || heard / 4 > top + 3) top = heard / 4; }
    if(heard < 0) followed = -1;
    for(int r = 0; r < 4; r++) for(int i = 0; i < 4; i++) {
        int n = (top + r) * 4 + i;
        char t[44] = "", sub[12], one[16];
        if(i == 0) for(int k = 3; k >= 0; k--) if(n + k < song.nbars && song.bar[n + k].mark) {   /* (its letter beside the row) */
            char m[2] = {song.bar[n + k].mark, 0};
            put_w(W_BUTTON, 8, 84 + r * 72, 44, 44, m, NULL, MARK + r, 0, mark_colour(*m));
            break;
        }
        if(n > song.nbars || n >= MAXBARS) continue;    /* (one empty bar after the last, to go on in) */
        for(int b = 0; b < beats(); b++) {
            const cell *c = n < song.nbars ? &song.bar[n].beat[b] : NULL;
            if(c && c->what) strcat(t, label(c, one, 11));
            if(b < beats() - 1) strcat(t, "\t");
        }
        snprintf(sub, sizeof(sub), "%d", n + 1);
        widget *q = put_w(W_BAR, 60 + i * 303, 72 + r * 72, 301, 68, t, sub, BARS + n, (n == heard ? PLAYING : 0) | (n >= pick_lo && n <= pick_hi ? PICKED : 0), 0);
        if(pick_lo < 0 && (n == cb || (lasting == 2 * beats() && cursor % beats() == 0 && n == cb + 1 && n <= song.nbars))) {
            q->flags |= CURSOR;
            q->a = n == cb ? cursor % beats() : 0;
            q->b = lasting >= beats() || q->a + lasting > beats() ? beats() : q->a + lasting;
        }
    }
}

static void build_pads(void) {
    static const char *const job[2][7] = {{"home", "", "", "away", "wants home", "sad home", "tense"}, {"home", "tense", "", "away", "wants home", "", ""}};
    static const uint32_t tint[2][7] = {{0x2F7D4F, 0x3A5F94, 0x3A5F94, 0x8A6A1F, 0xA5502C, 0x3A5F94, 0x5B4A78}, {0x2F7D4F, 0x5B4A78, 0x3A5F94, 0x8A6A1F, 0xA5502C, 0x3A5F94, 0x3A5F94}};
    static const char *const kind[] = {"plain", "7", "maj7", "6", "9", "sus4", "minor", "dim", "aug", "m7" FLAT "5", "/ bass"};
    const struct { const char *t; int n; } len[] = {{"2 bars", 2 * beats()}, {"1 bar", beats()}, {"2 beats", 2}, {"1 beat", 1}};
    const cell *e = edited();
    cell idea[3], c;
    int nidea = ideas ? likely(song.key, song.minor, song_at(&song, cursor - 1), idea) : 0;
    char t[16];
    words(12, 378, "Lasts", SMALL);
    for(int i = 0; i < 4; i++) button(70 + i * 104, 368, 96, 52, len[i].t, NULL, LENGTH + i, lasting == len[i].n ? ON : 0);
    button(500, 368, 96, 52, "Rest", NULL, REST1, 0);
    button(604, 368, 96, 52, "Stop hit", NULL, STOP1, e && e->accent == STOP ? ON : 0);
    button(708, 368, 96, 52, "Hold", NULL, RING1, e && e->accent == RING ? ON : 0);
    button(812, 368, 96, 52, "Early", NULL, EARLY1, e && e->early ? ON : 0);
    button(930, 368, 104, 52, LEFT " Back", NULL, BACK, 0);
    button(1042, 368, 104, 52, "Next " RIGHT, NULL, NEXT, 0);
    button(1154, 368, 118, 52, "Clear bar", NULL, CLEAR, 0);
    for(int i = 0; i < 14; i++) {
        int flags = i < 7 ? BIG : 0;
        if(i < 7) key_chord(song.key, song.minor, i, &c); else near_chord(song.key, song.minor, i - 7, &c);
        for(int k = 0; k < nidea; k++) if(idea[k].root == c.root && kind_minor(idea[k].kind) == kind_minor(c.kind)) flags |= IDEA;
        label(&c, t, sizeof(t));
        if(i < 7) put_w(W_BUTTON, 8 + i * 181, 428, 173, 84, t, flags & IDEA ? "try this" : job[song.minor][i], PAD + i, flags, tint[song.minor][i]);
        else button(140 + (i - 7) * 104, 520, 96, 52, t, NULL, NEAR + i - 7, flags);
    }
    words(12, 534, "Others that fit", SMALL);
    button(876, 520, 190, 52, "Any chord...", NULL, ANY, 0);
    put_w(W_BUTTON, 1074, 520, 198, 52, "Suggest", NULL, SUGGEST, ideas ? ON : 0, ideas ? C_ON : C_IDEA);
    words(12, 594, "Make it", SMALL);
    for(int i = 0; i < 11; i++) {
        static const uint32_t set[] = {1u << 0 | 1u << 1, 1u << 2 | 1u << 4, 1u << 3 | 1u << 26, 1u << 5 | 1u << 6, 1u << 7 | 1u << 9, 1u << 14, 0, 1u << 18, 1u << 21, 1u << 20};
        int on = e && (i == 10 ? e->bass != e->root : i == 6 ? kind_minor(e->kind) && e->kind != 18 && e->kind != 19 && e->kind != 20 : (set[i] >> e->kind & 1));
        button(90 + i * 1076 / 10, 580, 100, 52, kind[i], NULL, KIND + i, on ? ON : e ? 0 : DIM);
    }
}

static void build_tools(void) {
    static const char *const t[] = {"Part A starts here", "Part B starts here", "Part C starts here", "Part D starts here", "Copy", "Paste before", "Repeat", "Insert a bar", "Delete", "Loop them", "Done", "No part here"};
    char s[44];
    int hi = pick_hi < song.nbars ? pick_hi : song.nbars - 1;
    if(pick_lo == hi) snprintf(s, sizeof(s), "Bar %d", pick_lo + 1); else snprintf(s, sizeof(s), "Bars %d to %d", pick_lo + 1, hi + 1);
    words(16, 376, s, BIG);
    words(330, 386, "Draw a finger along the bars to pick more.", SMALL);
    for(int i = 0; i < 5; i++) button(8 + i * 254, 428, 246, 64, t[i < 4 ? i : 11], NULL, TOOL + (i < 4 ? i : 11), i < 4 && song.bar[pick_lo].mark == 'A' + i ? ON : 0);
    for(int i = 4; i < 9; i++) button(8 + (i - 4) * 254, 500, 246, 64, t[i], NULL, TOOL + i, i == 5 && nclip == 0 ? DIM : 0);
    button(8, 572, 628, 64, t[9], NULL, TOOL + 9, 0);
    put_w(W_BUTTON, 644, 572, 628, 64, t[10], NULL, TOOL + 10, 0, C_GO);
}

static uint32_t stir(uint32_t h, int v) { return (h ^ (uint32_t)v) * 16777619u; }
static void build_tune(void) {
    static const struct { const char *t, *s; } len[] = {{"4", "whole"}, {"2", "half"}, {"1", "quarter"}, {"1/2", "eighth"}, {"1/4", "16th"}};
    uint32_t h = 2166136261u, tones = 0;
    char s[44], t[26];
    double u = 0;
    if(recording && !band_playing()) record_stop();
    int bar = band_heard(&u);
    if(bar >= 0 && (bar < tview || bar > tview + 3)) tview = bar / 4 * 4;
    const int of[] = {tview, octave, tcur, tsel, note_len(), recording, tlo, thi, song.nbars, song.key, picked()};
    for(int i = 0; i < 11; i++) h = stir(h, of[i]);     /* (the grid is drawn again when anything in it has changed) */
    for(int i = 0; i < song.nnotes; i++) h = stir(stir(stir(h, song.note[i].at), song.note[i].len), song.note[i].pitch);
    for(int b = tview; b < tview + 4 && b < song.nbars; b++) for(int k = 0; k < beats(); k++) {
        const cell *c = &song.bar[b].beat[k];
        h = stir(stir(stir(h, c->what << 8 | c->root), c->kind), c->bass << 8 | c->accent << 4 | c->early);
    }
    snprintf(s, sizeof(s), "%08lX", (unsigned long)h);
    put_w(W_GRID, 8, 72, 1264, 286, s, NULL, GRID, 0, 0);
    if(tlo >= 0) {
        static const char *const name_of[] = {"Copy", "Paste over", "Repeat after", "Clear", "Up an octave", "Down an octave", "Up a semitone", "Down a semitone", "Loop them", "Done"};
        if(tlo == thi) snprintf(s, sizeof(s), "The tune in bar %d", tlo + 1); else snprintf(s, sizeof(s), "The tune in bars %d to %d", tlo + 1, thi + 1);
        words(16, 376, s, BIG);
        words(600, 386, "Draw a finger along the bars to pick more.", SMALL);
        for(int i = 0; i < 8; i++) button(8 + i % 4 * 318, 428 + i / 4 * 72, 310, 64, name_of[i], NULL, NTOOL + i, i == 1 && !tclip_bars ? DIM : 0);
        button(8, 572, 628, 64, name_of[8], NULL, NTOOL + 8, 0);
        put_w(W_BUTTON, 644, 572, 628, 64, name_of[9], NULL, NTOOL + 9, 0, C_GO);
        return;
    }
    words(12, 378, "Lasts", SMALL);
    for(int i = 0; i < 5; i++) button(70 + i * 92, 368, 84, 52, len[i].t, len[i].s, TUNES + i, tsize == i ? ON : 0);
    button(540, 368, 84, 52, "Dotted", NULL, TUNES + 5, dotted ? ON : 0);
    button(632, 368, 84, 52, "Triplet", NULL, TUNES + 6, triplet ? ON : 0);
    button(724, 368, 84, 52, "Rest", NULL, TUNES + 7, 0);
    button(816, 368, 84, 52, "Join", NULL, TUNES + 8, 0);
    button(912, 368, 80, 52, LEFT, "back", TUNES + 9, 0);
    button(1000, 368, 80, 52, RIGHT, "next", TUNES + 10, 0);
    button(1088, 368, 84, 52, "Delete", NULL, TUNES + 11, 0);
    button(1180, 368, 43, 52, "-", "8ve", TUNES + 12, octave > 36 ? 0 : DIM);
    button(1229, 368, 43, 52, "+", "8ve", TUNES + 13, octave < 84 ? 0 : DIM);
    const cell *c = song_at(&song, bar >= 0 ? bar * beats() + (int)u / UNITS : tcur / UNITS);
    if(c && c->what == CHORD) for(int i = 0; i < kinds[c->kind].n; i++) tones |= 1u << (c->root + kinds[c->kind].tone[i]) % 12;
    snprintf(s, sizeof(s), "%d %d %d", octave, keydown, tsel >= 0 ? song.note[tsel].pitch : -1);
    snprintf(t, sizeof(t), "%lu", (unsigned long)tones);
    put_w(W_PIANO, 8, 428, 1264, 152, s, t, PIANO, 0, 0);
    put_w(W_BUTTON, 8, 588, 250, 56, recording ? HALT " Stop recording" : "Record: play along", NULL, TUNES + 14, 0, recording ? C_STOP : 0x8D2F36);
    button(266, 588, 230, 56, snap == 24 ? "Snap to quarters" : snap == 12 ? "Snap to eighths" : snap == 8 ? "Snap to triplets" : "Snap to 16ths", NULL, TUNES + 15, 0);
    put_w(W_BUTTON, 504, 588, 250, 56, "Find the chords...", NULL, TUNES + 16, song.nnotes ? 0 : DIM, song.nnotes ? C_IDEA : C_DIM);
    capital(program_name(song.melody), t, sizeof(t));
    for(char *d = t; *d; d++) if(*d == '-') *d = ' ';
    button(762, 588, 270, 56, t, tune_off() ? "silent" : "plays the tune", TUNES + 17, 0);
    button(1040, 588, 232, 56, "Copy bars...", NULL, TUNES + 18, 0);
}

static void build_band(void) {
    const int n = style->nparts + 1, w = 956 / n - 8;   /* the style's players, and whoever plays the tune */
    char s[44], t[26];
    words(12, 76, "Style", SMALL);
    for(int i = 0; i < (nstyles > 9 ? 8 : 9) && spage * 8 + i < nstyles; i++) {
        int k = spage * 8 + i;
        button(8, 102 + i * 60, 300, 54, stitle[k], NULL, STYLES + i, (strcmp(sfile[k], song.style) ? sbeats[k] == beats() ? 0 : DIM : ON) | LEFTLY);
    }
    if(nstyles > 9) {
        button(8, 582, 146, 54, UP, NULL, STYLES + 18, spage ? 0 : DIM);
        button(162, 582, 146, 54, DOWN, NULL, STYLES + 19, (spage + 1) * 8 < nstyles ? 0 : DIM);
    }
    for(int i = 0; i < n; i++) {
        const int x = 324 + i * (w + 8), tune = i == n - 1;
        const part_t *p = tune ? NULL : &style->part[i];
        const char *who = tune ? "melody" : p->name;
        const mix_t *m = song_mix(&song, who, 0);
        int off = m && m->off, quiet = off || (solo[0] && strcmp(solo, who)), v = tune ? song.loudness : m && m->volume >= 0 ? m->volume : p->volume;
        int level = m && m->level ? m->level : NORMAL;
        put_w(W_PANEL, x, 72, w, 572, NULL, NULL, NONE, 0, C_BAR);
        capital(who, t, sizeof(t));
        button(x + 4, 78, w - 8, 36, t, NULL, NONE, 0);
        wid[nwid - 1].rgb = C_BAR;
        const char *plays = program_name(tune ? song.melody : p->program), *dash;
        if(!strncmp(plays, "kit-", 4)) { capital(plays + 4, s, sizeof(s)); strcpy(t, "kit"); }
        else {                                          /* (two words on two lines) */
            capital(plays, s, sizeof(s));
            dash = strchr(plays, '-');
            t[0] = 0;
            if(dash) { s[dash - plays] = 0; snprintf(t, sizeof(t), "%s", dash + 1); }
        }
        button(x + 4, 120, w - 8, 62, s, t, WHO + i, 0);
        snprintf(s, sizeof(s), "%d", v);
        put_w(W_SLIDER, x + 4, 190, w - 8, 272, s, NULL, SLIDE + i, quiet ? DIM : 0, 0)->a = v;
        button(x + 4, 470, w - 8, 52, "Off", NULL, MUTE + i, off ? ON : 0);
        button(x + 4, 528, w - 8, 52, "Solo", NULL, SOLO + i, !strcmp(solo, who) ? ON : 0);
        if(!tune) button(x + 4, 586, w - 8, 52, level == SIMPLE ? "Simple" : level == BUSY ? "Busy" : "Normal", NULL, LEVEL + i, level == NORMAL ? 0 : ON);
    }
}

static void build_song(void) {
    char s[44], t[26];
    uint32_t h = stir(stir(stir(stir(2166136261u, song.nbars), song.choruses * 64 + song.intro * 4 + (song.ending != 0)), form_mark()), beats());
    for(int b = 0; b < song.nbars; b++) h = stir(h, song.bar[b].mark);
    snprintf(s, sizeof(s), "%08lX", (unsigned long)h);
    put_w(W_FORM, 8, 72, 1264, 92, s, NULL, FORM, 0, 0);
    const uint32_t sec = (song_ms() + 500) / 1000;
    put_w(W_PANEL, 8, 176, 410, 468, NULL, NULL, NONE, 0, C_BAR);
    words(26, 188, "This song", 0);
    capital(song.title[0] ? song.title : "New song", s, 30);
    button(24, 222, 378, 60, s, file[0] ? "save it under a new name" : "tap to give it a name", SONG + 3, 0);
    button(24, 292, 184, 60, "Save", NULL, SONG + 2, song.nbars ? 0 : DIM);
    button(218, 292, 184, 60, "Open...", NULL, SONG + 1, 0);
    button(24, 362, 184, 60, "New", NULL, SONG, 0);
    put_w(W_BUTTON, 218, 362, 184, 60, "Demo", "watch and listen", SONG + 10, 0, C_IDEA);
    snprintf(s, sizeof(s), "%d bars", song.nbars ? form_bars() : 0);
    snprintf(t, sizeof(t), "%u:%02u start to end", (unsigned)(sec / 60 % 1000), (unsigned)(sec % 60));
    if(song.nbars) { words(30, 450, s, 0); words(30, 480, t, SMALL); }
    button(24, 568, 378, 60, "Line up touch...", "if it presses off target", SONG + 9, 0);

    put_w(W_PANEL, 426, 176, 428, 468, NULL, NULL, NONE, 0, C_BAR);
    words(444, 188, "How it is played", 0);
    words(444, 242, "Times through", SMALL);
    button(590, 222, 76, 60, "-", NULL, HOW, song.choruses > 1 ? 0 : DIM);
    snprintf(s, sizeof(s), "%d", song.choruses);
    button(674, 222, 80, 60, s, NULL, NONE, 0);
    button(762, 222, 76, 60, "+", NULL, HOW + 1, song.choruses < 8 ? 0 : DIM);
    words(444, 312, "Intro", SMALL);
    static const struct { const char *t; int n; } intro[] = {{"None", 0}, {"1 bar", 1}, {"2 bars", 2}, {"4 bars", 4}};
    for(int i = 0; i < 4; i++) button(506 + i * 84, 292, 80, 60, intro[i].t, NULL, HOW + 2 + i, song.intro == intro[i].n ? ON : 0);
    words(444, 382, "Ending", SMALL);
    button(590, 362, 120, 60, "Yes", NULL, HOW + 6, song.ending ? ON : 0);
    button(718, 362, 120, 60, "No", NULL, HOW + 7, song.ending ? 0 : ON);
    words(444, 452, "Beats in a bar", SMALL);
    button(590, 432, 120, 60, "4", "4/4", HOW + 8, beats() == 4 ? ON : 0);
    button(718, 432, 120, 60, "3", "3/4, a waltz", HOW + 9, beats() == 3 ? ON : 0);
    words(444, 516, "The same song, played a little differently:", SMALL);
    snprintf(s, sizeof(s), "take %d", song.take);
    button(444, 568, 120, 60, "-", NULL, HOW + 10, song.take > 1 ? 0 : DIM);
    button(572, 568, 130, 60, s, NULL, NONE, 0);
    button(710, 568, 128, 60, "New take", NULL, HOW + 11, 0);

    put_w(W_PANEL, 862, 176, 410, 468, NULL, NULL, NONE, 0, C_BAR);
    words(880, 188, "Make a file of it", 0);
    button(878, 222, 378, 84, "WAV file", "sound, to play anywhere", HOW + 17, song.nbars ? 0 : DIM);
    button(878, 316, 378, 84, "MIDI file", "notes for other programs", HOW + 16, song.nbars ? 0 : DIM);
    button(878, 410, 378, 84, "MOD file...", "music for your own game", HOW + 18, song.nbars ? 0 : DIM);
    words(880, 512, "They go on the card in", SMALL);
    snprintf(s, sizeof(s), "%.30sexport/", folder);
    words(880, 534, s, SMALL);
    words(880, 574, "Players that are off are left out.", SMALL);
    words(880, 596, "With Solo on, only that one is in it.", SMALL);
}

static void build_transport(void) {
    char s[70];
    step_t at;
    int beat, of, playing = band_playing(), n = band_loading(&of);
    put_w(W_BUTTON, 8, 656, 150, 56, playing ? HALT " Stop" : GO " Play", NULL, PLAY, 0, playing ? C_STOP : C_GO);
    button(166, 656, 124, 56, "From here", NULL, HERE, 0);
    button(298, 656, 90, 56, "Loop", NULL, LOOP, looping ? ON : 0);
    button(396, 656, 120, 56, "Count in", NULL, COUNT, counting ? ON : 0);
    if(demo) {                                          /* (what is said in a demonstration, in place of the rest) */
        uint32_t h = 2166136261u;
        for(int k = 0; k < 2; k++) for(const char *c = caption[k]; *c; c++) h = stir(h, *c + 256 * k);
        snprintf(s, sizeof(s), "%08lX", (unsigned long)h);
        put_w(W_CAPTION, 528, 648, 744, 70, s, NULL, NONE, 0, 0);
        return;
    }
    if(typed[0]) { char p[30]; pretty(typed, p, sizeof(p)); snprintf(s, sizeof(s), "%s_   Enter puts it in", p); }
    else if(message_till > plat_us()) snprintf(s, sizeof(s), "%s", message);
    else if(band_waiting()) {
        if(n) snprintf(s, sizeof(s), "%s is coming: loading %d of %d", style->name, of - n + 1, of);
        else snprintf(s, sizeof(s), "%s comes in...", style->name);
    } else if(recording) snprintf(s, sizeof(s), band_where(&at, &beat) ? "Recording: play the piano" : "Get ready...");
    else if(playing) {
        if(!band_where(&at, &beat)) snprintf(s, sizeof(s), "Counting in...");
        else if(at.section == S_INTRO) snprintf(s, sizeof(s), "Intro");
        else if(at.section == S_ENDING) snprintf(s, sizeof(s), "The end");
        else if(looping) snprintf(s, sizeof(s), "Bar %d, going round", at.bar + 1);
        else snprintf(s, sizeof(s), W < 800 ? "Bar %d of %d, time %d of %d" : "Bar %d of %d, chorus %d of %d", at.bar + 1, song.nbars, at.chorus, song.choruses);
    } else if(n) snprintf(s, sizeof(s), "Loading the band: %d of %d", of - n + 1, of);
    else if(tab == 1 && tsel >= 0) {
        char p[8], q[8];
        pretty(pitch_write(song.note[tsel].pitch, song_flats(&song), p), q, sizeof(q));
        if(picked() > 1) snprintf(s, sizeof(s), "%d notes picked: a length, or Triplet", picked());
        else snprintf(s, sizeof(s), "%s: tap a key or length, or draw along", q);
    } else if(tab == 3) snprintf(s, sizeof(s), "%s", song.nbars ? "Tap the picture to play from there" : "Put some chords in first");
    else if(tab == 2) snprintf(s, sizeof(s), "%s", song.nbars ? "Try styles while it plays" : "Put some chords in first");
    else if(tab == 1 && song.nnotes == 0) snprintf(s, sizeof(s), "Tap the piano to begin");
    else if(tab == 1) snprintf(s, sizeof(s), "Bar %d, beat %d%s", tcur / size() + 1, tcur % size() / UNITS + 1, tcur % UNITS == 12 ? " and a half" : "");
    else if(song.nbars == 0) snprintf(s, sizeof(s), "Tap a chord to begin");
    else snprintf(s, sizeof(s), "Bar %d, beat %d%s", cursor / beats() + 1, cursor % beats() + 1, edit < 0 && cursor % beats() ? ": tap a chord" : "");
    widget *q = put_w(W_LABEL, 530, 668, tab == 1 || (tab == 0 && song.nbars >= 16) ? 324 : 420, 32, s, NULL, NONE, 0, C_TEXT);
    if(gfx_width(&font_mid, q->text) > q->w) q->flags |= SMALL;
    if(tab == 1) {
        button(858, 656, 44, 56, LEFT, NULL, SCROLLUP, tview ? 0 : DIM);
        button(908, 656, 44, 56, RIGHT, NULL, SCROLLDOWN, tview + 4 <= song.nbars ? 0 : DIM);
    } else if(tab == 0 && song.nbars >= 16) {
        button(858, 656, 44, 56, UP, NULL, SCROLLUP, top ? 0 : DIM);
        button(908, 656, 44, 56, DOWN, NULL, SCROLLDOWN, (top + 4) * 4 <= song.nbars ? 0 : DIM);
    }
    button(960, 656, 96, 56, "Undo", NULL, UNDO, hat ? 0 : DIM);
    button(1064, 656, 96, 56, "Redo", NULL, REDO, hat + 1 < hcount ? 0 : DIM);
    button(1168, 656, 104, 56, "Quit", NULL, QUIT, 0);
}

static int find_key[3], find_minor[3], find_pick;
static int mod_small, mod_round = 1;                    /* what the MOD file is to be */
static void window(int x, int y, int w, int h, const char *title) {
    put_w(W_PANEL, 0, 0, 0, 0, NULL, NULL, SHIELD, 0, C_PANEL);   /* (it catches the taps outside the window) */
    put_w(W_PANEL, x, y, w, h, NULL, NULL, NONE, 0, C_PANEL);
    put_w(W_LABEL, x + 24, y + 16, w - 48, 40, title, NULL, NONE, BIG, C_TEXT);
}

static void build_panel(void) {
    char s[44], t[16];
    switch(panel) {
    case P_TROUBLE: {
        window(190, 200, 900, 330, "There is a mistake in a file");
        words(216, 272, trouble_in, 0);
        char line[44];
        const char *p = trouble;
        for(int i = 0; i < 3 && *p; i++) {              /* (its words over as many lines as they take) */
            int n = (int)strlen(p);
            if(n > 43) { n = 43; while(n > 20 && p[n] != ' ') n--; }
            snprintf(line, sizeof(line), "%.*s", n, p);
            put_w(W_LABEL, 216, 312 + i * 32, 850, 30, line, NULL, NONE, 0, C_TEXT);
            p += n;
            while(*p == ' ') p++;
        }
        words(216, 426, "Put it right, then choose it again.", SMALL);
        put_w(W_BUTTON, 846, 450, 220, 64, "Close", NULL, CLOSE, 0, C_GO);
        break; }
    case P_MOD:
        window(240, 130, 800, 460, "Make a MOD file");
        words(268, 196, "For PLAY MODFILE, in your own programs.", SMALL);
        button(264, 232, 368, 84, "Full", "32 channels: best sound", HOW + 12, mod_small ? 0 : ON);
        button(648, 232, 368, 84, "Small", "16 channels: half as big", HOW + 13, mod_small ? ON : 0);
        button(264, 332, 368, 84, "Over and over", "for a game: no ending", HOW + 14, mod_round ? ON : 0);
        button(648, 332, 368, 84, "As it is", "with its ending, if any", HOW + 15, mod_round ? 0 : ON);
        words(268, 434, mod_round ? "Intro once, then round until PLAY STOP." : "From start to end, as the WAV file.", SMALL);
        put_w(W_BUTTON, 572, 500, 220, 64, "Make it", NULL, HOW + 19, 0, C_GO);
        button(806, 500, 210, 64, "Cancel", NULL, CLOSE, 0);
        break;
    case P_MODGO: {
        const int done = export_mod_done();
        window(290, 220, 700, 250, "Making a MOD file");
        put_w(W_PANEL, 326, 310, 628, 28, NULL, NULL, NONE, 0, C_PAD);
        if(done > 0) put_w(W_PANEL, 330, 314, done * 620 / 100, 20, NULL, NULL, NONE, 0, 0x4BA3D8);
        snprintf(s, sizeof(s), "The instruments: %d%%", done);
        put_w(W_LABEL, 330, 360, 380, 30, s, NULL, NONE, 0, C_TEXT);
        put_w(W_BUTTON, 734, 380, 220, 64, "Stop", NULL, CLOSE, 0, C_STOP);
        break; }
    case P_EXPORT: {
        const uint32_t ms = export_wav_ms(), all = song_ms();
        window(290, 220, 700, 250, "Making a WAV file");
        put_w(W_PANEL, 326, 310, 628, 28, NULL, NULL, NONE, 0, C_PAD);
        if(ms > 2000) put_w(W_PANEL, 330, 314, (int)((ms > all ? 1 : (double)ms / all) * 620), 20, NULL, NULL, NONE, 0, 0x4BA3D8);
        snprintf(s, sizeof(s), "%lu:%02lu of about %lu:%02lu", (unsigned long)(ms / 60000), (unsigned long)(ms / 1000 % 60), (unsigned long)(all / 60000), (unsigned long)(all / 1000 % 60));
        put_w(W_LABEL, 330, 360, 380, 30, s, NULL, NONE, 0, C_TEXT);
        put_w(W_BUTTON, 734, 380, 220, 64, "Stop", NULL, CLOSE, 0, C_STOP);
        break; }
    case P_OPEN: case P_STYLE:
        window(140, 70, 1000, 580, panel == P_OPEN ? "Open a song" : "Choose a style");
        for(int i = 0; i < 18 && page * 18 + i < nnames; i++) {
            capital(names[page * 18 + i], s, 30);
            int other = 0;
            for(int k = 0; panel == P_STYLE && k < nstyles; k++) if(!strcmp(sfile[k], names[page * 18 + i])) { snprintf(s, sizeof(s), "%.27s", stitle[k]); other = sbeats[k] != beats(); }
            button(164 + i % 3 * 320, 134 + i / 3 * 68, 312, 60, s, NULL, FILES + i, !strcmp(names[page * 18 + i], panel == P_OPEN ? file : song.style) ? ON : other ? DIM : 0);
        }
        if(nnames == 0) words(170, 150, panel == P_OPEN ? "There are no songs yet" : "There are no styles in the folder styles", 0);
        if(nnames > 18) { button(164, 570, 150, 60, LEFT, NULL, FILES + 30, page ? 0 : DIM); button(322, 570, 150, 60, RIGHT, NULL, FILES + 31, (page + 1) * 18 < nnames ? 0 : DIM); }
        put_w(W_BUTTON, 804, 570, 312, 60, "Close", NULL, CLOSE, 0, C_GO);
        break;
    case P_NAME: {
        static const char *const row[] = {"1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm-"};
        window(110, 90, 1060, 530, "Name the song");
        snprintf(s, sizeof(s), "%s_", name);
        put_w(W_BUTTON, 480, 104, 666, 56, s, NULL, NONE, 0, C_PAD);
        for(int r = 0; r < 4; r++) for(int i = 0; row[r][i]; i++) {
            char k[2] = {shift ? toupper((unsigned char)row[r][i]) : row[r][i], 0};
            button(134 + r * 34 + i * 100, 176 + r * 76, 92, 68, k, NULL, LETTER + r * 10 + i, 0);
        }
        button(134, 484, 150, 60, "Shift", NULL, LETTER + 50, shift ? ON : 0);
        button(292, 484, 420, 60, "Space", NULL, LETTER + 51, 0);
        button(720, 484, 130, 60, "Delete", NULL, LETTER + 52, 0);
        put_w(W_BUTTON, 858, 484, 140, 60, "Save", NULL, LETTER + 53, 0, C_GO);
        button(1006, 484, 140, 60, "Cancel", NULL, CLOSE, 0);
        break; }
    case P_KEY:
        window(140, 90, 1000, 500, "Choose the key");
        for(int i = 0; i < 24; i++) {
            int major = i < 12 ? i : (i + 3) % 12;
            note_name(i % 12, major == 5 || major == 10 || major == 3 || major == 8 || major == 1 || major == 6, t);
            pretty(t, s, sizeof(s));
            if(i >= 12) strcat(s, "m");
            button(164 + i % 12 % 6 * 160, 150 + i / 12 * 160 + i % 12 / 6 * 72, 152, 64, s, NULL, KEYS + i, song.key == i % 12 && song.minor == i / 12 ? ON : 0);
        }
        button(164, 500, 632, 64, "Move the song's chords to the new key", NULL, KEYS + 24, transpose ? ON : 0);
        put_w(W_BUTTON, 804, 500, 312, 64, "Close", NULL, CLOSE, 0, C_GO);
        break;
    case P_TEMPO:
        window(300, 170, 680, 330, "Tempo");
        snprintf(s, sizeof(s), "%d", song.tempo);
        button(324, 236, 112, 80, "-10", NULL, TEMPOS, 0);
        button(444, 236, 112, 80, "-1", NULL, TEMPOS + 1, 0);
        put_w(W_BUTTON, 564, 236, 152, 80, s, "beats a minute", NONE, BIG, C_PAD);
        button(724, 236, 112, 80, "+1", NULL, TEMPOS + 2, 0);
        button(844, 236, 112, 80, "+10", NULL, TEMPOS + 3, 0);
        button(324, 400, 200, 72, "Tap the beat here", NULL, TEMPOS + 4, 0);
        snprintf(s, sizeof(s), "%d", style->usual);
        button(532, 400, 200, 72, "The style's own", s, TEMPOS + 5, 0);
        put_w(W_BUTTON, 740, 400, 216, 72, "Close", NULL, CLOSE, 0, C_GO);
        break;
    case P_ANY: case P_BASS:
        window(60, 70, 1160, 570, panel == P_ANY ? "Any chord" : "Which bass note?");
        if(panel == P_ANY) { label(&any, s, 16); put_w(W_BUTTON, 500, 84, 300, 60, s, NULL, NONE, BIG, C_PAD); }
        for(int i = 0; i < 12; i++) {
            const cell *e = edited();
            pretty(note_name(i, song_flats(&song), t), s, sizeof(s));
            button(84 + i % 12 * 93, 160, 87, 72, s, NULL, ROOT + i, (panel == P_ANY ? any.root : e ? e->bass : -1) == i ? ON : 0);
        }
        if(panel == P_ANY) for(int i = 0; i < nkinds; i++) {
            pretty(kinds[i].name[0] ? kinds[i].name : "major", s, sizeof(s));
            if(i == 1) strcpy(s, "minor");
            button(84 + i % 7 * 159, 252 + i / 7 * 70, 153, 62, s, NULL, KINDS + i, any.kind == i ? ON : 0);
        }
        if(panel == P_ANY) put_w(W_BUTTON, 720, 552, 320, 68, "Put it in", NULL, KINDS + 35, 0, C_GO);
        button(1048, 552, 148, 68, "Close", NULL, CLOSE, 0);
        break;
    case P_QUIT: case P_NEW:
        window(340, 230, 600, 230, "Save the changes?");
        put_w(W_BUTTON, 364, 320, 180, 100, "Save", NULL, SONG + 20, 0, C_GO);
        put_w(W_BUTTON, 552, 320, 180, 100, "Don't save", NULL, SONG + 21, 0, C_STOP);
        button(740, 320, 176, 100, "Go back", NULL, CLOSE, 0);
        break;
    case P_TUNER: {
        const int kit = who_for >= 0 && style->part[who_for].kind == DRUMS, plays = who_for < 0 ? song.melody : style->part[who_for].program;
        if(who_for < 0) strcpy(s, "Who plays the tune?"); else snprintf(s, sizeof(s), kit ? "Which kit for the %s?" : "Who plays the %s part?", style->part[who_for].name);
        window(110, 90, 1060, 540, s);
        for(int i = 0, n = 0; programs(i) >= 0; i++) {
            int there = 0;
            if((programs(i) > 127) != kit) continue;
            for(int k = 0; k < nnames; k++) if(!strcmp(names[k], program_name(programs(i)))) there = 1;
            capital(program_name(programs(i)) + (kit ? 4 : 0), s, 30);
            for(char *d = s; *d; d++) if(*d == '-') *d = ' ';
            button(134 + n % 5 * 204, 150 + n / 5 * 66, 196, 58, s, who_for >= 0 && programs(i) == own[who_for] ? "the style's own" : NULL, there ? TUNER + i : NONE, programs(i) == plays ? ON : there ? 0 : DIM);
            n++;
        }
        if(who_for < 0) {
            words(140, 572, "Volume", SMALL);
            button(220, 550, 70, 60, "-", NULL, TUNER + 34, 0);
            snprintf(s, sizeof(s), "%d", song.loudness);
            button(298, 550, 80, 60, s, NULL, NONE, 0);
            button(386, 550, 70, 60, "+", NULL, TUNER + 35, 0);
            button(470, 550, 200, 60, "Silent", NULL, TUNER + 36, tune_off() ? ON : 0);
        }
        put_w(W_BUTTON, 846, 550, 300, 60, "Close", NULL, CLOSE, 0, C_GO);
        break; }
    case P_FIND:
        window(210, 120, 860, 430, "Find the chords");
        words(236, 188, "The tune sounds as if it is in", SMALL);
        for(int i = 0; i < 3; i++) {
            int k = find_minor[i] ? (find_key[i] + 3) % 12 : find_key[i];
            pretty(note_name(find_key[i], k == 5 || k == 10 || k == 3 || k == 8 || k == 1 || k == 6, t), s, sizeof(s));
            strcat(s, find_minor[i] ? " minor" : " major");
            button(234 + i * 272, 216, 264, 72, s, i == 0 ? "most likely" : i == 1 ? "or perhaps" : "the song's key now", FIND + i, find_pick == i ? ON : 0);
        }
        button(234, 312, 400, 84, "Only where a bar has none", "what you have put in stays", FIND + 3, 0);
        button(642, 312, 400, 84, "Every bar", "the chords there are go", FIND + 4, 0);
        words(236, 426, "Then listen, and change what you like.", SMALL);
        words(236, 450, "Undo takes it all back.", SMALL);
        put_w(W_BUTTON, 742, 464, 300, 64, "Close", NULL, CLOSE, 0, C_GO);
        break;
    case P_ALIGN: {
        int x = cross ? 1120 : 160, y = cross ? 630 : 90;
        put_w(W_PANEL, 0, 0, 1280, 720, NULL, NULL, SHIELD, 0, C_PAD);
        put_w(W_LABEL, 340, 330, 700, 40, "Touch the middle of the cross", NULL, NONE, BIG, C_TEXT);
        put_w(W_PANEL, x - 34, y - 2, 68, 4, NULL, NULL, NONE, 0, C_ON);
        put_w(W_PANEL, x - 2, y - 34, 4, 68, NULL, NULL, NONE, 0, C_ON);
        break; }
    }
}

static void build(void) {
    nwid = 0;
    if(panel != P_ALIGN) {
        build_top();
        if(tab == 3) build_song();
        else if(tab == 2) build_band();
        else if(tab == 1) build_tune();
        else { build_sheet(); if(pick_lo >= 0) build_tools(); else build_pads(); }
        build_transport();
    }
    if(panel) build_panel();
    layout = (demo != NULL) * 4096 + (panel * 4 + tab) * 8 + (tlo >= 0) * 4 + (pick_lo >= 0) * 2 + (song.nbars >= 16);
}

/* ---- presses ---- */
static pointer_t ptr;
static int pressed = NONE, pressed_x, pressed_y, moved, held, first_bar, hover;
static uint64_t pressed_at;

static int find(int x, int y) {                         /* the widget there: the top one */
    for(int i = nwid - 1; i >= 0; i--) {
        const widget *q = &wid[i];
        if(q->kind == W_PANEL && q->id == SHIELD) return SHIELD;
        if(x >= q->x && x < q->x + q->w && y >= q->y && y < q->y + q->h && (q->id != NONE || (panel && q->kind == W_PANEL))) return q->id;
    }
    return NONE;
}
static int bar_at(int x, int y, int *beat) {
    for(int i = 0; i < nwid; i++) if(wid[i].kind == W_BAR && x >= wid[i].x && x < wid[i].x + wid[i].w && y >= wid[i].y && y < wid[i].y + wid[i].h) {
        if(beat) *beat = (x - wid[i].x) * beats() / wid[i].w;
        return wid[i].id - BARS;
    }
    return -1;
}

static void list_of(const char *sub, const char *ext) {
    char path[300];
    snprintf(path, sizeof(path), "%s%s", folder, sub);
    nnames = plat_files(path, ext, names, 96);
    page = 0;
}
static void list(const char *sub) { list_of(sub, ".txt"); }
static void ask_name(void) { panel = P_NAME; shift = 1; snprintf(name, sizeof(name), "%s", file[0] ? file : ""); shift = name[0] == 0; }
static void save_or_ask(int then) { after_save = then; if(file[0]) { song_save(); panel = P_NONE; } else ask_name(); }
static void new_song(void) {
    char old[24];
    band_stop();
    strcpy(old, song.style);
    song_new(&song);
    strcpy(song.style, old);
    if(style->nparts) song.beats = style->beats;        /* (in the style's time) */
    song.tempo = style->usual ? style->usual : 120;
    solo[0] = 0;
    if(dress_up()) band_refit();
    apply_mix();
    file[0] = 0;
    fresh_start();
}
static void then(void) {                                /* what was waiting for the song to be saved or not */
    if(after_save == P_QUIT) leaving = 1;
    if(after_save == P_NEW) { new_song(); go_tab(0); }
    if(after_save == P_DEMO) { after_save = P_NONE; demo_start(); }
    if(after_save == P_OPEN) { list("songs"); panel = P_OPEN; }
    after_save = P_NONE;
}

static void named(void) {
    char clean[32];
    int n = 0;
    for(int i = 0; name[i] && n < 31; i++) clean[n++] = name[i] == ' ' ? '_' : name[i];
    while(n && clean[n - 1] == '_') n--;
    clean[n] = 0;
    if(n == 0) { say("It needs a name"); return; }
    snprintf(song.title, sizeof(song.title), "%s", name);
    strcpy(file, clean);
    panel = P_NONE;
    song_save();
    then();
}

static void tune_act(int i) {                           /* the tune's own buttons */
    int k, to;
    switch(i) {
    case 0: case 1: case 2: case 3: case 4: tsize = i; note_length(); break;
    case 5: dotted = !dotted; triplet = 0; note_length(); break;
    case 6:
        if(picked() > 1) { triplets(); break; }
        triplet = !triplet; dotted = 0; note_length();
        break;
    case 7:                                             /* a rest */
        if(tsel >= 0) { to = picked_end(); take_note(tsel); tcur = to; show_tcur(); break; }
        if(tcur + note_len() >= MAXBARS * size()) break;
        remember();
        tune_clear(&song, tcur, tcur + note_len());
        tcur += note_len();
        show_tcur();
        band_changed();
        break;
    case 8:                                             /* the note before made longer */
        if(picked() > 1) {                              /* (several: they become one, the first) */
            to = picked_end();
            remember();
            pick_note(lengthen(tsel, to));
            band_changed();
            break;
        }
        k = tsel >= 0 ? tsel : before(tcur);
        if(k < 0 || (tsel < 0 && song.note[k].at + song.note[k].len != tcur)) { say("Put a note in first"); break; }
        to = song.note[k].at + song.note[k].len + note_len();
        if(to >= MAXBARS * size()) break;
        remember();
        k = lengthen(k, to);
        if(tsel >= 0) tsel = k; else tcur = to;
        show_tcur();
        band_changed();
        break;
    case 9:
        k = before(tsel >= 0 ? song.note[tsel].at : tcur);
        if(tsel >= 0) { if(k >= 0) { pick_note(k); if(!band_playing()) hear_note(song.note[k].pitch); } }
        else {
            int end = k >= 0 ? song.note[k].at + song.note[k].len : 0;
            to = tcur - note_len();
            tcur = k >= 0 && end >= tcur ? song.note[k].at : to > end ? to : end;
        }
        show_tcur();
        break;
    case 10:
        if(tsel >= 0) { tcur = picked_end(); tsel = -1; }
        else { k = tune_at(&song, tcur); tcur = k >= 0 ? song.note[k].at + song.note[k].len : tcur + note_len(); }
        if(tcur > (MAXBARS - 1) * size()) tcur = (MAXBARS - 1) * size();
        show_tcur();
        break;
    case 11:
        k = tsel >= 0 ? tsel : tune_at(&song, tcur) >= 0 ? tune_at(&song, tcur) : before(tcur);
        if(k >= 0) take_note(k);
        break;
    case 12: if(octave > 36) octave -= 12; break;
    case 13: if(octave < 84) octave += 12; break;
    case 14: if(recording) record_stop(); else record_start(); break;
    case 15: snap = snap == 24 ? 12 : snap == 12 ? 8 : snap == 8 ? 6 : 24; break;
    case 16:
        if(song.nnotes == 0) break;
        tune_key(&song, find_key, find_minor);
        find_key[2] = song.key; find_minor[2] = song.minor;
        find_pick = 0;
        panel = P_FIND;
        break;
    case 17: list_of(band_inst(), ".ins"); who_for = -1; panel = P_TUNER; break;
    case 18: tlo = thi = tcur / size() < MAXBARS ? tcur / size() : MAXBARS - 1; tsel = -1; break;
    }
}

static const char *who_is(int i) { return i < style->nparts ? style->part[i].name : "melody"; }
static void set_volume(int i, int v) {
    v = v < 0 ? 0 : v > 100 ? 100 : v;
    if(i >= style->nparts) song.loudness = v;
    else { mix_t *m = song_mix(&song, who_is(i), 1); if(m) m->volume = v; }
    changed = 1;
    apply_mix();
}
static void choose_style(const char *n) {
    remember();
    if(style_load(n) == 0 && (song.tempo < style->slowest || song.tempo > style->fastest)) song.tempo = style->usual;
}
static void band_act(int id) {
    if(id >= STYLES) {
        int i = id - STYLES;
        if(i == 18) { if(spage) spage--; }
        else if(i == 19) { if((spage + 1) * 8 < nstyles) spage++; }
        else if(spage * 8 + i < nstyles && strcmp(sfile[spage * 8 + i], song.style)) choose_style(sfile[spage * 8 + i]);
        return;
    }
    if(id >= WHO) { who_for = id - WHO < style->nparts ? id - WHO : -1; list_of(band_inst(), ".ins"); panel = P_TUNER; return; }
    if(id >= LEVEL) {                                   /* normal, busy, simple */
        remember();
        mix_t *m = song_mix(&song, who_is(id - LEVEL), 1);
        if(m) m->level = m->level == BUSY ? SIMPLE : m->level == SIMPLE ? 0 : BUSY;
    } else if(id >= SOLO) { const char *w = who_is(id - SOLO); if(!strcmp(solo, w)) solo[0] = 0; else snprintf(solo, sizeof(solo), "%s", w); }
    else if(id >= MUTE) { remember(); mix_t *m = song_mix(&song, who_is(id - MUTE), 1); if(m) m->off = !m->off; }
    apply_mix();
}
static void go_tab(int t) {
    if(t == tab) return;
    if(tab == 1) cursor = tcur / size() * beats() < song.nbars * beats() ? tcur / size() * beats() : song.nbars * beats();
    if(t == 1) { tcur = cursor / beats() * size(); tview = tcur / size() / 4 * 4; head_x = -1; }
    tab = t; tlo = tsel = -1; pick_lo = pick_hi = -1;
    if(t == 0) go_to(cursor);
}

/* the song as a file in export/ */
static const char *export_path(const char *ext) {
    static char path[300];
    snprintf(path, sizeof(path), "%sexport", folder);
    mkdir(path, 0777);                                  /* (it may be there already) */
    snprintf(path, sizeof(path), "%sexport/%s.%s", folder, file[0] ? file : "new_song", ext);
    return path;
}
static void export_said(const char *ext) { snprintf(message, sizeof(message), "Made export/%.20s.%s", file[0] ? file : "new_song", ext); message_till = plat_us() + 8000000; }
static void as_mixed(uint8_t *level, uint8_t *volume) { /* the players as they are heard now */
    for(int p = 0; p < style->nparts; p++) {
        const mix_t *m = song_mix(&song, style->part[p].name, 0);
        level[p] = m && m->level ? m->level : NORMAL;
        volume[p] = (m && m->off) || (solo[0] && strcmp(solo, style->part[p].name)) ? 0 : m && m->volume >= 0 ? m->volume : style->part[p].volume;
    }
}
static void song_act(int i) {
    static const int intro[] = {0, 1, 2, 4};
    uint8_t level[MAXPARTS], volume[MAXPARTS];
    const int tune = !tune_off() && (!solo[0] || !strcmp(solo, "melody"));
    char error[80];
    if(i == 0 || i == 1) { const int n = song.choruses + (i ? 1 : -1); if(n >= 1 && n <= 8) { remember(); song.choruses = n; band_changed(); } }
    else if(i >= 2 && i <= 5) { remember(); song.intro = intro[i - 2]; }
    else if(i == 6 || i == 7) { remember(); song.ending = i == 6; band_changed(); }
    else if(i == 8 || i == 9) set_meter(i == 8 ? 4 : 3);
    else if(i == 10) { if(song.take > 1) { remember(); song.take--; } }
    else if(i == 11) { remember(); song.take = song.take % 99 + 1; }
    else if(song.nbars == 0) say("The song is empty");
    else if(i == 16) {
        as_mixed(level, volume);
        if(export_midi(export_path("mid"), &song, style, level, volume, tune, error)) say(error); else export_said("mid");
    } else if(i == 12 || i == 13) mod_small = i == 13;
    else if(i == 14 || i == 15) mod_round = i == 14;
    else if(i == 18) panel = P_MOD;
    else if(i == 19) {
        panel = P_NONE;
        if(recording) record_stop();
        band_stop();
        if(band_loading(NULL)) { say("Wait until the band has loaded"); return; }
        as_mixed(level, volume);
        if(export_mod_start(export_path("mod"), &song, style, level, volume, tune, mod_small, mod_round, error)) say(error); else panel = P_MODGO;
    } else if(i == 17) {
        if(recording) record_stop();
        band_stop();
        if(band_loading(NULL)) { say("Wait until the band has loaded"); return; }
        if(export_wav_start(export_path("wav"), &song, error)) say(error); else panel = P_EXPORT;
    }
}
static void export_on(void) {                           /* a little more of the WAV or MOD file, between two looks at the screen */
    char error[80];
    const uint64_t until = plat_us() + 60000;
    const int mod = panel == P_MODGO;
    for(int i = 0; i < 12 && plat_us() < until; i++) {
        const int more = mod ? export_mod(error) : export_wav(error);
        if(more > 0) continue;
        panel = P_NONE;
        if(more) say(error); else export_said(mod ? "mod" : "wav");
        return;
    }
}

static void act(int id) {
    static uint64_t taps[4];
    if(recording && id != TUNES + 14 && id != PLAY && id != TUNES + 15) {      /* (what cannot be done as it records ends it, or waits) */
        if((id >= TAB1 && id <= TAB4) || id == QUIT || id == TITLE || id == HERE || id == UNDO || id == REDO || id == LOOP) record_stop(); else return;
    }
    if(id >= TUNES && id < TUNES + 19) { tune_act(id - TUNES); return; }
    if(id >= NTOOL && id < NTOOL + 10) { tune_tool(id - NTOOL); return; }
    if(id >= MUTE && id < STYLES + 20) { band_act(id); return; }
    if(id >= HOW && id < HOW + 20) { song_act(id - HOW); return; }
    if(id >= FIND && id < FIND + 3) { find_pick = id - FIND; return; }
    if(id == FIND + 3 || id == FIND + 4) {
        remember();
        song.key = find_key[find_pick]; song.minor = find_minor[find_pick];
        find_chords(&song, 0, song.nbars, id == FIND + 4);
        panel = P_NONE;
        band_changed();
        say("Chords found: have a listen");
        return;
    }
    if(id >= TUNER && id < TUNER + 37) {
        int i = id - TUNER;
        remember();
        if(i < 34 && who_for >= 0) {
            mix_t *m = song_mix(&song, who_is(who_for), 1);
            if(m) m->program = programs(i) == own[who_for] ? 255 : programs(i);
            if(dress_up()) band_refit();
        } else if(i < 34) song.melody = programs(i);
        else if(i == 36) { mix_t *m = song_mix(&song, "melody", 1); if(m) m->off = !m->off; }
        else { song.loudness += i == 34 ? -10 : 10; if(song.loudness < 0) song.loudness = 0; if(song.loudness > 100) song.loudness = 100; }
        apply_mix();
        return;
    }
    if(id >= LETTER && id < LETTER + 60) {
        static const char *const row[] = {"1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm-"};
        int i = id - LETTER, n = (int)strlen(name);
        if(i == 50) shift = !shift;
        else if(i == 53) named();
        else if(i == 52) { if(n) name[n - 1] = 0; }
        else if(n < 24) { name[n] = i == 51 ? ' ' : shift ? toupper((unsigned char)row[i / 10][i % 10]) : row[i / 10][i % 10]; name[n + 1] = 0; if(i < 50) shift = 0; }
        return;
    }
    if(id >= FILES && id < FILES + 18) {
        int i = page * 18 + id - FILES, was_open = panel == P_OPEN;
        panel = P_NONE;
        if(i >= nnames) return;
        if(was_open) { song_load(names[i]); settings_save(); }
        else choose_style(names[i]);
        return;
    }
    if(id == FILES + 30) { if(page) page--; return; }
    if(id == FILES + 31) { if((page + 1) * 18 < nnames) page++; return; }
    if(id >= KINDS && id < KINDS + nkinds) { any.kind = id - KINDS; if(!band_playing()) band_hear(&any); return; }
    if(id == KINDS + 35) { put_in(&any); return; }
    if(id >= ROOT && id < ROOT + 12) {
        if(panel == P_ANY) { any.root = any.bass = id - ROOT; if(!band_playing()) band_hear(&any); }
        else { cell *c = edited(); if(c) { remember(); c->bass = id - ROOT; band_changed(); if(!band_playing()) band_hear(c); } panel = P_NONE; }
        return;
    }
    if(id >= KEYS && id < KEYS + 24) { set_key(id - KEYS); return; }
    if(id == KEYS + 24) { transpose = !transpose; return; }
    if(id >= TOOL && id < TOOL + 12) { tool(id - TOOL); return; }
    if(id >= KIND && id < KIND + 11) { make_it(id - KIND); return; }
    if(id >= LENGTH && id < LENGTH + 4) { const int of[] = {2 * beats(), beats(), 2, 1}; lasting = of[id - LENGTH]; chosen = 1; return; }
    if(id >= TEMPOS && id < TEMPOS + 6) {
        static const int by[] = {-10, -1, 1, 10};
        int i = id - TEMPOS, t = song.tempo;
        if(i < 4) t += by[i];
        else if(i == 5) t = style->usual;
        else {                                          /* the beat tapped: the last four taps */
            uint64_t at = plat_us();
            int n = 0;
            if(at - taps[0] > 2000000) memset(taps, 0, sizeof(taps));
            memmove(taps + 1, taps, sizeof(taps) - sizeof(taps[0]));
            taps[0] = at;
            while(n < 3 && taps[n + 1]) n++;
            if(n) t = (int)(60000000ull * n / (taps[0] - taps[n]));
        }
        song.tempo = t < 40 ? 40 : t > 260 ? 260 : t;
        changed = 1;
        return;
    }
    switch(id) {
    case SHIELD: if(panel != P_NAME && panel != P_ALIGN) panel = P_NONE; break;
    case CLOSE: panel = P_NONE; after_save = P_NONE; trouble_in[0] = 0; break;
    case TITLE: go_tab(3); break;
    case KEY: panel = P_KEY; break;
    case TEMPO: panel = P_TEMPO; break;
    case STYLE: find_styles(); list("styles"); panel = P_STYLE; break;
    case TAB1: case TAB2: case TAB3: case TAB4: go_tab(id - TAB1); break;
    case PLAY: if(recording) record_stop(); else if(band_playing()) band_stop(); else play(-1); break;
    case HERE: { int b = tab == 1 ? tcur / size() : cursor / beats(); play(b < song.nbars ? b : 0); break; }
    case LOOP: looping = !looping; if(band_playing()) play(looping ? cursor / beats() < song.nbars ? cursor / beats() : 0 : -1); break;
    case COUNT: counting = !counting; break;
    case UNDO: back_to(-1); break;
    case REDO: back_to(1); break;
    case QUIT: if(changed) { panel = P_QUIT; after_save = P_QUIT; } else leaving = 1; break;
    case SCROLLUP: if(tab == 1) { if(tview) tview--; } else if(top) top--; break;
    case SCROLLDOWN: if(tab == 1) { if(tview + 4 <= song.nbars) tview++; } else if((top + 4) * 4 <= song.nbars) top++; break;
    case REST1: { cell c = {REST, 0, 0, 0, 0, 0}; put_in(&c); break; }
    case STOP1: case RING1: case EARLY1: accent(id); break;
    case BACK: if(chosen && lasting < beats()) place(cursor - lasting); else go_to(cursor > 0 ? (cursor - 1) : 0); break;
    case NEXT: if(chosen && lasting < beats()) { place(cursor + lasting); break; } { int b = cursor + 1, end = song.nbars * beats(); while(b < end && b % beats() && at_beat(b)->what == EMPTY) b++; go_to(b); break; }
    case CLEAR: clear_bar(); break;
    case ANY: { const cell *c = edited(); if(c) { any = *c; any.accent = any.early = 0; any.bass = any.root; } panel = P_ANY; break; }
    case SUGGEST: ideas = !ideas; break;
    case SONG: if(changed) { panel = P_NEW; after_save = P_NEW; } else { panel = P_NONE; new_song(); go_tab(0); } break;
    case SONG + 1: if(changed) { panel = P_NEW; after_save = P_OPEN; } else { list("songs"); panel = P_OPEN; } break;
    case SONG + 2: save_or_ask(P_NONE); break;
    case SONG + 3: after_save = P_NONE; ask_name(); break;
    case SONG + 10: if(changed) { panel = P_NEW; after_save = P_DEMO; } else demo_start(); break;
    case SONG + 9: panel = P_ALIGN; cross = 0; break;
    case SONG + 20: save_or_ask(after_save); if(panel == P_NONE) then(); break;
    case SONG + 21: panel = P_NONE; changed = 0; then(); break;
    }
}

static void form_tap(int x) {                           /* the song's picture: played from the bar there */
    for(int i = 0; i < nwid; i++) if(wid[i].kind == W_FORM && song.nbars) {
        const int intro = song.intro < song.nbars ? song.intro : song.nbars;
        int bar = (x - wid[i].x - 8) * form_bars() / (wid[i].w - 16) - intro;
        if(bar >= song.choruses * song.nbars) bar = song.choruses * song.nbars - 1;
        looping = 0;
        play(bar < 0 ? -1 : bar / song.nbars * MAXBARS + bar % song.nbars);
        return;
    }
}
static int grid_note = -1, grid_by, grid_way, grid_kept, grid_bar, piano_x;
static void slide(int id) {                             /* the slider to where the press is */
    for(int i = 0; i < nwid; i++) if(wid[i].id == id && wid[i].kind == W_SLIDER) {
        int v = (wid[i].y + wid[i].h - 15 - ptr.y) * 100 / (wid[i].h - 30);
        set_volume(id - SLIDE, v);
        return;
    }
}
static void press(void) {
    pressed = find(ptr.x, ptr.y);
    pressed_x = ptr.x; pressed_y = ptr.y; pressed_at = plat_us(); moved = held = 0;
    first_bar = pressed >= BARS ? pressed - BARS : -1;
    if(pressed >= PAD && pressed < PAD + 7) { cell c; key_chord(song.key, song.minor, pressed - PAD, &c); put_in(&c); }   /* (heard as it is pressed) */
    if(pressed >= NEAR && pressed < NEAR + 7) { cell c; near_chord(song.key, song.minor, pressed - NEAR, &c); put_in(&c); }
    if(pressed == TEMPOS + 4) act(pressed);
    if(pressed == PIANO) { piano_x = ptr.x; tune_key_press(piano_at(ptr.x, ptr.y)); }
    if(pressed >= SLIDE && pressed < SLIDE + 14) { remember(); slide(pressed); }
    grid_note = -1;
    if(pressed == GRID && !recording && ptr.x >= X(60)) {
        int at = tview * size() + (ptr.x - X(60)) * VIEW / (X(1272) - X(60));
        grid_bar = at / size();
        if(tlo >= 0 || grid_bar >= MAXBARS) return;
        if((grid_note = tune_at(&song, at)) >= 0) {     /* a note picked */
            grid_by = grid_way = 0;
            grid_kept = picked() > 1 && grid_note >= tsel && grid_note < tsel + picked();       /* (one of several: they stay) */
            if(!grid_kept) pick_note(grid_note);
            if(!band_playing()) hear_note(song.note[grid_note].pitch);
        } else {                                        /* or a place: the beat, or finer if the length set is */
            int step = triplet ? note_len() : tsize > 2 ? 4 * UNITS >> tsize : UNITS;
            tcur = at / step * step;
            tsel = -1;
        }
    }
}

static void moving(void) {                              /* a press that goes on */
    if(abs(ptr.x - pressed_x) > W / 80 || abs(ptr.y - pressed_y) > H / 50) moved = 1;
    if(pressed >= SLIDE && pressed < SLIDE + 14) { slide(pressed); return; }
    if(pressed == PIANO) {                              /* a second finger down as the first lifts is seen as a jump: a new key */
        int jump = abs(ptr.x - piano_x) > (key_x(1) - key_x(0)) / 2;
        piano_x = ptr.x;
        if(jump && find(ptr.x, ptr.y) == PIANO) { tune_key_release(); tune_key_press(piano_at(ptr.x, ptr.y)); }
        return;
    }
    if(pressed == GRID) {
        int b = tview + (ptr.x < X(60) ? 0 : (ptr.x - X(60)) * 4 / (X(1272) - X(60))), long_press = !moved && !held && (ptr.right || plat_us() - pressed_at > 600000);
        if(recording || pressed_x < X(60) || grid_bar >= MAXBARS) return;
        if(b > tview + 3) b = tview + 3;
        if(b >= MAXBARS) b = MAXBARS - 1;
        if(grid_note >= 0 && grid_note < song.nnotes && !long_press) {
            if(!moved) return;
            if(!grid_way) grid_way = abs(ptr.x - pressed_x) > abs(ptr.y - pressed_y) ? 1 : 2;
            if(grid_way == 1) {                         /* drawn along: the notes from there to the finger are picked */
                int k = before(tview * size() + (ptr.x - X(60)) * VIEW / (X(1272) - X(60)) + 1);
                if(k < 0) k = 0;
                pick_note(k < grid_note ? k : grid_note);
                tend = k < grid_note ? grid_note : k;
                held = 1;
                grid_kept = 0;
                return;
            }
            int by = (pressed_y - ptr.y) * 25 / (Y(358) - Y(72)) - grid_by;     /* up or down: their pitch */
            if(by == 0) return;
            if(!held) remember();
            held = 1;
            if(move_picked(by)) { grid_by += by; hear_note(song.note[grid_note].pitch); }
        } else if((moved && grid_note < 0) || long_press) {                    /* drawn along, or held: the bars are picked */
            held = 1; grid_note = -1;
            tlo = b < grid_bar ? b : grid_bar;
            thi = b < grid_bar ? grid_bar : b;
            tsel = -1;
        }
        return;
    }
    if(first_bar < 0) return;
    int b = bar_at(ptr.x, ptr.y, NULL);
    if(moved && b >= 0 && b != first_bar && song.nbars) {           /* drawn along the bars: they are picked */
        pick_lo = b < first_bar ? b : first_bar;
        pick_hi = b < first_bar ? first_bar : b;
        if(pick_hi >= song.nbars) pick_hi = song.nbars - 1;
        if(pick_lo > pick_hi) pick_lo = pick_hi;
    } else if(!moved && !held && first_bar < song.nbars && (plat_us() - pressed_at > 600000 || ptr.right)) {   /* held: its panel */
        held = 1;
        pick_lo = pick_hi = first_bar;
    }
}

static void release(void) {
    int id = find(pressed_x, pressed_y), beat = 0, b;
    if(pressed >= SLIDE && pressed < SLIDE + 14) { pressed = NONE; return; }
    if(pressed == PIANO || pressed == GRID) {
        if(pressed == PIANO) tune_key_release();
        else if(grid_note >= 0 && held) band_changed();
        else if(grid_note >= 0 && grid_kept && grid_note < song.nnotes) pick_note(grid_note);   /* (tapped: that one alone) */
        else if(tlo >= 0 && !held && pressed_x >= X(60) && grid_bar < MAXBARS) tlo = thi = grid_bar;
        pressed = NONE;
        return;
    }
    if(pressed == FORM && !panel) { if(!moved) form_tap(pressed_x); pressed = NONE; return; }
    if(panel == P_ALIGN) {
        static int x0, y0;
        if(cross == 0) { x0 = cross_x; y0 = cross_y; cross = 1; }
        else {
            int dx = cross_x - x0, dy = cross_y - y0;
            /* (only touches that were near the crosses: a wrong correction would put every button out of reach) */
            if(dx > W / 3 && dy > H / 3 && abs(x0 - X(160)) < W / 6 && abs(y0 - Y(90)) < H / 6 && abs(cross_x - X(1120)) < W / 6 && abs(cross_y - Y(630)) < H / 6) {
                line_up[0] = (double)(X(1120) - X(160)) / dx; line_up[1] = X(160) - line_up[0] * x0;
                line_up[2] = (double)(Y(630) - Y(90)) / dy; line_up[3] = Y(90) - line_up[2] * y0;
                settings_save();
                say("Lined up");
            } else say("Those were not the crosses: left as it was");
            panel = P_NONE;
        }
    } else if(first_bar >= 0) {
        if(!moved && !held && (b = bar_at(pressed_x, pressed_y, &beat)) >= 0) {
            if(pick_lo >= 0) pick_lo = pick_hi = b < song.nbars ? b : song.nbars - 1;
            else if(chosen && lasting < beats()) place(b * beats() + beat / lasting * lasting);
            else go_to(b * beats() + beat);
        }
    } else if(id == pressed && id != NONE && find(ptr.x, ptr.y) == id && !(id >= PAD && id < NEAR + 7) && id != TEMPOS + 4) act(id);
    pressed = NONE;
    first_bar = -1;
}

static void pointer(void) {
    static int was_down, gaps, wheel, started;
    pointer_t p;
    plat_pointer(&p);
    if(demo) demo_pointer(&p);
    if(swallow) { if(p.down || p.right) p.down = p.right = 0; else swallow = 0; }
    cross_x = p.x; cross_y = p.y;
    if(!p.mouse) { p.x = (int)(p.x * line_up[0] + line_up[1]); p.y = (int)(p.y * line_up[2] + line_up[3]); }
    if(!started) { started = 1; wheel = p.wheel; }
    if(p.down || p.right) { gaps = 0; ptr = p; }
    else if(was_down && ++gaps < 2) return;             /* (let go only after two readings without a touch) */
    else { if(p.mouse) ptr = p; ptr.down = ptr.right = 0; ptr.mouse = p.mouse; }
    static int raw_x, raw_y;
    if(p.down) { raw_x = cross_x; raw_y = cross_y; }
    cross_x = raw_x; cross_y = raw_y;
    int down = ptr.down || ptr.right;
    if(down && !was_down) press();
    else if(down) moving();
    else if(was_down) release();
    was_down = down;
    hover = ptr.mouse && !down ? find(ptr.x, ptr.y) : NONE;
    if(p.wheel != wheel) {                              /* the wheel: the tempo under it, or the song */
        int by = p.wheel > wheel ? 1 : -1;
        wheel = p.wheel;
        if(hover == TEMPO) { song.tempo += by; if(song.tempo < 40) song.tempo = 40; if(song.tempo > 260) song.tempo = 260; changed = 1; }
        else if(hover >= SLIDE && hover < SLIDE + 14) { int i = hover - SLIDE; const mix_t *m = song_mix(&song, who_is(i), 0); set_volume(i, (i >= style->nparts ? song.loudness : m && m->volume >= 0 ? m->volume : style->part[i].volume) + 4 * by); }
        else if(!panel && tab < 2) act(by > 0 ? SCROLLUP : SCROLLDOWN);
    }
}

static void keys(void) {
    int k;
    while((k = plat_key()) >= 0) {
        if(demo) { demo_break(); continue; }
        int n = (int)strlen(panel == P_NAME ? name : typed);
        if(panel == P_NAME) {
            if(k == 13 || k == 10) named();
            else if(k == 27) panel = P_NONE;
            else if(k == 8 || k == 127) { if(n) name[n - 1] = 0; }
            else if((isalnum(k) || k == ' ' || k == '-') && n < 24) { name[n] = k; name[n + 1] = 0; }
            continue;
        }
        if(k == 27) { if(typed[0]) typed[0] = 0; else if(panel) { panel = P_NONE; after_save = P_NONE; trouble_in[0] = 0; } else if(recording) record_stop(); else if(pick_lo >= 0) pick_lo = pick_hi = -1; else if(tlo >= 0) tlo = -1; else if(tsel >= 0) tsel = -1; else if(band_playing()) band_stop(); continue; }
        if(panel == P_MOD) {                            /* full, small, over and over, as it is; Enter makes it */
            const char *o = k ? strchr("fsoa\r\n", k) : NULL;
            if(o) act(HOW + (o[0] == '\r' || o[0] == '\n' ? 19 : 12 + (int)strlen("fsoa") - (int)strlen(o) + 2));
            continue;
        }
        if(panel) continue;
        if(k == 9) { act(TAB1 + (tab + 1) % 4); continue; }     /* (Tab: the next screen) */
        if(tab == 2 && (k == 0x80 || k == 0x81)) {      /* (the band's screen: the arrows go through the styles) */
            for(int i = 0; i < nstyles; i++) if(!strcmp(sfile[i], song.style)) {
                int to = i + (k == 0x80 ? -1 : 1);
                if(to >= 0 && to < nstyles) { spage = nstyles > 9 ? to / 8 : 0; choose_style(sfile[to]); }
                break;
            }
            continue;
        }
        if(tab == 3 && (k == 'm' || k == 'w' || k == 'o')) { act(HOW + (k == 'm' ? 16 : k == 'w' ? 17 : 18)); continue; }
        if(tab >= 2 && k != ' ' && k != 26 && k != 25 && k != 19) continue;
        if(tab == 1) {                                  /* the tune: letters are notes, 1 to 5 the lengths */
            int last = tsel >= 0 ? tsel : before(tcur), p = last >= 0 ? song.note[last].pitch : octave + 12;
            static const char other[] = ".trj\x82\x83\x08\x7f-+=", does[] = {5, 6, 7, 8, 9, 10, 11, 11, 12, 13, 13};
            const char *o = k ? strchr(other, k) : NULL;
            if(recording && k != ' ') continue;
            if(k >= 'a' && k <= 'g') {
                static const uint8_t at[] = {9, 11, 0, 2, 4, 5, 7};
                int q = p / 12 * 12 + at[k - 'a'];
                if(q - p > 6) q -= 12;
                if(p - q > 6) q += 12;
                note_in(q);
                if(!band_playing()) hear_note(q);
            } else if((k == 0x80 || k == 0x81) && last >= 0) {      /* the last note, or the one picked, up or down */
                if(p + (k == 0x80 ? 1 : -1) < 24 || p + (k == 0x80 ? 1 : -1) > 108) continue;
                remember();
                if(tsel >= 0) move_picked(k == 0x80 ? 1 : -1); else song.note[last].pitch += k == 0x80 ? 1 : -1;
                hear_note(song.note[last].pitch);
                band_changed();
            } else if(k >= '1' && k <= '5') act(TUNES + k - '1');
            else if(o) act(TUNES + does[o - other]);
            else if(k == ' ') act(PLAY);
            else if(k == 26) act(UNDO);
            else if(k == 25) act(REDO);
            else if(k == 19) save_or_ask(P_NONE);
            continue;
        }
        if(k == 13 || k == 10) {
            cell c;
            if(typed[0] == 0) continue;
            typed[0] = toupper((unsigned char)typed[0]);
            if(!strcasecmp(typed, "rest")) { memset(&c, 0, sizeof(c)); c.what = REST; put_in(&c); }
            else if(chord_read(typed, &c) == 0) put_in(&c);
            else { snprintf(message, sizeof(message), "\"%s\" is not a chord it knows", typed); message_till = plat_us() + 4000000; }
            typed[0] = 0;
        } else if(k == 8 || k == 127) { if(n) typed[n - 1] = 0; else if(cursor > 0) { go_to(cursor - 1); } }
        else if(k == ' ') act(PLAY);
        else if(k == 0x82) act(BACK);
        else if(k == 0x83) act(NEXT);
        else if(k == 0x80) go_to(cursor >= 4 * beats() ? cursor - 4 * beats() : 0);
        else if(k == 0x81) go_to(cursor + 4 * beats());
        else if(k == 26) act(UNDO);
        else if(k == 25) act(REDO);
        else if(k == 19) save_or_ask(P_NONE);
        else if(k > 32 && k < 127 && n < 12) { typed[n] = k; typed[n + 1] = 0; }
    }
}

static void show(void) {
    build();
    for(int i = 0; i < nwid; i++) {
        widget *q = &wid[i];
        if(q->kind == W_BUTTON && q->id != NONE && !(q->flags & DIM) && (pressed != NONE ? pressed == q->id : hover == q->id)) q->flags |= NOW;
    }
    int all = layout != waslayout || nwid != nwas;
    for(int i = 0; i < nwid && !all; i++) if(wid[i].x != was[i].x || wid[i].y != was[i].y || wid[i].w != was[i].w) all = 1;
    if(panel) for(int i = 0; i < nwid && wid[i].id != SHIELD && !all; i++) if(memcmp(&wid[i], &was[i], sizeof(widget))) all = 1;   /* (a window is over it) */
    if(all) { gfx_afresh(); gfx_box(0, 0, W, H, C_BACK); if(tab < 2) gfx_box(0, Y(362), W, Y(646) - Y(362), C_PAD); }
    for(int i = 0; i < nwid; i++) if(all || memcmp(&wid[i], &was[i], sizeof(widget))) draw(&wid[i], behind_of(i));
    if(tab == 1 && panel == P_NONE) {                   /* the line that follows the music: only its own columns drawn */
        double u = 0;
        int b = band_heard(&u), x = b >= tview && b < tview + 4 ? grid_x(b * size() + (int)u) : -1, old = head_x;
        if(x != old) { head_x = x; if(old >= 0) draw_grid(old, old + 3); if(x >= 0) draw_grid(x, x + 3); }
    }
    memcpy(was, wid, nwid * sizeof(widget));
    nwas = nwid;
    waslayout = layout;
    gfx_show(ptr.mouse ? ptr.x : -1, ptr.y);
}

int ui_start(const char *where) {
    snprintf(folder, sizeof(folder), "%s", where);
    hmost = plat_big() ? 60 : 16;
    history = malloc(hmost * sizeof(song_t));
    if(history == NULL || gfx_start()) return -1;
    song_new(&song);
    band_tune(song.melody, song.loudness, 0);
    find_styles();
    char *t = read_file("", "orchestra.ini"), last[32] = "-";
    if(t) {
        char *p = strstr(t, "song "), *q = strstr(t, "touch ");
        if(p) sscanf(p, "song %31s", last);
        if(q && sscanf(q, "touch %lf %lf %lf %lf", &line_up[0], &line_up[1], &line_up[2], &line_up[3]) != 4) { line_up[0] = line_up[2] = 1; line_up[1] = line_up[3] = 0; }
        free(t);
    }
    if(last[0] == '-' || song_load(last)) { new_song(); style_load("bossa"); song.tempo = style->usual ? style->usual : 120; }
    return 0;
}

int ui_open(const char *n) { return song_load(n); }
void ui_demo(void) { demo_again = 1; demo_start(); }

int ui_step(void) {
    const char *e;
    if(plat_poll()) { export_wav_stop(); export_mod_stop(); return 1; }
    band_tick();
    if((e = band_error()) != NULL) say(e);
    keys();
    demo_step();
    pointer();
    if(heard_note >= 0 && plat_us() > heard_till) hear_note(-1);
    if(trouble_in[0] && panel == P_NONE) panel = P_TROUBLE;
    if(panel != P_EXPORT) export_wav_stop();            /* (its window closed: the file goes) */
    if(panel != P_MODGO) export_mod_stop();
    if(panel == P_EXPORT || panel == P_MODGO) export_on();
    show();
    return leaving;
}
const char *ui_message(void) { return plat_us() < message_till ? message : ""; }
