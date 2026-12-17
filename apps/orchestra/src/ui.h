/* ui.h: the screen (ui.c). MIT License, as cmm2img.h. */
#ifndef UI_H
#define UI_H
int ui_start(const char *folder);                       /* the program's folder, with its last /: 0, or -1 no memory */
int ui_open(const char *song);                          /* a song in songs/, by name: 0, or -1 */
void ui_demo(void);                                     /* the demonstration, round and round until it is touched */
int ui_step(void);                                      /* called over and over: 1 to leave */
const char *ui_message(void);                           /* what it is telling the user now, or "" */
#endif
