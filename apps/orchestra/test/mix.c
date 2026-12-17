/* mix.c: bustest.c's sample mixer, in a file of its own so that build.py can put it in the processor's fast memories
   (mixfast.c). MIT License, as cmm2img.h. */
#include <string.h>
#include "mix.h"

voice_t vo[MAXVOICE];
static int32_t sum[BLOCK * 2];

void voice_add(voice_t *x, int32_t *s, uint32_t n) {
    const int16_t *d = x->data;
    uint32_t pos = x->pos, frac = x->frac;
    const uint32_t step = x->step;
    const int32_t l = x->left, r = x->right;
    while(n--) {
        int32_t a = d[pos], b = d[pos + 1];
        a += ((b - a) * (int32_t)(frac >> 1)) >> 15;
        *s++ += (a * l) >> 15;
        *s++ += (a * r) >> 15;
        frac += step;
        pos += frac >> 16;
        frac &= 0xFFFF;
    }
    if(pos >= x->end) pos -= x->end - 1024;                         /* (a loop near the start: the whole sample is read) */
    x->pos = pos;
    x->frac = frac;
}

void mix(int16_t *o, int nvoices) {
    for(int k = 0; k < FRAMES / BLOCK; k++) {
        memset(sum, 0, sizeof(sum));
        for(int i = 0; i < nvoices; i++) voice_add(&vo[i], sum, BLOCK);
        for(int i = 0; i < BLOCK * 2; i++) {
            int32_t t = sum[i] >> 2;
            *o++ = t > 32767 ? 32767 : t < -32768 ? -32768 : t;
        }
    }
}
