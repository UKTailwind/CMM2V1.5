/* game.c: Plumb. You carry a plumb bob through a house where every wall is a floor. GPL-2.0 (LICENSE)

   The puzzle is rules.c's, on whole cells; here you walk about it as smoothly as you like, in a frame of your own: base[2] is up, away
   from the way down, and turning the room turns base while the room stays where it is. So there is one map, lit once, and the
   engine draws it from any side up. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"
#include "level.h"

#define HALF   16.0f                            /* you: across, tall, and your eyes */
#define TALL   56.0f
#define EYES   46.0f
#define SPEED  200.0f
#define DROP   900.0f                           /* how fast falling grows */
#define TURNS  0.62f                            /* seconds to turn the room */
#define MAXROOMS 48
#define UNDOS  128

typedef struct { vec pos, base[3]; float yaw, pitch; state s; int turns; } moment;      /* base: forward, right, up */

static levelfile L;
static const room *const R = &L.r;
static moment me;
static moment undo[UNDOS], safe;
static int nundo;
static vec hv;                                  /* your speed along the floor */
static float vfall, walked, dip, sway;
static int grounded, support;                   /* support: the middle of you is held up, not only an edge */

enum { M_TITLE, M_PLAY, M_TURN, M_SETTLE, M_FALLEN, M_OUT };
static int mode;
static double clock_, since;                    /* the time, and when the mode began */
static vec from[3], eye0, eye1;                 /* the turn: from here to there */
static int gfrom;
static uint16_t was[MAXBLOCK];                  /* where the blocks were a cell ago */
static uint8_t moving[MAXBLOCK];
static int ticks, settled;
static float slid[MAXTHING], fell;
static uint8_t held[4];
static vec bobdir = { 0, 0, -1 }, bobvel;
static float shake;

static char names[MAXROOMS][12];
static int nrooms, at, pars[MAXROOMS];
static struct { uint32_t magic; uint8_t open, sound, invert, sens; uint8_t best[MAXROOMS]; } keep = { 0x32424D50, 1, 7, 0, 4 };

enum { N_NONE, N_MAIN, N_PAUSE, N_ROOMS, N_HELP, N_OPTIONS, N_END };
static int menu, pick, back, leaving;
static char note[48];
static double noteuntil, cardfrom;
static float fade;                              /* 1: all white */
static const uint8_t *font, *whites;

static const int8_t way[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };

static float dot(const vec a, const vec b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void cross(const vec a, const vec b, vec o) { o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0]; }
static void add(vec o, const vec a, float k) { for(int i = 0; i < 3; i++) o[i] += a[i] * k; }
static void copy(vec o, const vec a) { for(int i = 0; i < 3; i++) o[i] = a[i]; }
static float unit(vec a) { float l = sqrtf(dot(a, a)); if(l > 1e-6f) for(int i = 0; i < 3; i++) a[i] /= l; return l; }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static void wayvec(int d, vec o) { for(int i = 0; i < 3; i++) o[i] = way[d][i]; }
static void middle(int c, vec o) { o[0] = (c % R->n[0] + 0.5f) * CELL; o[1] = (c / R->n[0] % R->n[1] + 0.5f) * CELL; o[2] = (c / (R->n[0] * R->n[1]) + 0.5f) * CELL; }
static int rnd(void) { static uint32_t s = 7; s = s * 1664525u + 1013904223u; return s >> 16; }

static void say(const char *s, float sec) { snprintf(note, sizeof note, "%s", s); noteuntil = clock_ + sec; }

/* ---- walking: a box as wide as you are, against the cells ---- */
static int blocked(const vec p) {
    int lo[3], hi[3], g = me.s.g;
    for(int k = 0; k < 3; k++) {
        float a = p[k] - HALF, b = p[k] + HALF;
        if(k == g >> 1) { a = g & 1 ? p[k] : p[k] - TALL; b = a + TALL; }
        lo[k] = (int)floorf((a + 0.004f) / CELL);
        hi[k] = (int)floorf((b - 0.004f) / CELL);
    }
    for(int z = lo[2]; z <= hi[2]; z++) for(int y = lo[1]; y <= hi[1]; y++) for(int x = lo[0]; x <= hi[0]; x++) {
        int c[3] = { x, y, z }, in = 1;
        for(int k = 0; k < 3; k++) if(c[k] < 0 || c[k] >= R->n[k]) in = 0;
        if(!in) {                                                   /* past the wall: only by falling into the sky */
            int k = g >> 1;
            c[k] -= way[g][k];
            in = 1;
            for(int i = 0; i < 3; i++) if(c[i] < 0 || c[i] >= R->n[i]) in = 0;
            if(!in || R->face[g][c[0] + R->n[0] * (c[1] + R->n[1] * c[2])] != F_SKY) return 1;
            continue;
        }
        if(!rules_enter(R, &me.s, x + R->n[0] * (y + R->n[1] * z))) return 1;
    }
    return 0;
}

static int slide(int k, float by) {                                 /* moved along one axis, as far as there is room: 1 if it was not all */
    vec p;
    float a = 0, b = 1;
    copy(p, me.pos);
    p[k] += by;
    if(!blocked(p)) { me.pos[k] = p[k]; return 0; }
    for(int i = 0; i < 9; i++) {
        float m = (a + b) / 2;
        p[k] = me.pos[k] + by * m;
        if(blocked(p)) b = m; else a = m;
    }
    me.pos[k] += by * a;
    return 1;
}

static int cellnow(void) {                                          /* the cell the middle of you is in, or -1 */
    int c[3];
    for(int k = 0; k < 3; k++) {
        c[k] = (int)floorf((me.pos[k] + me.base[2][k] * 8) / CELL);
        if(c[k] < 0 || c[k] >= R->n[k]) return -1;
    }
    return c[0] + R->n[0] * (c[1] + R->n[1] * c[2]);
}

static void looking(vec f, vec r, vec u, vec flat) {                /* the view from yaw and pitch, in base */
    float cy = cosf(me.yaw), sy = sinf(me.yaw), cp = cosf(me.pitch), sp = sinf(me.pitch);
    for(int i = 0; i < 3; i++) {
        flat[i] = me.base[0][i] * cy + me.base[1][i] * sy;
        r[i] = me.base[1][i] * cy - me.base[0][i] * sy;
        f[i] = flat[i] * cp + me.base[2][i] * sp;
        u[i] = me.base[2][i] * cp - flat[i] * sp;
    }
}

static void rotated(const vec v, int g, int d, float a, vec o) {    /* turned from g towards d by the angle a */
    vec p, q;
    float x, y, c = cosf(a), s = sinf(a);
    wayvec(g, p);
    wayvec(d, q);
    x = dot(v, p);
    y = dot(v, q);
    for(int i = 0; i < 3; i++) o[i] = v[i] + p[i] * (x * c - y * s - x) + q[i] * (x * s + y * c - y);
}

/* ---- a room begun, and moments kept ---- */
static void heldnow(uint8_t h[4]) { for(int i = 0; i < 4; i++) h[i] = rules_padheld(R, &me.s, i); }

static void still(void) {                                           /* nothing on its way anywhere */
    memset(hv, 0, sizeof hv);
    memcpy(was, me.s.block, sizeof was);
    memset(moving, 0, sizeof moving);
    vfall = dip = shake = 0;
    heldnow(held);
    for(int i = 0; i < L.nthing; i++) slid[i] = L.things[i].type == T_GATE ? rules_gateopen(R, &me.s, L.things[i].cell) : L.things[i].type == T_PAD ? held[L.things[i].letter] : 0;
}

static void enter(int m) { mode = m; since = clock_; }

static void begin(int n) {                                          /* room n, from its start */
    vec f, m;
    char air[8];
    if(!eng_map(n < 0 ? "title" : names[n], &L, sizeof L) || L.magic != LEVEL_MAGIC) { plat_print("no room %s\n", n < 0 ? "title" : names[n]); leaving = 1; return; }
    at = n;
    memset(&me, 0, sizeof me);
    rules_start(R, &me.s);
    wayvec(me.s.g ^ 1, me.base[2]);
    wayvec(R->start_dir, me.base[0]);
    cross(me.base[0], me.base[2], me.base[1]);
    middle(R->start, m);
    copy(me.pos, m);
    wayvec(me.s.g, f);
    add(me.pos, f, 47.9f);
    copy(bobdir, f);
    memset(bobvel, 0, sizeof bobvel);
    nundo = 0;
    safe = me;
    still();
    eng_sky(n < 0 ? 1 : 2);
    for(int d = 0; n >= 0 && d < 6; d++) for(int c = 0; c < MAXCELLS; c++) if(R->face[d][c] == F_SKY) eng_sky(d >> 1);
    fade = 1;
    note[0] = 0;
    cardfrom = clock_;
    sprintf(air, "air%d", n < 0 ? 1 : 1 + n * 3 / (nrooms ? nrooms : 1));
    eng_air(air, n < 0 ? 0.5f : 0.35f);
    enter(n < 0 ? M_TITLE : M_PLAY);
}

void game_start(int n) { menu = N_NONE; begin(n); }

static void restore(const moment *m) {
    vec f;
    me = *m;
    wayvec(me.s.g, f);
    copy(bobdir, f);
    still();
    safe = me;
    enter(M_PLAY);
}

/* ---- turning the room ---- */
static int aimed(void) {                                            /* the wall you face in your cell, or -1 */
    vec f, r, u, flat;
    int c = cellnow(), best = -1;
    float b = 0.64f;
    if(c < 0 || !support) return -1;
    looking(f, r, u, flat);
    for(int d = 0; d < 6; d++) {
        vec w;
        wayvec(d, w);
        if((d >> 1) != (me.s.g >> 1) && dot(w, flat) > b) { b = dot(w, flat); best = d; }
    }
    return best;
}

static void turn(void) {
    int d = aimed(), c = cellnow(), k;
    state t = me.s;
    vec m;
    if(d < 0) return;
    t.at = c;
    if(R->face[d][c] != F_BRASS) {
        int e = c, f;
        while((f = rules_next(R, e, d)) >= 0 && rules_enter(R, &me.s, f)) e = f;           /* (brass, but across the room) */
        eng_sound("no", NULL, 0.5f);
        say(e != c && R->face[d][e] == F_BRASS ? "Go right up to the brass" : "Only brass will turn the room", 2);
        return;
    }
    if(!rules_turn(R, &t, d)) { eng_sound("no", NULL, 1); say("Not from here: a stone would land on you", 3); return; }
    if(nundo == UNDOS) memmove(undo, undo + 1, --nundo * sizeof undo[0]);
    undo[nundo++] = me;
    gfrom = me.s.g;
    for(int i = 0; i < 3; i++) copy(from[i], me.base[i]);
    copy(eye0, me.pos);
    add(eye0, me.base[2], EYES);
    me.s.at = c;                                                    /* you stand on that wall, in the same cell, and near where you were in it */
    me.s.g = d;
    me.turns++;
    for(int i = 0; i < 3; i++) rotated(from[i], gfrom, d, 1.5707963f, me.base[i]);
    for(int i = 0; i < 3; i++) for(int j = 0; j < 3; j++) me.base[i][j] = roundf(me.base[i][j]);
    middle(c, m);
    for(k = 0; k < 3; k++) me.pos[k] = k == d >> 1 ? m[k] + way[d][k] * 47.9f : clampf(eye0[k], m[k] - 47 + HALF, m[k] + 47 - HALF);
    copy(eye1, me.pos);
    add(eye1, me.base[2], EYES);
    memset(hv, 0, sizeof hv);
    vfall = 0;
    noteuntil = 0;
    eng_sound("turn", NULL, 1);
    enter(M_TURN);
}

static void puff(int block, int d, int count) {                     /* dust, where a block has come down */
    vec p, w, up;
    middle(me.s.block[block], p);
    wayvec(d, w);
    wayvec(d ^ 1, up);
    add(p, w, 44);
    for(int i = 0; i < count; i++) {
        vec q;
        copy(q, p);
        for(int k = 0; k < 3; k++) if(k != d >> 1) q[k] += (rnd() % 100 - 50) * 1.05f;
        eng_dust(q, up, R->kind[block] == B_STONE ? 8 : 10 * 16 + 8, 2);
    }
}

static int blocktick(void) {                                        /* the blocks set off for the next cell: 0 if none do */
    int k;
    uint8_t before[MAXBLOCK], now[4];
    memcpy(before, moving, sizeof before);
    memcpy(was, me.s.block, sizeof was);
    k = rules_tick(R, &me.s) > 0;
    for(int i = 0; i < R->nblock; i++) {
        moving[i] = was[i] != me.s.block[i];
        if(before[i] && !moving[i] && was[i] != NOWHERE) {
            vec p;
            middle(was[i], p);
            eng_sound(R->kind[i] == B_CORK ? "cork" : rnd() & 1 ? "thud1" : "thud2", p, 1);
            puff(i, R->kind[i] == B_STONE ? me.s.g : me.s.g ^ 1, 10);
            if(R->kind[i] == B_STONE) shake = 1;
        }
    }
    heldnow(now);
    for(int i = 0; i < 4; i++) if(now[i] != held[i]) { eng_sound(now[i] ? "padon" : "padoff", NULL, 0.8f); eng_sound("gate", NULL, 0.7f); held[i] = now[i]; }
    return k;
}

/* ---- the bob: a weight on a string ---- */
static void swing(float dt, const vec push) {
    vec g;
    wayvec(me.s.g, g);
    for(int n = 0; n < 4; n++) {
        float h = dt / 4, k;
        for(int i = 0; i < 3; i++) bobvel[i] += (g[i] * 42 - push[i]) * h;
        k = dot(bobvel, bobdir);
        add(bobvel, bobdir, -k);
        for(int i = 0; i < 3; i++) bobvel[i] *= 1 - 2.6f * h;
        add(bobdir, bobvel, h);
        unit(bobdir);
    }
}

/* ---- text and menus, on the finished picture ---- */
enum { K_WHITE = 12 * 16 + 14, K_GREY = 12 * 16 + 8, K_BRASS = 8 * 16 + 13, K_DIM = 8 * 16 + 8 };

static void text(int x, int y, const char *s, int size, int colour) {
    for(int pass = 0; pass < 2; pass++) {
        int px = x + (pass ? 0 : size), py = y + (pass ? 0 : size), c = pass ? colour : 9 * 16 + 1;
        for(const char *p = s; *p; p++, px += 6 * size) {
            const uint8_t *g = font + ((*p < 32 || *p > 126 ? '?' : *p) - 32) * 8;
            for(int r = 0; r < 8 * size; r++) for(int k = 0; k < 5 * size; k++)
                if(g[r / size] >> (4 - k / size) & 1) {
                    int X = px + k, Y = py + r;
                    if((unsigned)X < SCR_W && (unsigned)Y < SCR_H) eng_screen[Y * SCR_W + X] = (uint8_t)c;
                }
        }
    }
}
static int width(const char *s, int size) { return ((int)strlen(s) * 6 - 1) * size; }
static void centre(int y, const char *s, int size, int colour) { text((SCR_W - width(s, size)) / 2, y, s, size, colour); }
static void shade(int x, int y, int w, int h, int row) {            /* the picture seen in less light */
    for(int j = y; j < y + h; j++) for(int i = x; i < x + w; i++) eng_screen[j * SCR_W + i] = eng_colours[row * 256 + eng_screen[j * SCR_W + i]];
}
static void whiten(float f) {
    int n = (int)(f * 8 + 0.5f);
    const uint8_t *t = whites + (n - 1) * 256;
    if(n < 1) return;
    if(n > 8) t = whites + 7 * 256;
    for(int i = 0; i < SCR_W * SCR_H; i++) eng_screen[i] = t[eng_screen[i]];
}

static void store(void) { plat_save("plumb.sav", &keep, sizeof keep); }
static void open_menu(int m) { menu = m; pick = 0; }

static const char *const help[] = {
    "Every wall is a floor.", "",
    "Stand at a brass panel, face it, and",
    "press Space: that wall becomes the",
    "floor, and all that is loose falls.", "",
    "Stones fall down. Pale crates fall up.",
    "A pad under a block opens its gate.",
    "You fit through an iron frame: blocks",
    "do not. The way out must be upright.", "",
    "Walk     arrows or W A S D, and mouse",
    "Look     mouse, or Page Up and Down",
    "Turn     Space, Enter or left button",
    "Undo     U, Backspace or right button",
    "Again    R        Menu  Esc", 0
};

static int items(char out[][28]) {                                  /* the menu's lines */
    int n = 0;
    if(menu == N_MAIN) {
        if(keep.open > 1) sprintf(out[n++], "Go on, from room %d", keep.open > nrooms ? nrooms : keep.open); else strcpy(out[n++], "Begin");
        strcpy(out[n++], "Rooms"); strcpy(out[n++], "How it works"); strcpy(out[n++], "Settings"); strcpy(out[n++], "Leave");
    }
    if(menu == N_PAUSE) { strcpy(out[n++], "Go on"); strcpy(out[n++], "Start this room again"); strcpy(out[n++], "Rooms"); strcpy(out[n++], "How it works"); strcpy(out[n++], "Settings"); strcpy(out[n++], "The front door"); }
    if(menu == N_OPTIONS) {
        sprintf(out[n++], "Sound          %d", keep.sound);
        sprintf(out[n++], "Mouse speed    %d", keep.sens);
        sprintf(out[n++], "Mouse up is    %s", keep.invert ? "down" : "up");
        strcpy(out[n++], "Back");
    }
    return n;
}

static void menu_input(input *in) {
    char s[8][28];
    int n = items(s), p = in->press, go = p & I_ACT, home = at < 0 ? N_MAIN : N_PAUSE;
    if(menu == N_ROOMS) n = nrooms;
    if(p & (I_UP | I_DOWN | I_LEFT | I_RIGHT)) eng_sound("tick", NULL, 0.6f);
    if(menu == N_HELP || menu == N_END) { if(p & (I_ACT | I_ESC | I_UNDO)) open_menu(home); return; }
    if(menu == N_ROOMS) {
        if(p & I_LEFT) pick--;
        if(p & I_RIGHT) pick++;
        if(p & I_UP) pick -= 6;
        if(p & I_DOWN) pick += 6;
        pick = pick < 0 ? 0 : pick >= n ? n - 1 : pick;
        if(p & I_ESC) { open_menu(home); return; }
        if(go && pick < keep.open) { menu = N_NONE; begin(pick); }
        else if(go) eng_sound("no", NULL, 0.6f);
        return;
    }
    if(p & I_UP) pick = (pick + n - 1) % n;
    if(p & I_DOWN) pick = (pick + 1) % n;
    if(menu == N_OPTIONS) {
        int by = p & I_RIGHT || go ? 1 : p & I_LEFT ? -1 : 0;
        if(by && pick == 0) { keep.sound = (keep.sound + 11 + by) % 11; eng_volume(keep.sound / 10.0f); }
        if(by && pick == 1) keep.sens = (keep.sens - 1 + 9 + by) % 9 + 1;
        if(by && pick == 2) keep.invert ^= 1;
        if((go && pick == 3) || (p & I_ESC)) { store(); open_menu(home); }
        return;
    }
    if(p & I_ESC) { if(menu == N_PAUSE) menu = N_NONE; else pick = n - 1; return; }
    if(!go) return;
    eng_sound("tick", NULL, 0.6f);
    if(menu == N_MAIN) switch(pick) {
        case 0: menu = N_NONE; begin((keep.open > nrooms ? nrooms : keep.open) - 1); break;
        case 1: open_menu(N_ROOMS); pick = (keep.open > nrooms ? nrooms : keep.open) - 1; break;
        case 2: open_menu(N_HELP); break;
        case 3: open_menu(N_OPTIONS); break;
        case 4: leaving = 1; break;
    }
    else switch(pick) {
        case 0: menu = N_NONE; break;
        case 1: menu = N_NONE; begin(at); break;
        case 2: open_menu(N_ROOMS); pick = at; break;
        case 3: open_menu(N_HELP); break;
        case 4: open_menu(N_OPTIONS); break;
        case 5: begin(-1); open_menu(N_MAIN); break;
    }
}

static void menu_draw(void) {
    char s[8][28];
    int n = items(s), y;
    if(menu == N_MAIN) {
        for(int i = 0; i < n; i++) centre(150 + i * 14, s[i], 1, i == pick ? K_WHITE : K_DIM);
        for(int i = 0; i < n; i++) if(i == pick) { text((SCR_W - width(s[i], 1)) / 2 - 14, 150 + i * 14, ">", 1, K_BRASS); }
        return;
    }
    shade(24, 14, SCR_W - 48, SCR_H - 28, 50);
    if(menu == N_HELP) { for(int i = 0; help[i]; i++) text(42, 26 + i * 12, help[i], 1, i ? K_WHITE : K_BRASS); return; }
    if(menu == N_END) {
        centre(60, "PLUMB", 3, K_BRASS);
        centre(104, "That was the last room.", 1, K_WHITE);
        centre(120, "The bob hangs straight, and so do you,", 1, K_WHITE);
        centre(132, "whichever way that is.", 1, K_WHITE);
        return;
    }
    if(menu == N_ROOMS) {
        centre(26, "ROOMS", 2, K_BRASS);
        for(int i = 0; i < nrooms; i++) {
            char t[8];
            int x = 52 + i % 6 * 38, open = i < keep.open;
            y = 56 + i / 6 * 32;
            sprintf(t, "%d", i + 1);
            text(x, y, t, 2, i == pick ? K_WHITE : open ? K_BRASS : 9 * 16 + 7);
            if(keep.best[i]) { sprintf(t, "%d", keep.best[i]); text(x + 26 - (i < 9 ? 10 : 0), y + 7, t, 1, keep.best[i] <= pars[i] ? 238 : K_GREY); }
            if(i == pick) text(x - 9, y + 3, ">", 1, K_WHITE);
        }
        centre(206, pick < keep.open ? "Small: your turns, red if none fewer" : "Not opened yet", 1, K_GREY);
        return;
    }
    centre(34, menu == N_PAUSE ? L.title : "SETTINGS", 2, K_BRASS);
    for(int i = 0; i < n; i++) centre(80 + i * 18, s[i], 1, i == pick ? K_WHITE : K_DIM);
}

static void hud(int aim) {
    char t[40];
    double age = clock_ - cardfrom;
    if(mode == M_PLAY && !menu) {                                   /* the dot you aim with: a ring when the brass will answer */
        int x = SCR_W / 2, y = SCR_H / 2;
        static const int8_t ring[12][2] = { { -4, -1 }, { -4, 0 }, { -4, 1 }, { 4, -1 }, { 4, 0 }, { 4, 1 }, { -1, -4 }, { 0, -4 }, { 1, -4 }, { -1, 4 }, { 0, 4 }, { 1, 4 } };
        eng_screen[y * SCR_W + x] = 255;
        if(aim) for(int i = 0; i < 12; i++) eng_screen[(y + ring[i][1]) * SCR_W + x + ring[i][0]] = 235;
    }
    if(age < 7 && me.turns == 0 && !menu) {
        int row = age > 6 ? 40 : 18, y = 26;
        (void)row;
        sprintf(t, "%d", at + 1);
        centre(y, t, 1, K_BRASS);
        centre(y + 12, L.title, 2, K_WHITE);
        for(int i = 0; i < 4 && L.text[i][0]; i++) centre(y + 36 + i * 11, L.text[i], 1, K_WHITE);
    }
    if(clock_ < noteuntil) centre(196, note, 1, K_WHITE);
    if(!menu) { sprintf(t, "%d", me.turns); text(6, SCR_H - 13, t, 1, K_GREY); }
}

/* ---- the bot, which plays the way the map came with ---- */
static int autofrom = -1, autoto, failed, step;
static double began;
void game_auto(int a, int b) { autofrom = a; autoto = b < nrooms ? b : nrooms - 1; keep.open = nrooms; menu = N_NONE; begin(a); began = clock_; step = 0; }
int game_failed(void) { return failed; }
int game_room(void) { return at + 1; }

/* ---- a monkey, which presses anything, while a check is made that you are only ever where the rules let you be ---- */
static int monkeys, wrongs, played, stood;
static uint8_t beento[6][MAXCELLS];
void game_monkey(int seed) { monkeys = seed + 1; }
int game_wrongs(void) { return wrongs; }
void game_seen(int *frames, int *places) { *frames = played; *places = stood; }     /* how much of that was play, and in how many places (a cell, a way down) */
static void monkey(input *in) {
    static uint32_t s;
    static int left;
    static input hold;
    #define R_(n) ((s = s * 1103515245u + 12345u) >> 16) % (n)
    if(monkeys > 0) { s = monkeys * 7919; monkeys = -1; }
    if(--left < 0) {
        left = 5 + R_(40);
        memset(&hold, 0, sizeof hold);
        hold.walk = R_(4) ? 1 : -1;
        hold.side = R_(3) == 0 ? (float)(R_(3)) - 1 : 0;
        hold.turn = R_(2) ? (float)(R_(3)) - 1 : 0;
        hold.look = R_(6) == 0 ? (float)(R_(3)) - 1 : 0;
        if(R_(4) == 0) hold.walk = 0;
    }
    *in = hold;
    in->typed = -1;
    if(R_(12) == 0) in->press |= I_ACT;
    if(R_(400) == 0) in->press |= I_UNDO;
    if(R_(4000) == 0) in->press |= I_RESET;
}
static void check(void) {
    static uint16_t ok[MAXCELLS];
    static state of;
    static int room_ = -1;
    int c = cellnow();
    if(mode != M_PLAY) return;
    played++;
    if(c >= 0 && support && !beento[me.s.g][c]) { beento[me.s.g][c] = 1; stood++; }
    if(room_ != at || memcmp(&of, &safe.s, sizeof of)) {
        state s = safe.s;
        room_ = at;
        of = safe.s;
        rules_corners = 1;
        rules_reach(R, &s, ok);
    }
    if(c < 0) { for(int d = 0; d < 6; d++) for(int i = 0; i < MAXCELLS; i++) if(R->face[d][i] == F_SKY) return; }
    if(c < 0 || !rules_enter(R, &me.s, c) || (support && ok[c] == NOWHERE)) {
        if(wrongs++ < 5) plat_print("%2d WRONG: in cell %d, down %d, from cell %d, at %.1f %.1f %.1f\n", at + 1, c, me.s.g, safe.s.at, me.pos[0], me.pos[1], me.pos[2]);
        restore(&safe);
    }
}

static float bearing(const vec to) {                                /* how far to turn to face that way, along the floor */
    vec f, r, u, flat;
    looking(f, r, u, flat);
    return atan2f(dot(to, r), dot(to, flat));
}

static void bot(input *in, float dt) {
    static uint16_t prev[MAXCELLS];
    int c = cellnow(), goal, next;
    vec to, m, w;
    float a, dist;
    memset(in, 0, sizeof *in);
    in->typed = -1;
    if(clock_ - began > 90) { plat_print("%2d %-26s NOT DONE: %d turns of %d (cell %d, down %d, at %d %d %d, grounded %d, held up %d, wants %d)\n", at + 1, L.title, me.turns, L.par, c, me.s.g, (int)me.pos[0], (int)me.pos[1], (int)me.pos[2], grounded, support, me.turns < L.par ? L.way[me.turns] : -1); failed++; mode = M_OUT; since = clock_ - 9; return; }
    if(mode != M_PLAY || c < 0 || !grounded) return;
    step = me.turns;
    goal = step < L.par ? L.way[step] >> 3 : R->exit;
    me.s.at = c;
    rules_corners = 0;
    rules_reach(R, &me.s, prev);
    if(!support || prev[goal] == NOWHERE) { next = c; }
    else for(next = goal; next != c && prev[next] != c && prev[next] != next; next = prev[next]) {}
    if(next != c) {                                                 /* (where it falls to is reached by the cell beside this one) */
        int n0 = R->n[0], n1 = R->n[1], by = (me.s.g >> 1) == 0 ? 1 : (me.s.g >> 1) == 1 ? n0 : n0 * n1, side = R->n[me.s.g >> 1];
        next += (c / by % side - next / by % side) * by;
    }
    middle(next, m);
    for(int i = 0; i < 3; i++) to[i] = m[i] - me.pos[i];
    add(to, me.base[2], -dot(to, me.base[2]));
    dist = sqrtf(dot(to, to));
    if(c == goal && dist < 14) {                                    /* there: face the brass, or walk to the door */
        wayvec(step < L.par ? L.way[step] & 7 : R->exit_dir, w);
        a = bearing(w);
        me.yaw += clampf(a, -6 * dt, 6 * dt);
        me.pitch *= 1 - 5 * dt;
        if(fabsf(a) < 0.05f) { if(step < L.par) in->press = I_ACT; else in->walk = 1; }
        return;
    }
    if(c == goal && step == L.par) { wayvec(R->exit_dir, w); if(fabsf(bearing(w)) < 0.05f) { in->walk = 1; return; } }
    a = bearing(to);
    me.yaw += clampf(a, -6 * dt, 6 * dt);
    if(fabsf(a) < 0.25f) in->walk = dist < 30 ? 0.4f : 1;
}

/* ---- a frame ---- */
static void walk(const input *in, float dt) {
    vec f, r, u, flat, want = { 0, 0, 0 }, before;
    int g = me.s.g, c, hit, wasdown = grounded;
    float k, moved;
    looking(f, r, u, flat);
    if(grounded) {
        add(want, flat, in->walk);
        add(want, r, in->side);
        k = sqrtf(dot(want, want));
        for(int i = 0; i < 3; i++) want[i] *= SPEED / (k > 1 ? k : 1);
        k = clampf(dt * 11, 0, 1);
        for(int i = 0; i < 3; i++) hv[i] += (want[i] - hv[i]) * k;
    }
    else if((c = cellnow()) >= 0) {                                 /* falling: down the middle of the shaft */
        vec m;
        middle(c, m);
        for(int i = 0; i < 3; i++) hv[i] = i == g >> 1 ? 0 : clampf((m[i] - me.pos[i]) * 6, -120, 120);
    }
    copy(before, me.pos);
    for(int i = 0; i < 3; i++) if(i != g >> 1) {
        slide(i, hv[i] * dt);
        if(wasdown) {                                               /* (off the edge by the first way: down, not round a corner by the second) */
            vec p;
            copy(p, me.pos);
            p[g >> 1] += way[g][g >> 1] * 0.5f;
            if(!blocked(p)) break;
        }
    }
    vfall = clampf(vfall + DROP * dt, 0, 1000);
    hit = slide(g >> 1, way[g][g >> 1] * vfall * dt);
    if(hit) {
        if(!wasdown && vfall > 150) { eng_sound("land", NULL, clampf(vfall / 700, 0.2f, 1)); dip = clampf(vfall / 50, 0, 14); }
        vfall = 0;
    }
    grounded = hit;
    c = cellnow();
    support = grounded && c >= 0 && rules_stands(R, &me.s, c);
    if(c >= 0) me.s.at = c;
    moved = 0;
    for(int i = 0; i < 3; i++) if(i != g >> 1) moved += (me.pos[i] - before[i]) * (me.pos[i] - before[i]);
    moved = sqrtf(moved);
    if(grounded) {
        walked += moved;
        sway += (clampf(moved / (SPEED * dt + 1e-6f), 0, 1) - sway) * clampf(dt * 8, 0, 1);
        if(walked > 62) { char s[8]; walked = 0; sprintf(s, "step%d", 1 + (rnd() & 3)); eng_sound(s, NULL, 0.5f); }
    }
    if(!grounded && c < 0) {                                        /* out into the sky */
        float out = g & 1 ? -me.pos[g >> 1] : me.pos[g >> 1] - R->n[g >> 1] * CELL;
        if(out > 24) { eng_sound("fall", NULL, 1); enter(M_FALLEN); }
    }
}

int game_frame(double now, float dt, input *in, int draw) {
    vec f, r, u, flat, eye, push = { 0, 0, 0 }, old;
    int aim = 0, d;
    float t;
    if(dt > 0.05f) dt = 0.05f;
    clock_ = now;
    eng_time(now, dt);
    copy(old, hv);
    if(monkeys) { monkey(in); check(); }
    else if(autofrom >= 0) bot(in, dt);
    if(menu) { menu_input(in); in->press = 0; in->walk = in->side = in->turn = in->look = in->mx = in->my = 0; }
    if(leaving) return 0;
    if(!menu && mode != M_TITLE) {
        if(in->press & I_ESC) { open_menu(N_PAUSE); in->press = 0; }
        if(in->press & I_LEVEL) { open_menu(N_ROOMS); pick = at; in->press = 0; }
        if(mode != M_OUT && mode != M_TURN) {
            float s = 0.0010f * (0.4f + keep.sens * 0.35f), dy = in->turn * 2.6f * dt + in->mx * s;
            me.yaw = fmodf(me.yaw + dy, 6.2831853f);
            me.pitch = clampf(me.pitch + in->look * 1.8f * dt - in->my * s * (keep.invert ? -1 : 1), -1.45f, 1.45f);
            looking(f, r, u, flat);
            add(push, r, dy / (dt + 1e-6f) * 1.6f);
        }
        if((in->press & I_UNDO) && mode != M_OUT) {
            if(nundo) { restore(&undo[--nundo]); fade = 0.4f; eng_sound("undo", NULL, 1); }
            else say("Nothing to undo", 1.5f);
        }
        if((in->press & I_RESET) && mode != M_OUT) begin(at);
    }
    if(!menu || mode == M_TITLE) switch(mode) {
        case M_PLAY:
            walk(in, dt);
            for(int i = 0; i < 3; i++) push[i] += (hv[i] - old[i]) / (dt + 1e-6f) * 0.012f;
            if(mode != M_PLAY) break;
            d = aimed();
            aim = d >= 0 && R->face[d][cellnow()] == F_BRASS;
            if(in->press & I_ACT) turn();
            else if(rules_won(R, &me.s) && support) {               /* at the door, the right way up */
                vec w, m;
                wayvec(R->exit_dir, w);
                middle(R->exit, m);
                if((dot(me.pos, w) - dot(m, w)) > 12) {
                    eng_sound("out", NULL, 1);
                    if(keep.best[at] == 0 || me.turns < keep.best[at]) keep.best[at] = me.turns ? me.turns : 1;
                    if(keep.open < at + 2) keep.open = at + 2;
                    if(autofrom < 0) store();
                    else {
                        int ok = me.turns == L.par;
                        plat_print("%2d %-26s %2d turns, %s\n", at + 1, L.title, me.turns, ok ? "ok" : "WRONG");
                        failed += !ok;
                    }
                    enter(M_OUT);
                }
            }
            else if(cellnow() == R->exit && me.s.g != R->exit_g && at < 5 && clock_ > noteuntil && support) say("The way out must stand upright", 2);
            break;
        case M_TURN:
            if(now - since >= TURNS) { grounded = support = 1; ticks = 0; fell = 0; settled = 0; memcpy(was, me.s.block, sizeof was); memset(moving, 0, sizeof moving); enter(M_SETTLE); }
            break;
        case M_SETTLE:                                              /* each block a cell at a time, faster as it goes */
            fell += dt;
            while(!settled && 0.5f * 13 * fell * fell >= ticks) { if(blocktick()) ticks++; else settled = 1; }
            if(settled) {
                memcpy(was, me.s.block, sizeof was);
                memset(moving, 0, sizeof moving);
                safe = me;
                enter(M_PLAY);
            }
            break;
        case M_FALLEN:
            fade = clampf((float)(now - since) * 2.2f, 0, 1);
            me.pitch += dt * 0.6f;
            if(now - since > 0.7) { restore(&safe); fade = 1; }
            break;
        case M_OUT:
            fade = clampf((float)(now - since) * 1.6f, 0, 1);
            if(now - since > 1.1) {
                if(autofrom >= 0) { if(at >= autoto) return 0; began = clock_; step = 0; begin(at + 1); }
                else if(at + 1 < nrooms) begin(at + 1);
                else { begin(-1); open_menu(N_END); }
                return 1;
            }
            break;
    }
    if(mode != M_FALLEN && mode != M_OUT) fade = clampf(fade - dt * 2.4f, 0, 1);
    if(!draw) return 1;

    /* where the eye is */
    looking(f, r, u, flat);
    copy(eye, me.pos);
    dip -= dip * clampf(dt * 9, 0, 1);
    shake -= shake * clampf(dt * 7, 0, 1);
    add(eye, me.base[2], EYES + sinf(walked / 62 * 3.14159f) * 1.6f * sway - dip + shake * 1.6f * sinf((float)now * 70));
    if(mode == M_TURN) {
        vec b[3];
        t = clampf((float)(now - since) / TURNS, 0, 1);
        t = t * t * (3 - 2 * t);
        for(int i = 0; i < 3; i++) { copy(b[i], me.base[i]); rotated(from[i], gfrom, me.s.g, t * 1.5707963f, me.base[i]); }
        looking(f, r, u, flat);
        for(int i = 0; i < 3; i++) { copy(me.base[i], b[i]); eye[i] = eye0[i] + (eye1[i] - eye0[i]) * t; }
    }
    if(mode == M_TITLE) {                                           /* round the name, and now and then the world leans over */
        float a = (float)now * 0.16f, lean = (float)fmod(now, 24.0) / 24, s = lean > 0.88f ? (lean - 0.88f) / 0.12f : 0;
        vec m = { R->n[0] * CELL / 2.0f, R->n[1] * CELL / 2.0f, R->n[2] * CELL / 2.0f + 10 };
        s = s * s * (3 - 2 * s) * 6.2831853f;
        eye[0] = m[0] + sinf(a) * 170; eye[1] = m[1] - 375 + cosf(a) * 30; eye[2] = m[2] + 20 + sinf(a * 1.7f) * 50;
        for(int i = 0; i < 3; i++) f[i] = m[i] - eye[i];
        f[2] -= 40;
        unit(f);
        u[0] = sinf(s); u[1] = 0; u[2] = cosf(s);
        cross(f, u, r); unit(r); cross(r, f, u);
        copy(bobdir, (vec){ 0, 0, -1 });
    }

    /* what there is to see */
    for(int i = 0; i < L.nthing; i++) {
        const thing *h = &L.things[i];
        vec p, w;
        if(h->type == T_BLOCK) {
            int b = h->index, to = me.s.block[b], go = R->kind[b] == B_STONE ? me.s.g : me.s.g ^ 1, c = to;
            float k = 1;
            if(mode == M_SETTLE && moving[b]) k = clampf(0.5f * 13 * fell * fell - (ticks - 1), 0, 1);
            if(to == NOWHERE) { if(!moving[b] || mode != M_SETTLE) continue; c = was[b]; middle(c, p); wayvec(go, w); add(p, w, k * CELL); }
            else { middle(to, p); if(moving[b]) { wayvec(go, w); add(p, w, (k - 1) * CELL); } }
            for(int s = 0; s < 6; s++) {
                int a = L.light[moving[b] ? was[b] : c][s], z = L.light[c][s];
                eng_style(1 + b * 6 + s, (int)(a + (z - a) * k) + 2);
            }
            eng_brush(h->model, p, 0);
            eng_light(p, 128, 1);
        }
        else if(h->type == T_GATE) {
            float want = rules_gateopen(R, &me.s, h->cell);
            slid[i] += clampf(want - slid[i], -dt * 2.6f, dt * 2.6f);
            middle(h->cell, p);
            wayvec(h->dir, w);
            add(p, w, slid[i] * 90);
            eng_brush(h->model, p, want > 0);
        }
        else {
            slid[i] += clampf(held[h->letter] - slid[i], -dt * 5, dt * 5);
            middle(h->cell, p);
            wayvec(h->dir, w);
            add(p, w, 48 + 1 + slid[i] * 3 - 1);
            eng_brush(h->model, p, held[h->letter]);
        }
    }
    if(mode != M_TITLE) {
        vec p, w, cam, m;
        float x, y, z, k;
        int c = cellnow();
        wayvec(R->exit_dir, w);
        middle(R->exit, m);
        if(me.s.g == R->exit_g && (rnd() & 3) == 0) {               /* motes at the door, when it is the right way up */
            vec q, up;
            copy(q, m);
            add(q, w, 34);
            for(int i = 0; i < 3; i++) if(i != R->exit_dir >> 1) q[i] += (rnd() % 100 - 50) * 0.5f;
            wayvec(me.s.g ^ 1, up);
            for(int i = 0; i < 3; i++) up[i] *= 2.5f;
            eng_dust(q, up, 224 + 3, 1);
        }
        if(aim && c >= 0) { d = aimed(); wayvec(d, w); middle(c, p); add(p, w, 22); eng_light(p, 88, 0); }
        swing(dt, push);
        /* the string is held at the top right; the bob is kept off your face when you look up */
        copy(cam, bobdir);
        x = dot(cam, r); y = dot(cam, u); z = dot(cam, f);
        x = clampf(x, -0.5f, 0.3f);
        z = clampf(z, -0.18f, 0.55f);
        k = 1 / sqrtf(x * x + y * y + z * z + 1e-6f);
        if(x * x + y * y < 0.05f) { y -= 0.3f; k = 1 / sqrtf(x * x + y * y + z * z); }
        for(int i = 0; i < 3; i++) cam[i] = (r[i] * x + u[i] * y + f[i] * z) * k;
        copy(p, eye);
        add(p, f, 15); add(p, r, 9.2f); add(p, u, 11.6f);
        eng_bob(p, cam, c >= 0 ? 60 + (L.light[c][me.s.g ^ 1] + L.light[c][me.s.g]) / 4 : 120);
    }
    wayvec(me.s.g, flat);
    eng_gravity(flat);
    eng_render(eye, f, r, u);
    eng_hear(eye, f, r, u);
    if(mode != M_TITLE && !menu) hud(aim);
    if(fade > 0) whiten(fade);
    if(menu) menu_draw();
    return 1;
}

int game_init(void) {
    static const char *const load[] = { "step1", "step2", "step3", "step4", "turn", "thud1", "thud2", "cork", "gate", "padon", "padoff", "no", "fall", "land", "out", "undo", "tick", "air1", "air2", "air3", 0 };
    int size, n = 0;
    const uint8_t *s = eng_file("maps/list.txt", &size);
    uint32_t magic = keep.magic;
    font = eng_file("gfx/font.lmp", NULL);
    whites = eng_file("gfx/white.lmp", NULL);
    if(!s || !font || !whites) return 0;
    for(int i = 0; i < size; i++) {
        if(s[i] == '\n') { if(n) nrooms++; n = 0; if(nrooms == MAXROOMS) break; }       /* a name, and the fewest turns */
        else if(s[i] == ' ') pars[nrooms] = atoi((const char *)s + i);
        else if(s[i] > ' ' && n < 11 && pars[nrooms] == 0) names[nrooms][n++] = s[i];
    }
    if(plat_load("plumb.sav", &keep, sizeof keep) != sizeof keep || keep.magic != magic) {
        memset(&keep, 0, sizeof keep);
        keep.magic = magic; keep.open = 1; keep.sound = 7; keep.sens = 4;
    }
    eng_volume(0);
    for(int i = 0; load[i]; i++) eng_sound(load[i], NULL, 0);
    eng_volume(keep.sound / 10.0f);
    begin(-1);
    open_menu(N_MAIN);
    return nrooms;
}
