/* game.h: Plumb itself (game.c), as main_cmm2.c and main_pc.c run it. GPL-2.0 (LICENSE) */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>
enum { I_ACT = 1, I_UNDO = 2, I_RESET = 4, I_ESC = 8, I_UP = 16, I_DOWN = 32, I_LEFT = 64, I_RIGHT = 128, I_LEVEL = 256 };
typedef struct {
    float    walk, side, turn, look;            /* held: -1 to 1 (forward, right, right, up) */
    float    mx, my;                            /* the mouse's movement: right, down */
    unsigned press;                             /* I_ bits, once for each press */
    int      typed;                             /* 0-9 pressed, or -1 */
} input;
int  game_init(void);                           /* the rooms: how many */
int  game_frame(double now, float dt, input *in, int draw);         /* 0: the player has left */
void game_auto(int from, int to);               /* the bot plays rooms from to to (0 up), a line printed for each, then leaves */
int  game_failed(void);                         /* how many it could not */
void game_monkey(int seed);                      /* anything pressed; and game_wrongs: how often you were where the rules say you cannot be */
int  game_wrongs(void);
int  game_room(void);                            /* the room you are in, from 1 (0: the title) */
void game_seen(int *frames, int *places);
void game_start(int room);                      /* straight into a room */
#endif
