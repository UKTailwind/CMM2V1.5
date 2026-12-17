/* mix.h: bustest.c's sample mixer. MIT License, as cmm2img.h. */
#include <stdint.h>
#define FRAMES   1024
#define BLOCK    64                                                 /* frames mixed at a time, so the sums stay cached */
#define MAXVOICE 64

typedef struct {
    const int16_t *data;
    uint32_t pos, frac, step, end;                                  /* step: 16.16, pos whole samples */
    int32_t left, right;                                            /* 0-32767 */
} voice_t;

extern voice_t vo[MAXVOICE];
void voice_add(voice_t *x, int32_t *s, uint32_t n);
void mix(int16_t *o, int nvoices);                                            /* FRAMES frames, stereo */
extern voice_t fast_vo[MAXVOICE];                                   /* mixfast.c's */
void fast_mix(int16_t *o, int nvoices);
extern int fast_here;
