/* unlzma.h: Src/net/unlzma.c */
#ifndef UNLZMA_H
#define UNLZMA_H
#include <stdint.h>
#define UNLZMA_PROBS_FIXED 1847                 // (unlzma.c's LITERAL)
#define UNLZMA_PROBS(lc, lp) (UNLZMA_PROBS_FIXED + (0x300u << ((lc) + (lp))))   // uint16_ts, the decoder's workspace
// 0, or -1 if in (n bytes) is not size bytes' worth of raw LZMA data
int unlzma(uint8_t *out, uint32_t size, const uint8_t *in, uint32_t n, int lc, int lp, int pb, uint16_t *probs);
void unthumb(uint8_t *b, uint32_t size);
#endif
