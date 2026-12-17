/* export.h: a song made into a file: MIDI (the band's notes), WAV (its sound) or MOD (both: mod.c). MIT License, as cmm2img.h. */
#ifndef EXPORT_H
#define EXPORT_H
#include "music.h"

/* the whole song as a Standard MIDI File, a track for each player and one for the tune. level and volume are the players'
   (volume 0: left out, as is the tune at tune 0). 0, or -1 with the reason in error (80 bytes) */
int export_midi(const char *path, const song_t *s, const style_t *st, const uint8_t *level, const uint8_t *volume, int tune, char *error);

/* the notes a player has in the whole song, in order (p st->nparts: the tune): how many, or -1 there is no memory. They are
   there until the next call, or notes_done. a is for the working out */
typedef struct { int32_t t, n; uint8_t note, vel; uint16_t order; } sounded;    /* when, and its length, in ticks */
int  notes_of(arranger *a, const song_t *s, const style_t *st, const uint8_t *level, int p, const sounded **out);
void notes_done(void);

/* a MOD file for PLAY MODFILE: its sounds first, one after another, then its patterns. small: 16 channels and shorter sounds,
   not 32. round: no ending, and from its last bar back to the first after the intro */
int  export_mod_start(const char *path, const song_t *s, const style_t *st, const uint8_t *level, const uint8_t *volume, int tune, int small, int round, char *error);
int  export_mod(char *error);                           /* as export_wav */
void export_mod_stop(void);
int  export_mod_done(void);                             /* 0 to 100 */

/* a WAV file as the band makes it, a piece at each call, so that the screen stays alive */
int  export_wav_start(const char *path, const song_t *s, char *error);      /* 0, or -1 */
int  export_wav(char *error);                           /* 1 there is more, 0 finished, -1 it failed (the file is gone) */
void export_wav_stop(void);                             /* given up: the file goes */
uint32_t export_wav_ms(void);                           /* how much of it is made */
#endif
