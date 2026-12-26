/* level.h: a room's file, maps/NAME.lvl, as the map compiler writes it and the game reads it. GPL-2.0 (LICENSE) */
#ifndef LEVEL_H
#define LEVEL_H
#include "rules.h"
#define LEVEL_MAGIC 0x31424D50                  /* "PMB1" */
#define CELL        96                          /* units along a cell's side */
#define MAXWAY      40
#define MAXTHING    40
enum { T_BLOCK, T_GATE, T_PAD };
typedef struct {
    uint8_t type, index, dir, letter;           /* index: the block's; dir: the pad's wall, or the way a gate slides */
    uint16_t cell, model;                       /* model: the map's *model */
} thing;
typedef struct {
    uint32_t magic;
    char     title[32], text[4][40];
    room     r;
    int16_t  par;                               /* the fewest turns, and a way with them: cell * 8 + direction */
    uint16_t way[MAXWAY], nthing;
    thing    things[MAXTHING];
    uint8_t  light[MAXCELLS][6];                /* the light on a block in a cell, on each of its sides */
} levelfile;
#endif
