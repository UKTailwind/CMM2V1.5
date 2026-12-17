/* plat.h: what the program needs of the machine: plat_cmm2.c on a Colour Maximite 2, plat_host.c on a PC, for the tests.
   MIT License, as cmm2img.h. */
#ifndef PLAT_H
#define PLAT_H
#include <stdint.h>

extern int W, H;                                        /* the screen, in pixels, 8 bits each */
int      plat_start(int mode, void (*fill)(int16_t *buf, uint32_t frames));   /* the screen, and the sound's rate, or < 0 */
void     plat_stop(void);
int      plat_poll(void);                               /* often: the keyboard, mouse and so on seen to; 1 to leave (Ctrl-C) */
uint64_t plat_us(void);
void     plat_wait(int us);
void     plat_palette(const uint8_t *rgb);              /* all 256, red, green and blue */
void     plat_copy(const uint8_t *src, int pitch, int x, int y, int w, int h);   /* to the screen; src may be read a little
                                                           later, so it stays as it is, or changes only to what comes next */
void     plat_lock(void);                               /* the sound's interrupt held off, briefly */
void     plat_unlock(void);
int      plat_key(void);                                /* a key, MMBasic's codes (&H80 up, &H81 down, &H82 left, &H83 right), or -1 */
int      plat_files(const char *folder, const char *ext, char (*name)[32], int most);   /* the files there that end in ext
                                                           (".txt"), without it: how many */
int      plat_big(void);                                /* 1 with the memory of a G2 or G3 */
int      plat_voices(void);                             /* how many notes it can play at once */
int      plat_strays(void);                             /* where other things can write on the screen: how many of its lines to put right
                                                           each time round, else 0 */

typedef struct {
    int x, y, down;                                     /* where a finger or the mouse is, and whether it presses */
    int right, wheel;                                   /* the mouse's right button, and its wheel's count */
    int mouse;                                          /* 1 if the mouse is what moved last: its pointer is shown */
} pointer_t;
void     plat_pointer(pointer_t *p);                    /* the touch screen first, else the mouse; not lined up (ui.c does) */
#endif
