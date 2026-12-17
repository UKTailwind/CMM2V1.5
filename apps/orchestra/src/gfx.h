/* gfx.h: drawing in the program's own copy of the screen, 8 bits a pixel, its colours made as they are asked for.
   MIT License, as cmm2img.h. */
#ifndef GFX_H
#define GFX_H
#include <stdint.h>

typedef struct { uint8_t width, left; int8_t top; uint8_t w, h; uint32_t at; } glyph_t;   /* 4 bits a pixel from at */
typedef struct { uint8_t height, up; const glyph_t *glyph; const uint8_t *bits; } font_t;  /* characters 32 up */
extern const font_t font_small, font_mid, font_big;     /* fontdata.c, made by tools/mkfont.py */
/* characters of its own beside ASCII's */
#define FLAT   "\x80"
#define SHARP  "\x81"
#define GO     "\x82"
#define LEFT   "\x83"
#define RIGHT  "\x84"
#define UP     "\x85"
#define DOWN   "\x86"
#define HALT   "\x87"
#define TICK   "\x88"
#define GLYPHS 105                                      /* 32 to 136 */

extern uint8_t *fb;                                     /* W x H */
int  gfx_start(void);                                   /* 0, or -1 no memory */
void gfx_box(int x, int y, int w, int h, uint32_t rgb);
void gfx_round(int x, int y, int w, int h, int r, uint32_t rgb, uint32_t behind);   /* with round corners */
void gfx_frame(int x, int y, int w, int h, int thick, uint32_t rgb);
int  gfx_width(const font_t *f, const char *s);
void gfx_text(const font_t *f, int x, int y, const char *s, uint32_t rgb, uint32_t behind);   /* y its top */
void gfx_clip(int x0, int x1);                          /* drawing kept to these columns (0, W: everywhere) */
void gfx_dirty(int x, int y, int w, int h);             /* (the drawing calls say so themselves) */
void gfx_afresh(void);                                  /* before everything is drawn again: the colours forgotten, if they were full */
void gfx_finger(int look);                              /* the pointer: 0 an arrow, 1 a finger's ring, 2 as it presses */
void gfx_show(int px, int py);                          /* what has changed to the screen, with the pointer at px, py (-1: none) */
#endif
