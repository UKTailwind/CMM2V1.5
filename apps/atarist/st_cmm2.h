/* st_cmm2.h: what the platform's files share (st_cmm2.c). MIT License, as esp32ste. */
#ifndef ST_CMM2_H
#define ST_CMM2_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const char *tos, *disk[2], *folder, *script, *ppm, *wav;            /* folder: drive C:, or NULL */
    int  frames;                        /* a test: this many frames, with a report; 0: until F12 */
    int  ram_kb, mouse;                 /* the mouse's speed, in per cent */
    bool mono, hz60, sound, show, all, stats, keys;            /* hz60: colour in MODE 8 at 60 Hz, not 576p at 50 */
} options_t;
extern options_t opt;

void script_frame(int n);               /* st_cmm2.c: what the script has for frame n, before it is run */
void disks_frame(void);                 /* after a frame: what the ST wrote put on the card */
extern uint32_t disk_most;              /* the longest it took, in us (st_play.c's report clears it) */
extern char disk_error[80];             /* what went wrong with that, for the menu; empty: nothing */
bool disk_name(const char *name, uint32_t size);        /* a floppy's image, by its name and size (a TOS is .img too) */
void folder_as_c(const char *path);     /* the folder as drive C: (NULL: no drive C:), and the ST started again */
enum { WANT_MENU = 1, WANT_RESET = 2, WANT_QUIT = 4, WANT_PICTURE = 8 };
extern volatile int input_wants;        /* seen to between frames */

/* a picture for a file: its rows' memory (565, width each; each one line of the file, or two), NULL if there is none; written by disks_frame()
   a little after each frame. picture_said then has what to tell, until it is emptied */
uint16_t *picture_begin(int width, int rows, int lines);
extern int picture_left;                /* lines still to be written, and a step to close it; 0: none is being saved */
extern char picture_said[64];

/* st_sound.c, in the AXI RAM: not before cmm2_axi_load() */
bool sound_start(bool stream);          /* before st_init() */
void sound_frame(void);
int  sound_new(const int16_t **s, int *more, const int16_t **s2);

#ifndef HOST_BENCH
#include "cmm2.h"
extern int sound_rate;
void sound_stop(void);
void sound_hush(void);
void sound_report(int *low, int *ngaps);

int  st_play(cmm2_video *v);            /* st_play.c, in the AXI RAM: not before cmm2_axi_load() */

/* st_576p.c: 720 x 576 at 50 Hz over MODE 1's page, v then that picture's; false: the pixel clock did not start. And MODE 1 again, if it was */
bool screen_576p(cmm2_video *v);
void screen_back(void);

/* st_input.c */
void input_start(int width, int height);
void input_poll(void);                  /* as often as liked: it looks once a millisecond */
int  menu_run(int width, int height);   /* the disk menu, until it is left: 1 to end the program */
#endif
#endif
