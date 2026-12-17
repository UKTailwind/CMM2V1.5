/* band.h: the band playing live: a style's instruments loaded in the background, the arranger kept two bars ahead of the
   music, and its notes given to the mixer at their samples. MIT License, as cmm2img.h. */
#ifndef BAND_H
#define BAND_H
#include "music.h"

void band_init(int rate, int voices, const char *folder);   /* folder: where inst/ is, with its last / */
const char *band_inst(void);                            /* "inst", or "inst_g1" on a G1 that has that folder: its smaller instruments */
void band_fill(int16_t *buf, uint32_t frames);          /* the sound stream's, in its interrupt */
void band_style(const style_t *st);                     /* the style to play: at once, or while the music plays at the first bar
                                                           after its instruments are loaded. st stays as it is while it is used */
int  band_waiting(void);                                /* 1 while a style is still to come in */
int  band_came(void);                                   /* the bar of what is played, from 1, that the last one came in at */
int  band_uses(const style_t *st);                      /* 1 if it is the one playing or the one to come */
void band_refit(void);                                  /* a player of the style has been given another instrument */
int  band_loading(int *of);                             /* the instruments still to come, and of how many; 0 all there */
const char *band_error(void);                           /* an instrument that could not be loaded, or NULL; said once */
void band_tick(void);                                   /* called often: a piece of an instrument read, the next bar made */

void band_play(const song_t *s, int from, int loop, int lo, int hi, int countin);   /* from a bar, or -1 the whole song */
void band_record(const song_t *s, int from);            /* bars from there to the end, once, the tune silent, a beat ticked where
                                                           there is no chord, always counted in */
void band_stop(void);
int  band_playing(void);
int  band_where(step_t *at, int *beat);                 /* the bar and beat being heard: 0 if none (the count-in, or stopped) */
void band_changed(void);                                /* the song has been edited: what is not yet made follows it */
int  band_heard(double *units);                         /* the bar being heard, and where in it (UNITS a beat); -1 none;
                                                           -2 the count-in, units from the start, below 0 */
void band_hear(const cell *c);                          /* a chord, now */
void band_tune(int program, int volume, int silent);    /* who plays the tune; loaded if need be */
void band_key(int note, int down);                      /* a key of the piano on the screen, in the tune's sound */
void band_mix(int part, int volume, int level);         /* a player's volume (0-100; 0 silent) and level (SIMPLE...) */
void band_master(int volume);                           /* 0-100 */

/* the song into a file instead of the speaker, which is silent meanwhile (export.c) */
int  band_export(const song_t *s);                      /* 0, or -1: an instrument is still loading, or there is nothing to play */
int  band_export_piece(int16_t *buf, int frames);       /* the next ones (a multiple of 64): fewer than asked at the end */
void band_export_end(void);

/* the instruments one note at a time, dry, for a MOD file's sounds (mod.c) */
int  band_tones(int on);                                /* 1 begins (-1: an instrument is still loading), 0 ends */
void band_tone(int part, int note, int vel);            /* a note of a player's (-1: the tune's), what sounded before gone */
void band_tone_more(int16_t *buf, int frames);          /* its sound (a multiple of 64) */
#endif
