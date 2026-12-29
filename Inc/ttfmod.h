/* ttfmod.h: the TrueType module's functions (apps/ttf/ttf_mod.c, FreeType), as the firmware's LOAD FONT, TEXT, FONT and PRINT
   call them (Src/TTF.c). MIT License, as cmm2img.h, so that the module, whatever its licence, can include it.

   The module is a CMM2IMG_KIND_MODULE image, A:/ttf/ttf.mod, loaded by the first LOAD FONT of a TrueType file and kept while
   there is such a font. The firmware calls each function through LoaderModFnIn (Loader.c), on the module's own stack (FreeType's
   rasteriser alone has a 16 KB buffer): so each takes at most four words of arguments. They throw no error and call nothing of
   the firmware's but the C library's own services.

   There is nothing of the CMM2 here but the module's head: a page is its address and its pixels' form, a colour is as the page
   stores it. */
#ifndef TTFMOD_H
#define TTFMOD_H
#include <stdint.h>
#include "cmm2img.h"

#define TTFMOD_VERSION   1
#define TTFMOD_FONTS     17                    /* fonts are 1 to 16 */
#define TTFMOD_MINPX     6                     /* a font's size, its lines' height in pixels */
#define TTFMOD_MAXPX     250

enum { TTFMOD_LEFT, TTFMOD_CENTRE, TTFMOD_RIGHT };          /* h: MMBasic's JUSTIFY_ values */
enum { TTFMOD_TOP, TTFMOD_MIDDLE, TTFMOD_BOTTOM };          /* v */
enum { TTFMOD_ACROSS, TTFMOD_STACKED, TTFMOD_OVER, TTFMOD_UP, TTFMOD_DOWN };   /* turn: its ORIENT_ values */

typedef struct {
    const uint8_t *s;                          /* the text: UTF-8 if all of it is, else Windows-1252 */
    int32_t  n;                                /* its bytes, 255 at most */
    int32_t  font, px;
    int32_t  x, y;                             /* where, y down the page; draw leaves where a text after it goes */
    uint8_t  h, v, turn;
    uint8_t  fill;                             /* 1: the text's box in bc first; 0: only the letters, blended into the page */
    uint8_t  depth;                            /* bits a pixel: 1, 4, 8 (RGB332), 12 (ARGB4444), 16 (RGB565), 32 (xRGB8888) */
    uint8_t  twice;                            /* 1: each of the page's rows is stored twice, pitch being the two */
    uint32_t fc, bc;                           /* the colours as the page stores them */
    uint32_t before;                           /* the character this text goes on from (PRINT), or 0: the two are kerned, and what
                                                  that letter puts past its end is drawn again over this one's background */
    uint8_t *page;
    int32_t  width, height, pitch;             /* in pixels, and a row's bytes */
    int32_t  room;                             /* measure: how many of the text's bytes fit in this many pixels */
    int32_t  w, fit;                           /* what was worked out: the width, and those bytes */
    uint32_t last;                             /* and the text's last character */
} ttfmod_text;

#define TTFMOD_BAD       -1                    /* not a font FreeType can use */
#define TTFMOD_MEMORY    -2                    /* no room for it in the module's heap */

typedef struct {
    cmm2mod_head head;                         /* CMM2MOD_MAGIC, TTFMOD_VERSION, forget */
    int  (*open)(int font, const uint8_t *data, uint32_t size, int smooth);   /* the file's bytes, which stay where they are */
    void (*close)(int font);
    int  (*measure)(ttfmod_text *t);           /* w, fit and last */
    int  (*draw)(ttfmod_text *t);              /* w, last, x and y */
} ttfmod;

#endif
