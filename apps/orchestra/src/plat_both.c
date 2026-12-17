/* plat_both.c: the parts of plat.h that are the same on a Colour Maximite 2 and a PicoMite, whose services have the same names.
   MIT License, as cmm2img.h. */
#include "plat.h"
#include "cmm2.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#ifdef ORCH_PICO                                        /* (later firmware's services: there if the table reaches them) */
#define TOUCH (cmm2->size > offsetof(struct cmm2_services, touch))
#else
#define TOUCH (cmm2->version >= 25)
#endif

int plat_poll(void) { return cmm2->poll(); }
uint64_t plat_us(void) { return cmm2->micros(); }
void plat_wait(int us) { cmm2->delay_us(us); }
void plat_lock(void) { cmm2->audio_lock(); }
void plat_unlock(void) { cmm2->audio_unlock(); }

int plat_files(const char *folder, const char *ext, char (*name)[32], int most) {
    static cmm2_dirent e;
    char path[300];
    int n = 0, h;
    snprintf(path, sizeof(path), "%s", folder);
    if(path[0] && path[strlen(path) - 1] == '/') path[strlen(path) - 1] = 0;
    if((h = cmm2->dir_open(path)) < 0) return 0;
    while(n < most && cmm2->dir_read(h, &e) > 0) {
        int len = (int)strlen(e.name);
        if(e.is_dir || len < 5 || len > 35 || strcasecmp(e.name + len - 4, ext)) continue;
        e.name[len - 4] = 0;
        int i = n++;                                    /* (in order) */
        while(i && strcasecmp(name[i - 1], e.name) > 0) { memcpy(name[i], name[i - 1], 32); i--; }
        snprintf(name[i], 32, "%s", e.name);
    }
    cmm2->dir_close(h);
    return n;
}

void plat_pointer(pointer_t *p) {
    static pointer_t last;
    static int mx = -1, my, mb;
    int t[3], m[4];
    if(TOUCH && cmm2->touch(t) > 0 && t[2]) { last.x = t[0]; last.y = t[1]; last.down = 1; last.right = 0; last.mouse = 0; *p = last; return; }
    if(!last.mouse) last.down = 0;
    if(cmm2->mouse(m)) {
        last.wheel = m[3];
        if(mx < 0) { mx = m[0]; my = m[1]; mb = m[2]; }
        if(m[0] != mx || m[1] != my || m[2] != mb || last.mouse) {   /* (the pointer comes when the mouse is first moved) */
            last.x = mx = m[0]; last.y = my = m[1]; mb = m[2];
            last.down = mb & 1; last.right = mb >> 1 & 1; last.mouse = 1;
        }
    } else if(last.mouse) last.mouse = last.down = last.right = 0;
    *p = last;
}
