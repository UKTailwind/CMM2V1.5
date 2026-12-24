/* Gif.h: LOAD GIF (Src/Gif.c), and what the GIF decoder needs of the firmware (Middlewares/Third_Party/libnsgif: this
   header is the first include of its files, by CMakeLists.txt, with GIF_DECODER defined). */
#ifndef GIF_H
#define GIF_H
#include <stdlib.h>                             // (first: its prototypes must not meet the macros below)
#include <string.h>
#include <stdint.h>

extern volatile char GifOn;                     // an animation is playing: GifTick is called when GifTimer has run out
void LoadGIF(char *p);                          // LOAD GIF [file$ [, x [, y]]]
void GifTick(void);                             // the animation's next frame, from CheckSDCard
void GifClose(void);                            // no animation, and its memory free (nothing if there is none)

// the decoder's memory, in MMBasic's heap: NULL if there is no room (GetMemory would leave by its error)
void *GifAlloc(size_t n);                       // (zeroed)
void *GifRealloc(void *p, size_t n);
void GifFree(void *p);
// a whole picture copied or filled, n pixels, with the routine checks (sound) as it goes
void GifCopy(uint32_t *d, const uint32_t *s, size_t n);
void GifFill(uint32_t *d, uint32_t colour, size_t n);

#ifdef GIF_DECODER
void routinechecks(int all);
#undef malloc
#undef calloc
#undef realloc
#undef free
#define malloc(n) GifAlloc(n)
#define calloc(n, s) GifAlloc((n) * (s))
#define realloc(p, n) GifRealloc(p, n)
#define free(p) GifFree(p)
#endif
#endif
