/* music.h: The Maximite Orchestra's songs, styles and arranger, in plain C: the same on the CMM2 and on a PC.
   The style language is docs/Orchestra_Styles.md; host/arrange.py is the model the arranger's notes are checked against.
   MIT License, as cmm2img.h. */
#ifndef MUSIC_H
#define MUSIC_H
#include <stdint.h>

#define TPB      480                                    /* ticks a beat */
#define MAXBARS  200
#define BEATS    4                                      /* the most beats in a bar */
#define MAXPARTS 12
#define MAXKINDS 32

/* ---- chords ---- */
enum { EMPTY, CHORD, REST };                            /* a beat: the chord before goes on; a chord; silence */
enum { PLAIN, STOP, RING };                             /* its accent: none; one hit; held by the whole band */
typedef struct { uint8_t what, root, kind, bass, early, accent; } cell;   /* bass: 0-11, the root's number if it is the root */

typedef struct { const char *name; uint8_t n; int8_t tone[5]; } kind_t;
extern const kind_t kinds[];                            /* in arrange.py's order: 0 is a major chord */
extern const int nkinds;
int  kind_find(const char *name);                       /* by any of its names; -1 if there is none */
int  kind_minor(int kind);                              /* 1 if its third is minor */
int  chord_read(const char *text, cell *c);             /* "<F#m7/C#!": 0, or -1 */
char *chord_write(const cell *c, int flats, char *out); /* out: 16 bytes */
char *note_name(int pitch, int flats, char *out);       /* "Bb" or "A#" */

/* ---- songs ---- */
#define UNITS    24                                     /* a beat, for the tune: a 16th is 6, a triplet's eighth 8 */
#define MAXNOTES 800
typedef struct { uint16_t at, len; uint8_t pitch, vel; } note_t;   /* at: units from the start of the song */
typedef struct { char who[16]; int8_t volume; uint8_t level, off, program; } mix_t;   /* volume -1, level 0, program 255: the style's */
typedef struct { cell beat[BEATS]; char mark; } bar_t;  /* mark: 'A' to 'D' where a part starts, or 0 */
typedef struct {
    char    title[32], style[24];
    int     key, minor, tempo, choruses, intro, ending, take, beats, nbars;
    bar_t   bar[MAXBARS];
    int     melody, loudness;                           /* the program that plays the tune, and its volume, 0-100 */
    int     nmix;
    mix_t   mix[16];                                    /* what the song changes of its style's players, by their names */
    int     nnotes;
    note_t  note[MAXNOTES];                             /* the tune: one note at a time, in order */
} song_t;
void song_new(song_t *s);
int  song_read(song_t *s, char *text, char *error);     /* text is cut up; 0, or -1 with the mistake in error (100 bytes) */
int  song_write(const song_t *s, char *out, int size);  /* the characters written */
mix_t *song_mix(song_t *s, const char *who, int make);  /* a player's settings; made if there are none and make is 1; or NULL */
int  song_flats(const song_t *s);                       /* 1 if the key is written with flats */
const cell *song_at(const song_t *s, int beat);         /* the chord sounding on a beat counted from the start, or NULL */
void song_put(song_t *s, int beat, int beats, const cell *c);   /* a chord put there for so many beats: what it covers goes,
                                                           what was sounding goes on after it; the song grows if need be */

/* the tune. A note put in takes the place of what starts in its time, and cuts short what was sounding */
int  tune_put(song_t *s, int at, int len, int pitch, int vel);   /* its number, or -1 no room; the song grows to hold it */
void tune_clear(song_t *s, int from, int to);           /* silence there */
int  tune_at(const song_t *s, int at);                  /* the note sounding then, or -1 */
void tune_shift(song_t *s, int from, int by);           /* every note from there on later (earlier: cleared first) */
int  tune_end(const song_t *s);
int  pitch_read(const char *text);                      /* "F#5": 78; -1 */
char *pitch_write(int pitch, int flats, char *out);
void tune_key(const song_t *s, int key[2], int minor[2]);   /* the two keys it sounds most like, the best first */
void find_chords(song_t *s, int lo, int hi, int all);   /* chords for the tune in bars lo to hi - 1; all 0: only where a bar
                                                           has none */

/* ---- styles ---- */
enum { DRUMS, LINE, CHORDS };
enum { S_INTRO, S_A, S_B, S_C, S_D, S_FILL, S_ENDING };
enum { SIMPLE = 1, NORMAL, BUSY };
typedef struct {
    uint8_t section, weight, level, every, from, to;    /* level, every, from 0: none named; from 255: the last chorus */
    uint8_t opens;                                      /* only as a section's first bar */
    uint8_t bars, nrows;
    uint8_t drum[10];
    char   *row[10], *loud;
    int     line;
} pattern_t;
typedef struct {
    char    name[16];
    uint8_t kind, program, low, high, voices, volume, loose, vary, strum, hold, legato, power;
    int8_t  pan;
    int     first, npat;                                /* its patterns in the style's */
} part_t;
typedef struct {
    char      name[32];
    int       beats, slowest, fastest, usual, grid, swing, build, nparts, npat;
    part_t    part[MAXPARTS];
    pattern_t pat[160];
    char      cells[24000];                             /* the rows */
    int       used;
} style_t;
int  style_read(style_t *st, char *text, char *error);
const char *program_name(int program);                  /* "nylon-guitar", "kit-brush" (128 up: the kits) */
int  programs(int i);                                   /* the i-th program there is, or -1 */

/* ---- the arranger: bar by bar, so that it can follow the changes to a song while it plays ---- */
typedef struct { uint8_t section, change; uint16_t place, chorus; int16_t bar; } step_t;   /* bar -1: the key's chord */
typedef struct { int32_t t, end, ends; double vel; uint8_t n, note[6]; } group_t;
typedef struct {
    uint32_t rnd, hand;
    const pattern_t *pat;
    char     row[10][200];
    int      left, off, nlast, last[6], npend, nsound;
    double   drift;
    const cell *whose;
    group_t  pend;                                      /* the last group struck, if npend: its end is not known yet */
    double   t0, late[6];                               /* when, and each note's delay (a strum), in ticks */
    int32_t  on[6];                                     /* when each was struck, or -1: held over from the group before */
    struct { uint8_t note; int32_t end; } sound[12];    /* the notes held over (legato), or sounding */
} hand_t;
typedef struct {
    const song_t  *song;
    const style_t *style;
    uint8_t  level[MAXPARTS];                           /* SIMPLE, NORMAL or BUSY, each player's */
    step_t   step[MAXBARS * 9 + 16];
    int      nsteps, total;                             /* bars, and beats */
    int      loop, lo, hi;                              /* loop: bars lo to hi - 1 go round, with no intro or ending */
    uint16_t begin[(MAXBARS * 9 + 16) * BEATS];         /* for each beat, the beat its chord came in on */
    cell     home;                                      /* the key's chord, for the ending */
    hand_t   hand[MAXPARTS];
    void   (*on)(int part, int32_t tick, int note, int vel);
    void   (*off)(int part, int32_t tick, int note);
} arranger;
void arr_order(arranger *a, int from);                  /* the bars to play worked out: the whole song (-1), or from a bar, with
                                                           MAXBARS added for each time through before it */
void arr_replan(arranger *a, int keep);                 /* the song has changed: all but the first keep bars worked out again */
void arr_start(arranger *a);                            /* the players at the start: song, style, level, on and off set */
void arr_bar(arranger *a, int k);                       /* bar k's notes, after bar k - 1's. The ends of those still sounding as
                                                           it ends are given with the next bar's */
void arr_end(arranger *a, int bars);                    /* and the last ones, so many bars having been made: at the end, or
                                                           before another style takes over */
double arr_swing(const style_t *st, int32_t tick);      /* where the style's swing puts a tick */

/* ---- harmony for the screen ---- */
void key_chord(int key, int minor, int degree, cell *c);    /* the key's seven chords, degree 0-6 */
void near_chord(int key, int minor, int i, cell *c);        /* seven others that fit it */
int  likely(int key, int minor, const cell *last, cell out[3]);   /* what often follows a chord: how many */
void chord_notes(const cell *c, int low, int high, int *note, int *n);   /* a chord to hear, within a range */
#endif
