/* music.c: songs, styles and the arranger (music.h). MIT License, as cmm2img.h.
   The arranger is host/arrange.py's, step for step and whim for whim (the same random numbers in the same order), so that
   host/check_arrange.py can compare their notes. Change one and the other must follow. */
#include "music.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(char *error, int line, const char *fmt, ...) {
    va_list a;
    int n = line ? snprintf(error, 100, "line %d: ", line) : 0;
    va_start(a, fmt);
    vsnprintf(error + n, 100 - n, fmt, a);
    va_end(a);
    return -1;
}

/* ---- chords ---- */
const kind_t kinds[] = {
    {"", 3, {0, 4, 7}}, {"m", 3, {0, 3, 7}}, {"7", 4, {0, 4, 7, 10}}, {"maj7", 4, {0, 4, 7, 11}}, {"m7", 4, {0, 3, 7, 10}},
    {"6", 4, {0, 4, 7, 9}}, {"m6", 4, {0, 3, 7, 9}}, {"9", 5, {0, 4, 7, 10, 14}}, {"maj9", 5, {0, 4, 7, 11, 14}},
    {"m9", 5, {0, 3, 7, 10, 14}}, {"11", 5, {0, 5, 7, 10, 14}}, {"13", 5, {0, 4, 7, 10, 21}}, {"69", 5, {0, 4, 7, 9, 14}},
    {"add9", 4, {0, 4, 7, 14}}, {"sus4", 3, {0, 5, 7}}, {"sus2", 3, {0, 2, 7}}, {"7sus4", 4, {0, 5, 7, 10}},
    {"9sus4", 5, {0, 5, 7, 10, 14}}, {"dim", 3, {0, 3, 6}}, {"dim7", 4, {0, 3, 6, 9}}, {"m7b5", 4, {0, 3, 6, 10}},
    {"aug", 3, {0, 4, 8}}, {"7#5", 4, {0, 4, 8, 10}}, {"7b5", 4, {0, 4, 6, 10}}, {"7b9", 5, {0, 4, 7, 10, 13}},
    {"7#9", 5, {0, 4, 7, 10, 15}}, {"mmaj7", 4, {0, 3, 7, 11}}, {"5", 2, {0, 7}}};
const int nkinds = sizeof(kinds) / sizeof(kinds[0]);
static const struct { const char *name; uint8_t kind; } also[] = {
    {"maj", 0}, {"min", 1}, {"-", 1}, {"M7", 3}, {"min7", 4}, {"-7", 4}, {"sus", 14}, {"7sus", 16}, {"+", 21}, {"aug7", 22}};

int kind_find(const char *name) {
    for(int i = 0; i < nkinds; i++) if(!strcmp(kinds[i].name, name)) return i;
    for(unsigned i = 0; i < sizeof(also) / sizeof(also[0]); i++) if(!strcmp(also[i].name, name)) return also[i].kind;
    return -1;
}
static int has(int kind, int tone) {
    for(int i = 0; i < kinds[kind].n; i++) if(kinds[kind].tone[i] == tone) return 1;
    return 0;
}
int kind_minor(int kind) { return has(kind, 3); }

static int letter(const char **p) {                     /* C to B and its # or b, as 0-11; -1 */
    static const int8_t at[7] = {9, 11, 0, 2, 4, 5, 7};
    if(**p < 'A' || **p > 'G') return -1;
    int n = at[*(*p)++ - 'A'];
    if(**p == '#') { n++; (*p)++; } else if(**p == 'b') { n += 11; (*p)++; }
    return n % 12;
}

int chord_read(const char *t, cell *c) {
    char name[12];
    int n = 0, r;
    memset(c, 0, sizeof(*c));
    c->what = CHORD;
    if(*t == '<') { c->early = 1; t++; }
    if((r = letter(&t)) < 0) return -1;
    c->root = c->bass = r;
    while(*t && *t != '/' && *t != '!' && *t != '_') { if(n == 11) return -1; name[n++] = *t++; }
    name[n] = 0;
    if((r = kind_find(name)) < 0) return -1;
    c->kind = r;
    if(*t == '/') { t++; if((r = letter(&t)) < 0) return -1; c->bass = r; }
    if(*t == '!') { c->accent = STOP; t++; } else if(*t == '_') { c->accent = RING; t++; }
    return *t ? -1 : 0;
}

char *note_name(int p, int flats, char *out) {
    static const char sharp[] = "C\0\0C#\0D\0\0D#\0E\0\0F\0\0F#\0G\0\0G#\0A\0\0A#\0B\0\0", flat[] = "C\0\0Db\0D\0\0Eb\0E\0\0F\0\0Gb\0G\0\0Ab\0A\0\0Bb\0B\0\0";
    strcpy(out, (flats ? flat : sharp) + 3 * (p % 12));
    return out;
}

char *chord_write(const cell *c, int flats, char *out) {
    char r[4], b[4];
    note_name(c->root, flats, r);
    note_name(c->bass, flats, b);
    snprintf(out, 16, "%s%s%s%s%s%s", c->early ? "<" : "", r, kinds[c->kind].name, c->bass != c->root ? "/" : "",
             c->bass != c->root ? b : "", c->accent == STOP ? "!" : c->accent == RING ? "_" : "");
    return out;
}

/* ---- songs ---- */
void song_new(song_t *s) {
    memset(s, 0, sizeof(*s));
    strcpy(s->title, "New song");
    strcpy(s->style, "bossa");
    s->tempo = 120; s->choruses = 2; s->intro = 2; s->ending = 1; s->take = 1; s->beats = 4;
    s->melody = 73; s->loudness = 90;
}

/* ---- the tune ---- */
int tune_at(const song_t *s, int at) {
    for(int i = 0; i < s->nnotes; i++) if(s->note[i].at <= at && at < s->note[i].at + s->note[i].len) return i;
    return -1;
}
int tune_end(const song_t *s) { return s->nnotes ? s->note[s->nnotes - 1].at + s->note[s->nnotes - 1].len : 0; }

void tune_clear(song_t *s, int from, int to) {
    int n = 0;
    if(to <= from) return;
    for(int i = 0; i < s->nnotes; i++) {
        note_t x = s->note[i];
        if(x.at >= from && x.at < to) continue;
        if(x.at < from && x.at + x.len > from) x.len = from - x.at;
        s->note[n++] = x;
    }
    s->nnotes = n;
}

int tune_put(song_t *s, int at, int len, int pitch, int vel) {
    int bar = s->beats * UNITS, i;
    if(at < 0 || len < 1 || at + len > MAXBARS * bar) return -1;
    tune_clear(s, at, at + len);
    if(s->nnotes == MAXNOTES) return -1;
    for(i = s->nnotes; i > 0 && s->note[i - 1].at > at; i--) s->note[i] = s->note[i - 1];
    s->note[i].at = at; s->note[i].len = len; s->note[i].pitch = pitch; s->note[i].vel = vel;
    s->nnotes++;
    while(s->nbars * bar < at + len) memset(&s->bar[s->nbars++], 0, sizeof(bar_t));
    return i;
}

void tune_shift(song_t *s, int from, int by) {
    int most = MAXBARS * s->beats * UNITS, n = 0;
    if(by < 0) tune_clear(s, from + by, from);
    for(int i = 0; i < s->nnotes; i++) {
        note_t x = s->note[i];
        if(x.at >= from) x.at += by;
        if(x.at + x.len <= most) s->note[n++] = x;
    }
    s->nnotes = n;
}

static int letter(const char **p);
int pitch_read(const char *t) {
    int r = letter(&t);
    if(r < 0 || *t < '0' || *t > '9' || t[1]) return -1;
    if(t[-1] == 'b' && r == 11) r -= 12;                /* (Cb5 is below C5) */
    if(t[-1] == '#' && r == 0) r += 12;
    return r + 12 * (*t - '0' + 1);
}
char *pitch_write(int p, int flats, char *out) {
    note_name(p, flats, out);
    sprintf(out + strlen(out), "%d", p / 12 - 1);
    return out;
}
static int length_read(const char *t) {                 /* beats as 2, 3/2 or 1/3, in units; 0 if it is not one */
    char *e;
    long n = strtol(t, &e, 10), d = 1;
    if(e == t) return 0;
    if(*e == '/') { t = e + 1; d = strtol(t, &e, 10); if(e == t) return 0; }
    if(*e || d < 1 || d > UNITS || n < 1 || n > 64 || n * UNITS % d) return 0;
    return (int)(n * UNITS / d);
}
static void length_write(int u, char *out) {
    int a = u, b = UNITS;
    while(b) { int t = a % b; a = b; b = t; }
    if(UNITS / a == 1) sprintf(out, "%d", u / a); else sprintf(out, "%d/%d", u / a, UNITS / a);
}


mix_t *song_mix(song_t *s, const char *who, int make) {
    for(int i = 0; i < s->nmix; i++) if(!strcmp(s->mix[i].who, who)) return &s->mix[i];
    if(!make || s->nmix == 16) return NULL;
    mix_t *m = &s->mix[s->nmix++];
    memset(m, 0, sizeof(*m));
    snprintf(m->who, sizeof(m->who), "%s", who);
    m->volume = -1; m->program = 255;
    return m;
}

int song_flats(const song_t *s) {                       /* F, Bb, Eb, Ab, Db and their relative minors (and Gb) */
    int k = s->minor ? (s->key + 3) % 12 : s->key;
    return k == 5 || k == 10 || k == 3 || k == 8 || k == 1 || k == 6 || (k == 0);
}

static char *next_line(char **p) {                      /* a line without its comment and spaces at the end, or NULL */
    char *s = *p, *e;
    if(s == NULL || *s == 0) return NULL;
    e = strchr(s, '\n');
    if(e) { *e = 0; *p = e + 1; } else *p = s + strlen(s);
    if((e = strchr(s, '\'')) != NULL) *e = 0;
    e = s + strlen(s);
    while(e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r')) *--e = 0;
    return s;
}
static char *skip(char *s) { while(*s == ' ' || *s == '\t') s++; return s; }
static char *word(char **p) {                           /* the next word, cut off */
    char *s = skip(*p), *e = s;
    if(*s == 0) return NULL;
    while(*e && *e != ' ' && *e != '\t') e++;
    *p = e;
    if(*e) { *e = 0; *p = e + 1; }
    return s;
}

int song_read(song_t *s, char *text, char *error) {
    char *l;
    int line = 0, tunebar = 0, tied = -1;
    song_new(s);
    s->title[0] = 0;
    s->choruses = 1; s->intro = 0; s->tempo = 0;
    while((l = next_line(&text)) != NULL) {
        char *bar = strchr(l, '|'), *p = skip(l);
        line++;
        if(*p == 0) continue;
        if(bar == NULL) {
            char *k = word(&p), *v = skip(p);
            if(!strcmp(k, "title")) snprintf(s->title, sizeof(s->title), "%s", v);
            else if(!strcmp(k, "style")) snprintf(s->style, sizeof(s->style), "%s", v);
            else if(!strcmp(k, "key")) {
                const char *q = v;
                int r = letter(&q);
                if(r < 0 || (*q && strcmp(q, "m"))) return fail(error, line, "\"%s\" is not a key", v);
                s->key = r; s->minor = *q == 'm';
            } else if(!strcmp(k, "meter")) {
                if((strcmp(v, "4/4") && strcmp(v, "3/4")) || s->nbars || s->nnotes) return fail(error, line, "meter is 4/4 or 3/4, above the bars");
                s->beats = *v - '0';
            } else if(!strcmp(k, "tempo")) s->tempo = atoi(v);
            else if(!strcmp(k, "choruses")) s->choruses = atoi(v);
            else if(!strcmp(k, "intro")) s->intro = atoi(v);
            else if(!strcmp(k, "ending")) s->ending = !strcmp(v, "on");
            else if(!strcmp(k, "take")) s->take = atoi(v);
            else if(!strcmp(k, "mix")) {                /* mix piano 60 busy play organ; mix strings off */
                char *w = word(&v);
                mix_t *m = w ? song_mix(s, w, 1) : NULL;
                while(m && (w = word(&v)) != NULL) {
                    if(*w >= '0' && *w <= '9') m->volume = atoi(w) > 100 ? 100 : atoi(w);
                    else if(!strcmp(w, "off")) m->off = 1;
                    else if(!strcmp(w, "simple")) m->level = SIMPLE;
                    else if(!strcmp(w, "normal")) m->level = NORMAL;
                    else if(!strcmp(w, "busy")) m->level = BUSY;
                    else if(!strcmp(w, "play") && (w = word(&v)) != NULL) {
                        int i = 0;
                        while(programs(i) >= 0 && strcmp(program_name(programs(i)), w)) i++;
                        if(programs(i) < 0) return fail(error, line, "no instrument is called \"%s\"", w);
                        m->program = programs(i);
                    } else return fail(error, line, "mix does not know \"%s\"", w ? w : "play");
                }
            }
            else if(!strcmp(k, "melody")) {
                char *who = word(&v);
                int i = 0;
                while(programs(i) >= 0 && (!who || programs(i) > 127 || strcmp(program_name(programs(i)), who))) i++;
                if(programs(i) < 0) return fail(error, line, "no instrument is called \"%s\"", who ? who : "");
                s->melody = programs(i);
                who = word(&v);
                s->loudness = who ? atoi(who) : 90;
                if(s->loudness < 0 || s->loudness > 100) s->loudness = 90;
            }
            else return fail(error, line, "\"%s\" is not a word it knows", k);
            continue;
        }
        *bar++ = 0;
        char *h = word(&p), mark = h ? *h : 0;
        if(h && !strcmp(h, "tune")) {                   /* the tune, a bar at a time: E5:3/2 F5:1/2 r:1 G5:1~ */
            while(bar && *bar) {
                char *e = strchr(bar, '|'), *w;
                int full = s->beats * UNITS, at = 0, any = 0;
                if(e) *e++ = 0;
                while((w = word(&bar)) != NULL) {
                    char *len = strchr(w, ':');
                    int more = w[strlen(w) - 1] == '~', n = UNITS, pitch;
                    if(more) w[strlen(w) - 1] = 0;
                    if(len) { *len++ = 0; n = length_read(len); }
                    if(n == 0 || at + n > full) return fail(error, line, "the tune's bar %d does not add up", tunebar + 1);
                    if(strcmp(w, "r")) {
                        if((pitch = pitch_read(w)) < 0) return fail(error, line, "\"%s\" is not a note such as E5", w);
                        int start = tunebar * full + at;
                        if(tied >= 0 && s->note[tied].pitch == pitch && s->note[tied].at + s->note[tied].len == start) s->note[tied].len += n;
                        else if(tunebar >= MAXBARS || (tied = tune_put(s, start, n, pitch, 92)) < 0) return fail(error, line, "the tune is too long");
                        if(!more) tied = -1;
                    } else tied = -1;
                    at += n;
                    any = 1;
                }
                if(any || e) tunebar++;
                bar = e;
            }
            continue;
        }
        if(h && (h[1] || mark < 'A' || mark > 'D')) return fail(error, line, "a part is A, B, C or D");
        while(bar && *bar) {
            char *e = strchr(bar, '|'), *w, *one[BEATS];
            int n = 0;
            if(e) *e++ = 0;
            while((w = word(&bar)) != NULL) { if(n == BEATS) return fail(error, line, "a bar has too many chords"); one[n++] = w; }
            bar = e;
            if(n == 0) continue;
            if(s->beats % n) return fail(error, line, "%d chords do not divide a bar of %d beats", n, s->beats);
            if(s->nbars == MAXBARS) return fail(error, line, "a song has %d bars at most", MAXBARS);
            if(tunebar) return fail(error, line, "the chords come before the tune");
            bar_t *b = &s->bar[s->nbars++];
            memset(b, 0, sizeof(*b));
            b->mark = mark;
            mark = 0;
            for(int i = 0; i < n; i++) {
                cell *c = &b->beat[i * s->beats / n];
                if(!strcmp(one[i], ".")) continue;
                if(!strcmp(one[i], "rest")) { c->what = REST; continue; }
                if(chord_read(one[i], c)) { memset(c, 0, sizeof(*c)); return fail(error, line, "\"%s\" is not a chord it knows", one[i]); }
            }
        }
    }
    if(s->choruses < 1) s->choruses = 1;
    if(s->choruses > 8) s->choruses = 8;
    if(s->intro > 4) s->intro = 4;
    if(s->tempo < 0 || s->tempo > 300) s->tempo = 120;
    return 0;
}

int song_write(const song_t *s, char *out, int size) {
    char key[4], name[16];
    int n = 0, col = 0, flats = song_flats(s);
#define PUT(...) do { if(n < size) n += snprintf(out + n, size - n, __VA_ARGS__); } while(0)
    PUT("title     %s\nkey       %s%s\ntempo     %d\nstyle     %s\nchoruses  %d\nintro     %d\nending    %s\ntake      %d\n\n", s->title,
        note_name(s->key, flats, key), s->minor ? "m" : "", s->tempo, s->style, s->choruses, s->intro, s->ending ? "on" : "off", s->take);
    if(s->beats != 4) { n--; PUT("meter     %d/4\n\n", s->beats); }     /* (over the blank line) */
    for(int i = 0; i < s->nbars; i++) {
        const bar_t *b = &s->bar[i];
        if(col == 4 || (b->mark && col)) { PUT(" |\n"); col = 0; }
        if(col == 0) PUT("%c", b->mark ? b->mark : ' ');
        col++;
        int half = s->beats / 2, only1 = 1, only2 = s->beats == 4;
        for(int k = 1; k < s->beats; k++) if(b->beat[k].what) { only1 = 0; if(k != half) only2 = 0; }
        int step = only1 ? s->beats : only2 ? half : 1;
        PUT(" |");
        for(int k = 0; k < s->beats; k += step)
            PUT(" %s", b->beat[k].what == EMPTY ? "." : b->beat[k].what == REST ? "rest" : chord_write(&b->beat[k], flats, name));
    }
    if(col) PUT(" |\n");
    for(int i = 0, n2 = 0; i < s->nmix; i++) {
        const mix_t *m = &s->mix[i];
        static const char *const level[] = {"", " simple", " normal", " busy"};
        if(m->volume < 0 && !m->level && !m->off && m->program == 255) continue;
        PUT("%smix       %s", n2++ ? "" : "\n", m->who);
        if(m->volume >= 0) PUT(" %d", m->volume);
        PUT("%s%s", level[m->level], m->off ? " off" : "");
        if(m->program != 255) PUT(" play %s", program_name(m->program));
        PUT("\n");
    }
    if(s->nnotes) {
        const int full = s->beats * UNITS, bars = (tune_end(s) + full - 1) / full;
        PUT("\nmelody    %s %d\n", program_name(s->melody), s->loudness);
        for(int b = 0, i = 0; b < bars; b++) {
            int at = b * full, end = at + full;
            PUT("%s", b % 4 ? " |" : b ? " |\ntune |" : "tune |");
            while(at < end) {
                char len[12];
                while(i < s->nnotes && s->note[i].at + s->note[i].len <= at) i++;
                const note_t *x = i < s->nnotes && s->note[i].at < end ? &s->note[i] : NULL;
                int to = x && x->at <= at ? (x->at + x->len < end ? x->at + x->len : end) : x ? x->at : end;
                length_write(to - at, len);
                if(x && x->at <= at) PUT(" %s:%s%s", pitch_write(x->pitch, flats, name), len, x->at + x->len > to ? "~" : "");
                else PUT(" r:%s", len);
                at = to;
            }
        }
        PUT(" |\n");
    }
#undef PUT
    return n < size ? n : size - 1;
}

const cell *song_at(const song_t *s, int beat) {
    for(; beat >= 0; beat--) {
        const cell *c = beat / s->beats < s->nbars ? &s->bar[beat / s->beats].beat[beat % s->beats] : NULL;
        if(c && c->what) return c;
    }
    return NULL;
}

void song_put(song_t *s, int beat, int beats, const cell *c) {
    int end = beat + beats, have = s->nbars * s->beats;
    if(end > MAXBARS * s->beats) return;
    const cell *old = end < have ? song_at(s, end) : NULL;
    cell after;
    if(old) after = *old;
    while(s->nbars * s->beats < end) memset(&s->bar[s->nbars++], 0, sizeof(bar_t));
    for(int b = beat; b < end; b++) memset(&s->bar[b / s->beats].beat[b % s->beats], 0, sizeof(cell));
    s->bar[beat / s->beats].beat[beat % s->beats] = *c;
    if(old && s->bar[end / s->beats].beat[end % s->beats].what == EMPTY) {
        after.accent = after.early = 0;
        s->bar[end / s->beats].beat[end % s->beats] = after;
    }
}

/* ---- styles ---- */
static const struct { uint8_t note; const char *name; } drums[] = {
    {36, "kick"}, {37, "rim"}, {38, "snare"}, {39, "clap"}, {42, "hat"}, {44, "pedal"}, {46, "open"}, {45, "lowtom"}, {47, "midtom"},
    {50, "hightom"}, {49, "crash"}, {51, "ride"}, {53, "bell"}, {54, "tambourine"}, {56, "cowbell"}, {60, "hibongo"}, {61, "lobongo"},
    {63, "hiconga"}, {64, "loconga"}, {70, "shaker"}, {69, "cabasa"}, {75, "claves"}, {81, "triangle"}};
static const struct { uint8_t program; const char *name; } instruments[] = {
    {0, "piano"}, {4, "electric-piano"}, {11, "vibraphone"}, {16, "organ"}, {21, "accordion"}, {24, "nylon-guitar"},
    {25, "steel-guitar"}, {26, "jazz-guitar"}, {27, "clean-guitar"}, {29, "rock-guitar"}, {32, "upright-bass"},
    {33, "finger-bass"}, {34, "pick-bass"}, {36, "slap-bass"}, {40, "violin"}, {48, "warm-strings"}, {52, "choir"},
    {56, "trumpet"}, {61, "brass"}, {65, "alto-sax"}, {66, "tenor-sax"}, {71, "clarinet"}, {73, "flute"},
    {128, "kit-standard"}, {144, "kit-rock"}, {152, "kit-electronic"}, {160, "kit-jazz"}, {168, "kit-brush"}};
#define COUNT(a) (int)(sizeof(a) / sizeof(a[0]))

const char *program_name(int p) {
    for(int i = 0; i < COUNT(instruments); i++) if(instruments[i].program == p) return instruments[i].name;
    return NULL;
}
int programs(int i) { return i < COUNT(instruments) ? instruments[i].program : -1; }

static int number(const char *w, int lo, int hi, int *out) {
    char *e;
    if(w == NULL) return -1;
    long v = strtol(w, &e, 10);
    if(*e || e == w || v < lo || v > hi) return -1;
    *out = (int)v;
    return 0;
}

int style_read(style_t *st, char *text, char *error) {
    static const char *const sections[] = {"intro", "A", "B", "C", "D", "fill", "ending"};
    part_t *part = NULL;
    pattern_t *pat = NULL;
    char *l;
    int line = 0, v;
    memset(st, 0, sizeof(*st));
    st->beats = 4; st->slowest = 60; st->fastest = 200; st->usual = 120; st->grid = 8; st->swing = 50;
    while((l = next_line(&text)) != NULL) {
        char *bar = strchr(l, '|'), *p = skip(l), *w;
        line++;
        if(*p == 0) continue;
        if(bar) {                                       /* a row of a pattern */
            *bar++ = 0;
            char *name = word(&p);
            int bars = 0, drum = 0, loud = name && !strcmp(name, "loud");
            if(pat == NULL) return fail(error, line, "a row of cells with no section above it (A, B, fill...)");
            if(name == NULL) return fail(error, line, "a row needs a name");
            if(part->kind == DRUMS && !loud) {
                int i = 0;
                while(i < COUNT(drums) && strcmp(drums[i].name, name)) i++;
                if(i == COUNT(drums)) return fail(error, line, "no drum is called \"%s\"", name);
                drum = drums[i].note;
            } else if(!loud && strcmp(name, part->kind == LINE ? "notes" : "hits"))
                return fail(error, line, "\"%s\" is not a row of a %s part", name, part->kind == LINE ? "line" : "chords");
            const char *allowed = loud ? ".123456789" : part->kind == DRUMS ? ".oxX" : part->kind == LINE ? ".-12345678abcdefgn>" : ".-oxXn";
            char *out = st->cells + st->used;
            while(bar && *bar) {
                char *e = strchr(bar, '|');
                int n = 0;
                if(e) *e++ = 0;
                for(; *bar; bar++) {
                    if(*bar == ' ' || *bar == '\t') continue;
                    if(!strchr(allowed, *bar)) return fail(error, line, "\"%c\" cannot be a cell of \"%s\"", *bar, name);
                    if(st->used + 2 >= (int)sizeof(st->cells)) return fail(error, line, "the style is too long");
                    st->cells[st->used++] = *bar;
                    n++;
                }
                bar = e;
                if(n == 0) continue;
                bars++;
                if(n != st->grid) return fail(error, line, "bar %d of \"%s\" has %d cells, not %d", bars, name, n, st->grid);
            }
            st->cells[st->used++] = 0;
            if(bars * st->grid >= 200) return fail(error, line, "the pattern is too long");
            if(pat->bars && pat->bars != bars) return fail(error, line, "\"%s\" has %d bars where the rows above have %d", name, bars, pat->bars);
            pat->bars = bars;
            if(loud) pat->loud = out;
            else {
                if(pat->nrows == 10) return fail(error, line, "a pattern has 10 rows at most");
                pat->drum[pat->nrows] = drum;
                pat->row[pat->nrows++] = out;
            }
            continue;
        }
        w = word(&p);
        int sec = 0;
        while(sec < COUNT(sections) && strcmp(sections[sec], w)) sec++;
        if(!strcmp(w, "part")) {
            char *name = word(&p), *kind = word(&p), *o;
            if(st->nparts == MAXPARTS) return fail(error, line, "a style has %d parts at most", MAXPARTS);
            part = &st->part[st->nparts++];
            pat = NULL;
            int k = !kind ? -1 : !strcmp(kind, "drums") ? DRUMS : !strcmp(kind, "line") ? LINE : !strcmp(kind, "chords") ? CHORDS : -1;
            if(k < 0) return fail(error, line, "part needs a name and a kind: drums, line or chords");
            snprintf(part->name, sizeof(part->name), "%s", name);
            part->kind = k; part->voices = 4; part->volume = 80; part->program = 255; part->first = st->npat;
            while((o = word(&p)) != NULL) {
                if(!strcmp(o, "hold")) { part->hold = 1; continue; }
                if(!strcmp(o, "power")) { part->power = 1; continue; }
                if(!strcmp(o, "legato")) { part->hold = part->legato = 1; continue; }
                char *a = word(&p);
                if(a == NULL) return fail(error, line, "\"%s\" needs something after it", o);
                if(!strcmp(o, "play") || !strcmp(o, "kit")) {
                    char full[32];
                    snprintf(full, sizeof(full), "%s%s", *o == 'k' ? "kit-" : "", a);
                    for(int i = 0; i < COUNT(instruments); i++) if(!strcmp(instruments[i].name, full)) part->program = instruments[i].program;
                    if(part->program == 255) return fail(error, line, "no %s is called \"%s\"", *o == 'k' ? "kit" : "instrument", a);
                } else if(!strcmp(o, "range")) {
                    const char *q = a;
                    int lo = letter(&q), hi = -1;
                    if(lo >= 0 && *q >= '0' && *q <= '9') { lo += 12 * (*q++ - '0' + 1); if(*q == '-') { q++; hi = letter(&q); if(hi >= 0 && *q >= '0' && *q <= '9') hi += 12 * (*q - '0' + 1); else hi = -1; } }
                    if(lo < 0 || hi < 0) return fail(error, line, "\"%s\" is not a range such as E1-G2", a);
                    if(hi - lo < 12) return fail(error, line, "a range must be an octave or more");
                    part->low = lo; part->high = hi;
                } else if(!strcmp(o, "pan")) {
                    if(number(a, -100, 100, &v)) return fail(error, line, "pan is from -100 (left) to 100 (right)");
                    part->pan = v;
                } else {
                    static const struct { const char *name; uint8_t lo, hi, at; } opt[] = {
                        {"voices", 1, 6, 0}, {"volume", 0, 100, 1}, {"loose", 0, 30, 2}, {"vary", 0, 10, 3}, {"strum", 0, 60, 4}};
                    uint8_t *to[] = {&part->voices, &part->volume, &part->loose, &part->vary, &part->strum};
                    int i = 0;
                    while(i < COUNT(opt) && strcmp(opt[i].name, o)) i++;
                    if(i == COUNT(opt)) return fail(error, line, "part does not know \"%s\"", o);
                    if(number(a, opt[i].lo, opt[i].hi, &v)) return fail(error, line, "%s needs a number from %d to %d", o, opt[i].lo, opt[i].hi);
                    *to[opt[i].at] = v;
                }
            }
            if(part->program == 255) return fail(error, line, "the part needs %s", k == DRUMS ? "a kit" : "play and an instrument");
            if(k != DRUMS && part->high == 0) return fail(error, line, "the part needs a range, such as range E1-G2");
        } else if(sec < COUNT(sections)) {
            char *o;
            if(part == NULL) return fail(error, line, "a section with no part above it");
            if(st->npat == COUNT(st->pat)) return fail(error, line, "the style has too many patterns");
            pat = &st->pat[st->npat++];
            part->npat++;
            pat->section = sec; pat->weight = 1; pat->line = line;
            while((o = word(&p)) != NULL) {
                if(!strcmp(o, "simple")) pat->level = SIMPLE;
                else if(!strcmp(o, "normal")) pat->level = NORMAL;
                else if(!strcmp(o, "busy")) pat->level = BUSY;
                else if(!strcmp(o, "first")) pat->opens = 1;
                else if(!strcmp(o, "weight") || !strcmp(o, "every")) {
                    if(number(word(&p), 1, 16, &v)) return fail(error, line, "%s needs a number from 1 to 16", o);
                    if(*o == 'w') pat->weight = v; else pat->every = v;
                } else if(!strcmp(o, "chorus")) {
                    char *a = word(&p);
                    int n = a ? (int)strlen(a) : 0;
                    if(a && !strcmp(a, "last")) { pat->from = 255; continue; }
                    pat->to = 0;
                    if(n && a[n - 1] == '+') { a[n - 1] = 0; pat->to = 99; }
                    if(number(a, 1, 98, &v)) return fail(error, line, "chorus is written: chorus 2, chorus 2+ or chorus last");
                    pat->from = v;
                    if(pat->to == 0) pat->to = v;
                } else return fail(error, line, "a section does not know \"%s\"", o);
            }
        } else if(!strcmp(w, "style")) snprintf(st->name, sizeof(st->name), "%s", skip(p));
        else if(!strcmp(w, "meter")) {
            char *a = word(&p);
            if(!a || (strcmp(a, "4/4") && strcmp(a, "3/4"))) return fail(error, line, "meter is 4/4 or 3/4");
            st->beats = a[0] - '0';
        } else if(!strcmp(w, "tempo")) {
            if(sscanf(p, " %d-%d usual %d", &st->slowest, &st->fastest, &st->usual) != 3) return fail(error, line, "tempo is written: tempo 100-160 usual 128");
        } else if(!strcmp(w, "grid") || !strcmp(w, "swing") || !strcmp(w, "build")) {
            int lo = *w == 'g' ? 3 : *w == 's' ? 50 : 0, hi = *w == 'g' ? 48 : *w == 's' ? 75 : 50;
            if(number(word(&p), lo, hi, &v)) return fail(error, line, "%s needs a number from %d to %d", w, lo, hi);
            if(*w == 'g') st->grid = v; else if(*w == 's') st->swing = v; else st->build = v;
        } else return fail(error, line, "\"%s\" is not a word it knows", w);
    }
    for(int i = 0; i < st->nparts; i++) if(st->part[i].npat == 0) return fail(error, 0, "part %s has no patterns", st->part[i].name);
    for(int i = 0; i < st->npat; i++) {
        if(st->pat[i].bars == 0) return fail(error, st->pat[i].line, "a section with no rows");
        if(st->pat[i].section == S_FILL && st->pat[i].bars != 1) return fail(error, st->pat[i].line, "a fill is one bar");
    }
    if(st->nparts == 0) return fail(error, 0, "the style has no parts");
    if(st->grid % st->beats) return fail(error, 0, "grid %d does not divide into %d beats", st->grid, st->beats);
    return 0;
}

/* ---- the arranger ---- */
static uint32_t seed(const char *s, uint32_t h) { while(*s) h = (h ^ (uint8_t)*s++) * 16777619u; return h; }
static double rnd(uint32_t *s) {
    uint32_t x = *s;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *s = x;
    return (x >> 8) / 16777216.0;
}
static double gauss(uint32_t *s, double sd) {
    double t = 0;
    for(int i = 0; i < 6; i++) t += rnd(s);
    return sd * 1.4142135623730951 * (t - 3);
}

static void add(arranger *a, int section, int place, int change, int bar, int chorus) {
    if(a->nsteps == COUNT(a->step)) return;
    step_t *p = &a->step[a->nsteps++];
    p->section = section; p->place = place; p->change = change; p->bar = bar; p->chorus = chorus;
}

/* the bars after those there are: from bar k of chorus c on */
static void plan(arranger *a, int c, int k) {
    const song_t *s = a->song;
    const int lo = a->loop ? a->lo : 0, hi = a->loop && a->hi < s->nbars ? a->hi : s->nbars;
    if(hi > lo) for(; a->loop ? a->nsteps < COUNT(a->step) : c <= s->choruses; c++, k = lo) {
        int at = 0, sec = S_A;
        for(int b = 0; b < hi; b++) {
            if(s->bar[b].mark) sec = S_A + s->bar[b].mark - 'A';
            if(s->bar[b].mark || b == 0) at = 0;
            if(b >= k && b >= lo)
                add(a, sec, at, b + 1 == s->nbars || s->bar[b + 1].mark != 0, b, a->loop ? (c - 1) % s->choruses + 1 : c);
            at++;
        }
    }
    if(s->ending && !a->loop) add(a, S_ENDING, 0, 0, -1, s->choruses);
    a->total = a->nsteps * s->beats;
    memset(&a->home, 0, sizeof(a->home));
    a->home.what = CHORD; a->home.root = a->home.bass = s->key; a->home.kind = s->minor;
    int since = 0;
    for(int b = 0; b < a->total; b++) {                 /* the beat each beat's chord came in on */
        int bar = a->step[b / s->beats].bar;
        const cell *x = bar < 0 ? (b % s->beats ? NULL : &a->home) : bar < s->nbars ? &s->bar[bar].beat[b % s->beats] : NULL;
        if(x && x->what) since = b;
        a->begin[b] = since;
    }
}

void arr_order(arranger *a, int from) {
    const song_t *s = a->song;
    int intro = s->intro < s->nbars ? s->intro : s->nbars;
    a->nsteps = 0;
    if(from < 0 && !a->loop) for(int k = 0; k < intro; k++) add(a, S_INTRO, k, k == intro - 1, s->nbars - intro + k, 1);
    const int bar = from < 0 ? 0 : from % MAXBARS;
    plan(a, a->loop || from < 0 ? 1 : from / MAXBARS + 1, a->loop && bar < a->lo ? a->lo : bar);
}

void arr_replan(arranger *a, int keep) {
    const song_t *s = a->song;
    int c = 1, k = 0;
    if(keep > a->nsteps) keep = a->nsteps;
    if(keep < 1) { arr_order(a, -1); return; }
    const step_t last = a->step[keep - 1];
    if(last.section == S_ENDING) return;
    if(last.section != S_INTRO) { c = last.chorus; k = last.bar + 1; if(k >= (a->loop ? a->hi : s->nbars)) { c++; k = a->loop ? a->lo : 0; } }
    a->nsteps = keep;
    if(last.section == S_INTRO) for(int i = last.place + 1; i < s->intro && i < s->nbars; i++)
        add(a, S_INTRO, i, i == s->intro - 1, s->nbars - s->intro + i < 0 ? 0 : s->nbars - s->intro + i, 1);
    plan(a, c, k);
}

static const cell nothing;
static const cell *cell_at(const arranger *a, int since) {
    const song_t *s = a->song;
    int bar = a->step[since / s->beats].bar;
    if(bar < 0) return &a->home;
    if(bar >= s->nbars) return &nothing;                /* (a bar taken out while it plays) */
    const cell *c = &s->bar[bar].beat[since % s->beats];
    if(c->what == EMPTY && since == 0 && bar > 0) { c = song_at(s, bar * s->beats); if(!c) c = &nothing; }
    return c;
}

static const cell *chord_at(const arranger *a, int32_t tick, int ahead, int32_t *ends) {
    int b = tick / TPB + ahead;
    if(b > a->total - 1) b = a->total - 1;
    if(!ahead && b + 1 < a->total && a->begin[b + 1] == b + 1 && tick % TPB >= TPB / 2) {
        const cell *n = cell_at(a, b + 1);
        if(n->what == CHORD && n->early) b++;
    }
    int end = b + 1;
    while(end < a->total && a->begin[end] == a->begin[b]) end++;
    *ends = end * TPB;
    if(end < a->total) {
        const cell *n = cell_at(a, end);
        if(n->what == CHORD && n->early) *ends -= TPB / 2;
    }
    return cell_at(a, a->begin[b]);
}

double arr_swing(const style_t *st, int32_t tick) {
    int32_t b = tick / TPB, r = tick % TPB;
    double half = TPB / 2.0, s = st->swing / 100.0 * TPB;
    return (double)b * TPB + (r < half ? r * s / half : s + (r - half) * (TPB - s) / half);
}

static int choices(const arranger *a, const part_t *p, int section, const step_t *at, int level, const pattern_t **out) {
    int n = 0, last = a->song->choruses, m;
    for(int i = 0; i < p->npat; i++) {
        const pattern_t *q = &a->style->pat[p->first + i];
        int lv = q->level ? q->level : NORMAL;
        if(q->section != section || (q->opens && at->place) || (q->every && (at->place + 1) % q->every)) continue;
        if(lv != level && lv != NORMAL) continue;
        if(q->from && !(q->from == 255 ? at->chorus == last : q->from <= at->chorus && at->chorus <= q->to)) continue;
        out[n++] = q;
    }
#define PREFER(test) do { for(int i = m = 0; i < n; i++) if(test) m++; if(m) { for(int i = m = 0; i < n; i++) if(test) out[m++] = out[i]; n = m; } } while(0)
    if(level != NORMAL) PREFER(out[i]->level == level);
    PREFER(out[i]->opens);
    PREFER(out[i]->every);
    PREFER(out[i]->from);
#undef PREFER
    return n;
}

static void varied(const part_t *p, int drum, const char *cells, char *out, uint32_t *r, int grid) {
    double v = p->vary / 10.0;
    int len = (int)strlen(cells);
    for(int i = 0; i < len; i++) {
        char c = cells[i];
        double x = rnd(r);
        int first = i % grid == 0;
        out[i] = c;
        if(p->kind == DRUMS) {
            if(drum == 36 || drum == 37 || drum == 49 || drum == 75) continue;
            if(c == 'o' && x < 0.25 * v) out[i] = x < 0.1 * v ? '.' : 'x';
            else if(c == 'x' && x < 0.12 * v) out[i] = 'o';
            else if(c == '.' && x < 0.10 * v && (i == 0 || cells[i - 1] == '.')) out[i] = 'o';
        } else if(p->kind == CHORDS) {
            if((c == 'o' || c == 'x') && !first && x < 0.15 * v) out[i] = '.';
            else if(c == 'x' && x > 1 - 0.25 * v) out[i] = 'o';
            else if(c == '.' && x < 0.12 * v && (i + 1 == len || cells[i + 1] == '.' || cells[i + 1] == '-')) out[i] = 'o';
        } else {
            if(c == '5' && x < 0.3 * v) out[i] = 'e';
            else if(c == 'e' && x < 0.3 * v) out[i] = '5';
            else if(c == '1' && !first && x < 0.2 * v) out[i] = '8';
            else if(c == '-' && i % grid == grid - 1 && p->low < 45 && x < 0.4 * v) out[i] = '>';
        }
    }
    out[len] = 0;
}

static int voicing(const cell *ch, const part_t *p, const int *last, int nlast, int rootless, double drift, uint32_t *chance, int *out) {
    int tones[5], n = kinds[ch->kind].n, pcs[12], np = 0, best = 0;
    double least = 0, mid = (p->low + p->high) / 2.0 + drift;
    uint16_t set = 0;
    if(p->power) {                                      /* the root, the fifth and the octave, whatever the chord */
        int at = p->low + (ch->root + 120 - p->low) % 12, fifth = 0;
        for(int i = 0; i < n; i++) if(kinds[ch->kind].tone[i] == 7) fifth = 7;
        for(int i = 0; i < n && !fifth; i++) if(kinds[ch->kind].tone[i] == 6) fifth = 6;
        for(int i = 0; i < n && !fifth; i++) if(kinds[ch->kind].tone[i] == 8) fifth = 8;
        out[0] = at; n = 1;
        if(at + (fifth ? fifth : 7) <= p->high) out[n++] = at + (fifth ? fifth : 7);
        if(at + 12 <= p->high) out[n++] = at + 12;
        return n;
    }
    for(int i = 0; i < n; i++) tones[i] = kinds[ch->kind].tone[i];
    for(int pass = 0; pass < 2; pass++) {               /* too many: the root goes (the bass has it), then the fifth */
        int gone = pass ? 7 : 0;
        if(n <= p->voices || (pass == 0 && !rootless)) continue;
        for(int i = 0; i < n; i++) if(tones[i] == gone) { memmove(&tones[i], &tones[i + 1], (n - i - 1) * sizeof(int)); n--; break; }
    }
    if(n > p->voices) n = p->voices;
    for(int i = 0; i < n; i++) set |= 1 << ((ch->root + tones[i]) % 12);
    for(int i = 0; i < 12; i++) if(set >> i & 1) pcs[np++] = i;
    (void)pcs;
    int want = p->voices < 4 ? p->voices : 4;
    if(np > want) want = np;
    for(int low = p->low; low <= p->high; low++) {
        int v[8], m = 0, sum = 0;
        if(!(set >> (low % 12) & 1)) continue;
        for(int q = low; m < want; q++) if(set >> (q % 12) & 1) { v[m++] = q; sum += q; }
        if(v[m - 1] > p->high) break;
        double cost = 0.4 * fabs((double)sum / m - mid);
        if(nlast) {
            int far = 0;
            for(int i = 0; i < m; i++) {
                int d = 1000;
                for(int k = 0; k < nlast; k++) if(abs(v[i] - last[k]) < d) d = abs(v[i] - last[k]);
                far += d;
            }
            cost += (double)(far + abs(v[m - 1] - last[nlast - 1])) / m;
        }
        if(chance) cost += rnd(chance) * p->vary / 5;
        if(best == 0 || cost < least) { least = cost; best = m; memcpy(out, v, m * sizeof(int)); }
    }
    return best;
}

static int fold(int n, const part_t *p) {
    while(n < p->low) n += 12;
    while(n > p->high) n -= 12;
    return n;
}

static int degree(const cell *ch, int d) {
    static const int8_t third[] = {3, 4, 5, 2}, fifth[] = {7, 6, 8}, seventh[] = {10, 11, 9};
    const int8_t *t = d == 3 ? third : d == 5 ? fifth : d == 7 ? seventh : NULL;
    for(int i = 0; t && i < (d == 3 ? 4 : 3); i++) if(has(ch->kind, t[i])) return t[i];
    switch(d) {
    case 2: return 2;
    case 3: return 4;
    case 4: return 5;
    case 5: return 7;
    case 6: return has(ch->kind, 6) ? 8 : 9;
    case 7: return has(ch->kind, 3) ? 10 : 9;
    case 8: return 12;
    }
    return 0;
}

static double tick_ms(const arranger *a) { return (a->song->tempo ? a->song->tempo : a->style->usual) * (double)TPB / 60000.0; }

static void strike(arranger *a, int part, const group_t *g) {      /* a group's notes begun; the last one's end is given by now */
    const part_t *p = &a->style->part[part];
    hand_t *h = &a->hand[part];
    const double ms = tick_ms(a);
    h->pend = *g;
    h->npend = 1;
    h->t0 = arr_swing(a->style, g->t) + gauss(&h->hand, p->loose * 0.8) * ms;
    const double vel = g->vel + gauss(&h->hand, p->loose);
    const int iv = (int)(vel < 1 ? 1 : vel > 127 ? 127 : vel), up = g->t % (a->style->beats * TPB / 2) != 0;
    for(int j = 0; j < g->n; j++) {
        int held = -1;
        if(p->legato) for(int i = 0; i < h->nsound; i++) if(h->sound[i].note == g->note[j] && fabs(h->sound[i].end - h->t0) < TPB / 4) held = i;
        if(held >= 0) { h->sound[held].note = 255; h->on[j] = -1; continue; }
        h->late[j] = p->strum * ms * (up ? g->n - 1 - j : j) / (g->n > 1 ? g->n - 1 : 1);
        h->on[j] = (int32_t)(h->t0 + h->late[j]);
        if(h->on[j] < 0) h->on[j] = 0;
        a->on(part, h->on[j], g->note[j], iv);
    }
    for(int i = 0; i < h->nsound; i++) if(h->sound[i].note != 255) a->off(part, h->sound[i].end, h->sound[i].note);
    h->nsound = 0;
}

/* the group struck last ended: where the next one starts, or where its chord ends, or its own cells */
static void finish(arranger *a, int part, int32_t next) {
    const part_t *p = &a->style->part[part];
    const style_t *st = a->style;
    hand_t *h = &a->hand[part];
    const group_t *g = &h->pend;
    int32_t e;
    if(p->kind == DRUMS) e = g->t + st->beats * TPB / st->grid / 2;
    else {
        e = next < g->ends ? next : g->ends;
        if(!p->hold && g->end < e) e = g->end;
    }
    const double t0 = arr_swing(st, g->t), t1 = arr_swing(st, e), length = p->hold ? t1 - t0 : (t1 - t0) * 0.96;
    for(int j = 0; j < g->n; j++) {
        int32_t end;
        if(h->on[j] < 0) end = (int32_t)(h->t0 + length);
        else {
            int32_t len = (int32_t)(length - h->late[j]);
            end = h->on[j] + (len < 30 ? 30 : len);
        }
        if(p->legato) { h->sound[h->nsound].note = g->note[j]; h->sound[h->nsound++].end = end; }  /* (the next may hold it over) */
        else a->off(part, end, g->note[j]);
    }
    h->npend = 0;
}

/* a bar made: the ends that nothing after it can change are given now, so that a player who pauses lets go in time */
static void let_out(arranger *a, int part, int32_t line) {
    const part_t *p = &a->style->part[part];
    hand_t *h = &a->hand[part];
    if(h->npend && (p->kind == DRUMS || h->pend.ends <= line || (!p->hold && h->pend.end <= line))) finish(a, part, line);
    if(h->npend) return;
    int n = 0;
    for(int i = 0; i < h->nsound; i++) {
        if(h->sound[i].end < line - TPB / 2) a->off(part, h->sound[i].end, h->sound[i].note);
        else h->sound[n++] = h->sound[i];
    }
    h->nsound = n;
}

void arr_start(arranger *a) {
    for(int i = 0; i < a->style->nparts; i++) {
        hand_t *h = &a->hand[i];
        char take[12];
        memset(h, 0, sizeof(*h));
        snprintf(take, sizeof(take), "%d", a->song->take);
        h->rnd = seed(a->song->title, seed("/", seed(a->style->part[i].name, seed("/", seed(take, 2166136261u)))));
        h->hand = seed("/hand", seed(a->style->part[i].name, seed("/", seed(take, 2166136261u))));
        if(!h->rnd) h->rnd = 1;
        if(!h->hand) h->hand = 1;
    }
}

void arr_bar(arranger *a, int k) {
    const song_t *s = a->song;
    const style_t *st = a->style;
    const step_t *at = &a->step[k];
    const int beats = st->beats, grid = st->grid, cellt = beats * TPB / grid;
    int bass = 0;
    if(k >= a->nsteps) return;
    for(int i = 0; i < st->nparts; i++) if(st->part[i].kind == LINE && st->part[i].low < 45) bass = 1;
    for(int part = 0; part < st->nparts; part++) {
        const part_t *p = &st->part[part];
        hand_t *h = &a->hand[part];
        static group_t bar[10 * 48 + 8];
        int n = 0, nfill = 0, nhave = 0;
        const pattern_t *have[64];
        int level = a->level[part] ? a->level[part] : NORMAL;
        if(at->place % 4 == 0) h->drift = (rnd(&h->rnd) * 8 - 4 + 2 * (at->chorus - 1)) * p->vary / 10;
        if(at->change) nhave = nfill = choices(a, p, S_FILL, at, level, have);
        if(nfill || h->left <= 0 || at->place == 0) {
            if(!nfill) {
                nhave = choices(a, p, at->section, at, level, have);
                if(!nhave && at->section != S_A && at->section != S_ENDING) {
                    int any = 0;
                    for(int i = 0; i < p->npat; i++) if(st->pat[p->first + i].section == at->section) any = 1;
                    if(!any) nhave = choices(a, p, S_A, at, level, have);
                }
            }
            const pattern_t *old = h->pat;
            h->pat = NULL;
            if(nhave) {
                double w[64], sum = 0, x;
                int c;
                for(int i = 0; i < nhave; i++) { w[i] = have[i]->weight / (double)(have[i] == old && nhave > 1 ? 3 : 1); sum += w[i]; }
                x = rnd(&h->rnd) * sum;
                for(c = 0; c < nhave - 1; c++) { x -= w[c]; if(x < 0) break; }
                h->pat = have[c];
                for(int i = 0; i < h->pat->nrows; i++) varied(p, h->pat->drum[i], h->pat->row[i], h->row[i], &h->rnd, grid);
            }
            h->left = h->pat ? h->pat->bars : 1;
            h->off = 0;
        }
        h->left--;
        const int32_t start = (int32_t)k * beats * TPB;
        const double grow = s->choruses > 1 ? st->build / 100.0 * ((double)(at->chorus - 1) / (s->choruses - 1) - 0.5) : 0;
        for(int r = 0; h->pat && r < h->pat->nrows; r++) {
            const char *cells = h->row[r] + h->off * grid, *loud = h->pat->loud ? h->pat->loud + h->off * grid : NULL;
            const int len = (int)strlen(cells);
            for(int i = 0; i < grid;) {
                char c = cells[i];
                int first = i++;
                if(c == '.' || c == '-') continue;
                while(i < len && cells[i] == '-') i++;
                int32_t t = start + first * cellt, ends;
                const cell *ch;
                if(c == '>') { ch = chord_at(a, t, 1, &ends); ends = t + cellt; }
                else ch = chord_at(a, t, c == 'n', &ends);
                if(ch->what != CHORD || ch->accent) continue;
                double vel = c == 'o' ? 58 : c == 'X' ? 112 : 84;
                if(loud && loud[first] >= '1' && loud[first] <= '9') vel = 20 + 11 * (loud[first] - '0');
                vel *= 1 + grow;
                if(p->kind != DRUMS && first == 0) vel += 4;
                vel += p->vary * 0.8 * sin(3.141592653589793 * (at->place % 4 + (double)first / grid) / 4);
                group_t *g = &bar[n++];
                g->t = t; g->end = start + i * cellt; g->ends = ends; g->vel = vel;
                if(p->kind == DRUMS) { g->n = 1; g->note[0] = h->pat->drum[r]; continue; }
                if(p->kind == CHORDS) {
                    if(h->whose != ch || rnd(&h->rnd) < 0.035 * p->vary) {
                        int v[8], m = voicing(ch, p, h->last, h->nlast, bass, h->drift, &h->rnd, v);
                        memcpy(h->last, v, sizeof(h->last));
                        h->nlast = m > 6 ? 6 : m;
                        h->whose = ch;
                    }
                } else {
                    int note;
                    if(c == 'n' || c == '>') {
                        int goal = fold(p->low + (ch->bass - p->low % 12 + 12) % 12, p);
                        int up = (h->nlast && h->last[0] <= goal && goal - 1 >= p->low) || goal + 1 > p->high;
                        note = c == 'n' ? goal : up ? goal - 1 : goal + 1;
                    } else {
                        int letter = c >= 'a', d = letter ? c - 'a' + 1 : c - '0';
                        int base = p->low + (ch->root - p->low % 12 + 12) % 12, step = degree(ch, d);
                        if((d == 1 || d == 8) && ch->bass != ch->root) { base = p->low + (ch->bass - p->low % 12 + 12) % 12; step = d == 8 ? 12 : 0; }
                        note = fold(base + step - (letter ? 12 : 0), p);
                    }
                    h->last[0] = note;
                    h->nlast = 1;
                }
                g->n = h->nlast;
                for(int j = 0; j < h->nlast; j++) g->note[j] = h->last[j];
            }
        }
        for(int b = k * beats; h->pat && b < (k + 1) * beats; b++) {   /* a stop or a hold: one hit by the whole band */
            const cell *ch = cell_at(a, a->begin[b]);
            if(a->begin[b] != b || ch->what != CHORD || !ch->accent) continue;
            int end = b + 1;
            while(end < a->total && a->begin[end] == b) end++;
            group_t *g = &bar[n++];
            g->t = b * TPB;
            g->end = g->ends = ch->accent == RING ? end * TPB : b * TPB + TPB / 3;
            g->vel = 108;
            if(p->kind == DRUMS) { g->n = 2; g->note[0] = 36; g->note[1] = ch->accent == RING ? 49 : 38; continue; }
            if(p->kind == LINE) { h->last[0] = fold(p->low + (ch->bass - p->low % 12 + 12) % 12, p); h->nlast = 1; }
            else {
                int v[8], m = voicing(ch, p, h->last, h->nlast, bass, 0, NULL, v);
                memcpy(h->last, v, sizeof(h->last));
                h->nlast = m > 6 ? 6 : m;
                h->whose = ch;
            }
            g->n = h->nlast;
            for(int j = 0; j < h->nlast; j++) g->note[j] = h->last[j];
        }
        h->off++;
        if(nfill) h->left = 0;
        for(int i = 1; i < n; i++) {                    /* in order of time, those together as they came */
            group_t g = bar[i];
            int j = i;
            while(j > 0 && bar[j - 1].t > g.t) { bar[j] = bar[j - 1]; j--; }
            bar[j] = g;
        }
        for(int i = 0; i < n; i++) {
            if(h->npend) finish(a, part, bar[i].t);
            strike(a, part, &bar[i]);
        }
        let_out(a, part, (int32_t)(k + 1) * beats * TPB);
    }
}

void arr_end(arranger *a, int bars) {
    for(int part = 0; part < a->style->nparts; part++) {
        hand_t *h = &a->hand[part];
        if(h->npend) finish(a, part, (int32_t)bars * a->style->beats * TPB);
        for(int i = 0; i < h->nsound; i++) if(h->sound[i].note != 255) a->off(part, h->sound[i].end, h->sound[i].note);
        h->nsound = 0;
    }
}

/* ---- harmony for the screen ---- */
static void make(cell *c, int root, int kind) {
    memset(c, 0, sizeof(*c));
    c->what = CHORD; c->root = c->bass = root % 12; c->kind = kind;
}
void key_chord(int key, int minor, int degree, cell *c) {
    static const uint8_t at[2][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}}, kind[2][7] = {{0, 1, 1, 0, 0, 1, 18}, {1, 18, 0, 1, 1, 0, 0}};
    make(c, key + at[minor][degree], kind[minor][degree]);
}
void near_chord(int key, int minor, int i, cell *c) {
    static const uint8_t at[2][7] = {{2, 4, 9, 5, 10, 3, 8}, {7, 5, 0, 2, 10, 1, 8}}, kind[2][7] = {{2, 2, 2, 1, 0, 0, 0}, {2, 0, 2, 2, 2, 0, 2}};
    make(c, key + at[minor][i], kind[minor][i]);
}
int likely(int key, int minor, const cell *last, cell out[3]) {
    /* for each step above the key: three chords, each the step above the key and whether it is minor (16) or a 7 (32) */
    static const uint8_t major[12][3] = {{5, 7, 9 | 16}, {0, 7 | 32, 5}, {7 | 32, 5, 9 | 16}, {5, 8, 7}, {9 | 16, 5, 2 | 16}, {7 | 32, 0, 2 | 16},
        {7, 0, 5}, {0, 9 | 16, 5}, {10, 7 | 32, 5 | 16}, {2 | 16, 5, 7 | 32}, {0, 5, 7}, {0, 4 | 16, 9 | 16}};
    static const uint8_t small[12][3] = {{5 | 16, 7 | 32, 8}, {7 | 32, 0 | 16, 5 | 16}, {7 | 32, 0 | 16, 10}, {8, 10, 5 | 16}, {0 | 16, 7 | 32, 5 | 16},
        {7 | 32, 0 | 16, 10}, {7 | 32, 0 | 16, 5 | 16}, {0 | 16, 8, 5 | 16}, {10, 7 | 32, 5 | 16}, {7 | 32, 0 | 16, 5 | 16}, {3, 0 | 16, 8}, {0 | 16, 3, 7 | 32}};
    if(last == NULL || last->what != CHORD) { make(&out[0], key, minor); return 1; }
    const uint8_t *t = (minor ? small : major)[(last->root - key + 12) % 12];
    for(int i = 0; i < 3; i++) make(&out[i], key + (t[i] & 15), t[i] & 16 ? 1 : t[i] & 32 ? 2 : 0);
    return 3;
}
void chord_notes(const cell *c, int low, int high, int *note, int *n) {
    part_t p;
    memset(&p, 0, sizeof(p));
    p.low = low; p.high = high; p.voices = 4;
    *n = voicing(c, &p, NULL, 0, 0, 0, NULL, note);
}

/* ---- chords for a tune ---- */
static double weigh(const song_t *s, int from, int to, double w[12]) {   /* how long each of the 12 notes sounds there */
    double all = 0;
    memset(w, 0, 12 * sizeof(double));
    for(int i = 0; i < s->nnotes; i++) {
        const note_t *x = &s->note[i];
        int a = x->at > from ? x->at : from, b = x->at + x->len < to ? x->at + x->len : to;
        if(b <= a) continue;
        double t = (double)(b - a) / UNITS;
        if(x->at == from) t *= 1.6; else if(x->at % UNITS == 0) t *= 1.15;    /* (what starts with the chord says most) */
        if(x->len <= UNITS / 4) t *= 0.6;
        w[x->pitch % 12] += t;
        all += t;
    }
    return all;
}

void tune_key(const song_t *s, int key[2], int minor[2]) {
    /* Krumhansl and Kessler's profiles: how much each step of a key is heard to belong */
    static const double of[2][12] = {{6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88}, {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17}};
    double w[12], best[2] = {-9, -9}, mean = 0, size = 0;
    int last = s->nnotes ? s->note[s->nnotes - 1].pitch % 12 : 0;
    weigh(s, 0, tune_end(s), w);
    for(int i = 0; i < 12; i++) mean += w[i] / 12;
    for(int i = 0; i < 12; i++) size += (w[i] - mean) * (w[i] - mean);
    key[0] = key[1] = minor[0] = minor[1] = 0;
    for(int k = 0; k < 24; k++) {
        double m = 0, c = 0, d = 0;
        for(int i = 0; i < 12; i++) m += of[k / 12][i] / 12;
        for(int i = 0; i < 12; i++) { c += (w[(k + i) % 12] - mean) * (of[k / 12][i] - m); d += (of[k / 12][i] - m) * (of[k / 12][i] - m); }
        c = size > 0 ? c / sqrt(size * d) : 0;
        if(k % 12 == last) c += 0.12;                   /* (a tune mostly ends at home) */
        int at = c > best[0] ? 0 : c > best[1] ? 1 : 2;
        if(at == 0) { best[1] = best[0]; key[1] = key[0]; minor[1] = minor[0]; }
        if(at < 2) { best[at] = c; key[at] = k % 12; minor[at] = k / 12; }
    }
}

#define CANDS 14
static double follows(int key, int minor, const cell *a, const cell *b, int barline) {   /* how naturally b comes after a */
    cell next[3];
    if(a->root == b->root && kind_minor(a->kind) == kind_minor(b->kind)) return barline ? 0.1 : 0.9;   /* (it stays through a bar) */
    int n = likely(key, minor, a, next);
    for(int i = 0; i < n; i++) if(next[i].root == b->root && kind_minor(next[i].kind) == kind_minor(b->kind)) return (barline ? 0.8 : 0.1) - 0.12 * i;
    return (a->root + 5) % 12 == b->root ? (barline ? 0.6 : 0.0) : barline ? 0.0 : -0.5;   /* (a fourth up is always good) */
}

void find_chords(song_t *s, int lo, int hi, int all) {
    /* the best way through: for each half bar, how well each chord holds the tune there, and how well it follows the last */
    static double best[MAXBARS * 2][CANDS];
    static int8_t from[MAXBARS * 2][CANDS];
    cell c[CANDS];
    const int half = s->beats * UNITS / 2, n = (hi - lo) * 2;
    if(n <= 0) return;
    for(int i = 0; i < CANDS; i++) {
        if(i < 7) key_chord(s->key, s->minor, i, &c[i]); else near_chord(s->key, s->minor, i - 7, &c[i]);
        if(i < 7 && (c[i].root - s->key + 12) % 12 == 7) c[i].kind = 2;       /* (the fifth as a 7th chord, major in a minor key) */
    }
    for(int t = 0; t < n; t++) {
        double w[12], here = weigh(s, (lo * 2 + t) * half, (lo * 2 + t + 1) * half, w);
        for(int i = 0; i < CANDS; i++) {
            double fit = i >= 7 ? -0.55 : i == 6 || (i == 1 && s->minor) ? -0.4 : i == 2 && !s->minor ? -0.2 : i == 0 ? 0.35 : i == 3 || i == 4 ? 0.12 : 0;   /* (plain chords first) */
            for(int k = 0; k < 12; k++) if(w[k] > 0) {
                int step = (k - c[i].root + 12) % 12, in = 0, above = 0;
                for(int j = 0; j < kinds[c[i].kind].n; j++) {
                    int tone = kinds[c[i].kind].tone[j] % 12;
                    if(tone == step) in = 1;
                    if((tone + 1) % 12 == step) above = 1;                    /* (a semitone over a chord note grates) */
                }
                fit += w[k] * (in ? (step == 10 ? 0.6 : 1.0) : above ? -1.2 : -0.45);
            }
            if(t == 0 && lo == 0 && i == 0) fit += 0.5;
            if(t >= n - 2 && hi * s->beats * UNITS >= tune_end(s)) fit += i == 0 ? 1.6 : 0;   /* (home at the end) */
            best[t][i] = fit;
            if(t) {
                double most = -1e9;
                for(int j = 0; j < CANDS; j++) {
                    if(s->beats == 3 && t % 2 && j != i) continue;        /* (in 3/4 a chord lasts the bar) */
                    double v = best[t - 1][j] + follows(s->key, s->minor, &c[j], &c[i], t % 2 == 0);
                    if(v > most) { most = v; from[t][i] = j; }
                }
                best[t][i] += most;
            }
            (void)here;
        }
    }
    int at = 0;
    for(int i = 1; i < CANDS; i++) if(best[n - 1][i] > best[n - 1][at]) at = i;
    static int8_t way[MAXBARS * 2];
    for(int t = n - 1; t >= 0; t--) { way[t] = at; at = t ? from[t][at] : 0; }
    for(int b = lo; b < hi && b < s->nbars; b++) {
        int empty = 1, x = way[(b - lo) * 2], y = way[(b - lo) * 2 + 1];
        for(int k = 0; k < s->beats; k++) if(s->bar[b].beat[k].what) empty = 0;
        if(!empty && !all) continue;
        memset(s->bar[b].beat, 0, sizeof(s->bar[b].beat));
        s->bar[b].beat[0] = c[x];
        if(y != x) s->bar[b].beat[s->beats / 2] = c[y];
    }
}
