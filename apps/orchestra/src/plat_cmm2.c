/* plat_cmm2.c: plat.h on a Colour Maximite 2 (and plat_both.c). MIT License, as cmm2img.h. */
#include "plat.h"
#include "cmm2.h"
#include <stdio.h>
#include <string.h>

int W, H;
static cmm2_video v;
static char console[256];                               /* OPTION CONSOLE as it was: Both, Screen, Serial or None */

int plat_start(int mode, void (*fill)(int16_t *buf, uint32_t frames)) {
    /* Nothing is to be printed over the picture. con_screen sees to what the program prints; the firmware's own messages
       (a USB touch screen or mouse plugged in, or come back) go by OPTION CONSOLE: they left black bars across the top, their
       white not being in our palette (Peter, 16 Dec 2026). It is not saved, and the prompt puts its own back by itself */
    cmm2->con_screen(0);
    if(cmm2->basic_eval("MM.INFO$(OPTION CONSOLE)", console) < 0) console[0] = 0;
    if(!strcmp(console, "Both") || !strcmp(console, "Screen")) cmm2->basic_cmd("OPTION CONSOLE SERIAL");
    else console[0] = 0;
    if(cmm2->video_mode(mode, 8, &v) < 0 || v.copies != 1) { printf("MODE %d,8 cannot be set\n", mode); return -1; }
    W = v.width; H = v.height;
    int rate = cmm2->audio_start(fill);
    if(rate < 0) printf("the sound is in use (%d)\n", rate);
    return rate;
}
void plat_stop(void) {
    cmm2->audio_stop();
    while(cmm2->dma2d_busy()) ;
    if(console[0]) cmm2->basic_cmd(console[0] == 'B' ? "OPTION CONSOLE BOTH" : "OPTION CONSOLE SCREEN");   /* (for a BASIC program) */
}
void plat_palette(const uint8_t *rgb) { cmm2->video_palette(0, 256, rgb); }
void plat_copy(const uint8_t *src, int pitch, int x, int y, int w, int h) {
    uint64_t t = cmm2->micros();
    while(cmm2->dma2d_copy(src, pitch, v.fb + y * v.pitch + x, v.pitch, w, h) < 0) if(cmm2->micros() - t > 50000) return;
}
int plat_key(void) {
    int k = cmm2->con_getc();
    if(k != 16) return k;
    cmm2->gfx_save("A:/orchestra/screen.png");          /* (Ctrl-P: a picture of the screen, for the manual) */
    return -1;
}
int plat_big(void) { return cmm2_start->heap_size > 6000000; }
int plat_voices(void) { return plat_big() ? 64 : 32; }
int plat_strays(void) { return 0; }                     /* (plat_start sees to it) */
