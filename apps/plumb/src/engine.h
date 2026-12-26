/* engine.h: what the game asks of Quake's engine (engine.c), and of the board or PC it runs on. GPL-2.0 (LICENSE) */
#ifndef ENGINE_H
#define ENGINE_H
#include <stdint.h>
#define SCR_W 320
#define SCR_H 240
typedef float vec[3];

/* the engine */
void  eng_init(int argc, char **argv, void *mem, int size);         /* its memory, the picture, the sound; the game's data is ./pak0.pak */
int   eng_map(const char *name, void *lvl, int size);               /* maps/NAME.bsp loaded, and maps/NAME.lvl into lvl */
void  eng_time(double now, float dt);                               /* each frame, first */
void  eng_sky(int axis);                                            /* which way the sky is: 0 x, 1 y, 2 z */
void  eng_style(int i, int value);                                  /* a light's strength: 256 is as the map has it */
void  eng_brush(int model, const vec at, int frame);                /* what is to be drawn this frame: the map's *model */
void  eng_light(const vec at, float radius, int dark);
void  eng_bob(const vec at, const vec down, int light);             /* the plumb bob, hanging down from at */
void  eng_gravity(const vec down);                                  /* the way dust falls */
void  eng_dust(const vec at, const vec dir, int colour, int count);
void  eng_render(const vec eye, const vec fwd, const vec right, const vec up);
void  eng_hear(const vec eye, const vec fwd, const vec right, const vec up);
void  eng_sound(const char *name, const float *at, float volume);   /* sound/NAME.wav; at NULL: in your ears */
void  eng_air(const char *name, float volume);                      /* a sound that goes on */
void  eng_volume(float v);
const uint8_t *eng_file(const char *name, int *size);               /* a file of pak0.pak, kept */
extern uint8_t eng_screen[SCR_W * SCR_H];
extern const uint8_t *eng_colours;                                  /* the shading: 64 rows of 256, the brightest first */

/* the board or PC */
void  plat_palette(const uint8_t *rgb);
void  plat_print(const char *fmt, ...);
int   plat_save(const char *name, const void *data, int size);
int   plat_load(const char *name, void *data, int size);            /* the bytes read */
#endif
