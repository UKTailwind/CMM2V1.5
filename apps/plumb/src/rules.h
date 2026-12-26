/* rules.h: Plumb's puzzle, on whole cells: what a room holds, what turning it does, and the ways through it. The game, the
   level finder and the test all use this one copy. GPL-2.0, as the program is (LICENSE) */
#ifndef RULES_H
#define RULES_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define MAXSIDE  9                              /* cells along a side, at most */
#define MAXCELLS 512
#define MAXBLOCK 8
#define NOWHERE  0xFFFF                         /* a block that has fallen into the sky */

/* the six ways, in the room's own frame: +x -x +y -y +z -z; the opposite of d is d ^ 1 */
enum { XP, XN, YP, YN, ZP, ZN };

/* a cell */
#define C_SOLID   0x01
#define C_COLLAR  0x02                          /* an iron frame: you go through, blocks do not */
#define C_GATE    0x04                          /* shut unless every pad of its letter is held (letter: cell >> 4) */
#define C_LETTER(c) ((c) >> 4)

/* what is on the wall in direction d of an open cell */
enum { F_PLAIN, F_BRASS, F_SKY, F_LAMP, F_EXIT, F_PADA, F_PADB, F_PADC, F_PADD };
#define F_ISPAD(f) ((f) >= F_PADA && (f) <= F_PADD)

enum { B_STONE, B_CORK };                       /* a stone falls the way you do; a cork falls the other way */

typedef struct {
    uint8_t  n[3], start_dir;                   /* the sides; the way faced at the start */
    uint16_t start, exit;                       /* cells */
    uint8_t  start_g, exit_g, exit_dir, nblock; /* down at the start; down for the way out to be upright, and its wall */
    uint8_t  kind[MAXBLOCK];
    uint16_t block[MAXBLOCK];
    uint8_t  cell[MAXCELLS];
    uint8_t  face[6][MAXCELLS];
    uint8_t  slide[MAXCELLS];                   /* the way a gate slides when it opens */
} room;

typedef struct {
    uint16_t at;                                /* your cell */
    uint8_t  g;                                 /* the way down */
    uint8_t  pad;
    uint16_t block[MAXBLOCK];
} state;

void rules_start(const room *r, state *s);
int  rules_next(const room *r, int c, int d);                       /* the cell beyond, or -1 outside the room */
int  rules_padheld(const room *r, const state *s, int letter);      /* every pad of the letter held */
int  rules_gateopen(const room *r, const state *s, int c);
int  rules_enter(const room *r, const state *s, int c);             /* you can be in it */
int  rules_stands(const room *r, const state *s, int c);            /* something under it holds you up */
int  rules_fall(const room *r, const state *s, int c);              /* where you land from it, or -1: the sky */
int  rules_tick(const room *r, state *s);                           /* the blocks move a cell: 1 moved, 0 at rest, -1 one would land on you */
int  rules_turn(const room *r, state *s, int d);                    /* the wall in direction d becomes the floor: 1, or 0 refused */
int  rules_won(const room *r, const state *s);

/* the cells you can walk (and fall) to, from s->at: from[c] is the cell before c on the way, NOWHERE if c cannot be reached */
extern int rules_corners;                           /* 0: no steps across a corner (1 at the start: you can take them) */
void rules_reach(const room *r, const state *s, uint16_t from[MAXCELLS]);

/* the fewest turns to the way out: how many, or -1 if there is none, with the cell and direction of each in way[] (cell * 8 + d).
   Also how many states were met, and how many of them can still be won (NULL if not wanted) */
int  rules_solve(const room *r, const state *from, uint16_t *way, int maxway, int *states, int *alive);
#ifdef __cplusplus
}
#endif
#endif
