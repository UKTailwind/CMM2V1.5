/* export.h: a song made into a file: MIDI (the band's notes) or WAV (its sound). MIT License, as cmm2img.h. */
#ifndef EXPORT_H
#define EXPORT_H
#include "music.h"

/* the whole song as a Standard MIDI File, a track for each player and one for the tune. level and volume are the players'
   (volume 0: left out, as is the tune at tune 0). 0, or -1 with the reason in error (80 bytes) */
int export_midi(const char *path, const song_t *s, const style_t *st, const uint8_t *level, const uint8_t *volume, int tune, char *error);

/* a WAV file as the band makes it, a piece at each call, so that the screen stays alive */
int  export_wav_start(const char *path, const song_t *s, char *error);      /* 0, or -1 */
int  export_wav(char *error);                           /* 1 there is more, 0 finished, -1 it failed (the file is gone) */
void export_wav_stop(void);                             /* given up: the file goes */
uint32_t export_wav_ms(void);                           /* how much of it is made */
#endif
