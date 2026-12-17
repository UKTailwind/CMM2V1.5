/* gfx.c: drawing (gfx.h). MIT License, as cmm2img.h. */
#include "gfx.h"
#include "plat.h"
#include <stdlib.h>
#include <string.h>

uint8_t *fb;
static int clip0, clip1;
static uint32_t colour[256];
static int ncolours, newcolours;

static uint32_t last = 0xFFFFFFFF;
static uint8_t  lasti;
static uint8_t near_ink(uint32_t rgb, int enough) {     /* the palette's entry for a colour: its own, or one that near, or, when
                                                           the palette is full, the nearest */
    if(rgb == last) return lasti;
    int best = 0, least = 1 << 30;
    for(int i = 0; i < ncolours; i++) {
        if(colour[i] == rgb) { last = rgb; return lasti = i; }
        int r = (int)(colour[i] >> 16) - (int)(rgb >> 16), g = (int)(colour[i] >> 8 & 255) - (int)(rgb >> 8 & 255), b = (int)(colour[i] & 255) - (int)(rgb & 255);
        int d = 3 * r * r + 5 * g * g + 2 * b * b;
        if(d < least) { least = d; best = i; }
    }
    if(ncolours < 256 && least > enough) { colour[best = ncolours++] = rgb; newcolours = 1; }
    last = rgb;
    return lasti = best;
}
static uint8_t ink(uint32_t rgb) { return near_ink(rgb, 12); }
static uint8_t blend(uint32_t rgb) { return near_ink(rgb, 100); }      /* (the edge of a letter: three parts in 255 are not seen) */
void gfx_afresh(void) { if(ncolours > 250) { ncolours = 0; last = 0xFFFFFFFF; ink(0); } }

static uint32_t mix(uint32_t a, uint32_t b, int n) {    /* n fifteenths of a over b */
    uint32_t r = ((a >> 16) * n + (b >> 16) * (15 - n)) / 15, g = ((a >> 8 & 255) * n + (b >> 8 & 255) * (15 - n)) / 15;
    return r << 16 | g << 8 | ((a & 255) * n + (b & 255) * (15 - n)) / 15;
}

/* ---- what has changed: a few rectangles, joined when they run out ---- */
#define RECTS 24
static struct { int x0, y0, x1, y1; } rect[RECTS];
static int nrects;

void gfx_dirty(int x, int y, int w, int h) {
    int x1 = x + w, y1 = y + h, best = 0, least = 1 << 30;
    if(x < 0) x = 0;
    if(y < 0) y = 0;
    if(x1 > W) x1 = W;
    if(y1 > H) y1 = H;
    if(x1 <= x || y1 <= y) return;
    for(int i = 0; i < nrects; i++) {
        int a0 = x < rect[i].x0 ? x : rect[i].x0, b0 = y < rect[i].y0 ? y : rect[i].y0, a1 = x1 > rect[i].x1 ? x1 : rect[i].x1, b1 = y1 > rect[i].y1 ? y1 : rect[i].y1;
        int more = (a1 - a0) * (b1 - b0) - (rect[i].x1 - rect[i].x0) * (rect[i].y1 - rect[i].y0);
        if(more < least) { least = more; best = i; }
    }
    if(nrects == RECTS || (nrects && least < (x1 - x) * (y1 - y) + 400)) {
        if(x < rect[best].x0) rect[best].x0 = x;
        if(y < rect[best].y0) rect[best].y0 = y;
        if(x1 > rect[best].x1) rect[best].x1 = x1;
        if(y1 > rect[best].y1) rect[best].y1 = y1;
        return;
    }
    rect[nrects].x0 = x; rect[nrects].y0 = y; rect[nrects].x1 = x1; rect[nrects++].y1 = y1;
}

int gfx_start(void) {
    fb = calloc(1, (size_t)W * H + 64);
    if(fb) fb = (uint8_t *)(((uintptr_t)fb + 31) & ~(uintptr_t)31);
    ncolours = nrects = 0;
    clip0 = 0; clip1 = W;
    ink(0);
    return fb ? 0 : -1;
}

void gfx_clip(int x0, int x1) { clip0 = x0 < 0 ? 0 : x0; clip1 = x1 > W ? W : x1; }

void gfx_box(int x, int y, int w, int h, uint32_t rgb) {
    uint8_t c = ink(rgb);
    if(x < clip0) { w += x - clip0; x = clip0; }
    if(y < 0) { h += y; y = 0; }
    if(x + w > clip1) w = clip1 - x;
    if(y + h > H) h = H - y;
    if(w <= 0 || h <= 0) return;
    for(int i = 0; i < h; i++) memset(fb + (y + i) * W + x, c, w);
    gfx_dirty(x, y, w, h);
}

void gfx_round(int x, int y, int w, int h, int r, uint32_t rgb, uint32_t behind) {
    gfx_box(x, y, w, h, rgb);
    if(x < 0 || y < 0 || x + w > W || y + h > H || w < 2 * r || h < 2 * r) return;   /* (no corners to round) */
    for(int j = 0; j < r; j++) for(int i = 0; i < r; i++) {    /* each corner pixel by how much of it is inside (4 x 4) */
        int in = 0;
        for(int k = 0; k < 16; k++) {
            int dx = 8 * r - (8 * i + 2 * (k & 3) + 1), dy = 8 * r - (8 * j + 2 * (k >> 2) + 1);
            if(dx * dx + dy * dy <= 64 * r * r) in++;
        }
        if(in == 16) continue;
        uint8_t c = blend(in < 3 ? behind : in > 13 ? rgb : mix(rgb, behind, in < 8 ? 5 : 10));
        fb[(y + j) * W + x + i] = fb[(y + j) * W + x + w - 1 - i] = fb[(y + h - 1 - j) * W + x + i] = fb[(y + h - 1 - j) * W + x + w - 1 - i] = c;
    }
}

void gfx_frame(int x, int y, int w, int h, int t, uint32_t rgb) {
    gfx_box(x, y, w, t, rgb); gfx_box(x, y + h - t, w, t, rgb);
    gfx_box(x, y, t, h, rgb); gfx_box(x + w - t, y, t, h, rgb);
}

int gfx_width(const font_t *f, const char *s) {
    int w = 0;
    for(; *s; s++) if((uint8_t)*s >= 32 && (uint8_t)*s < 32 + GLYPHS) w += f->glyph[(uint8_t)*s - 32].width;
    return w;
}

void gfx_text(const font_t *f, int x, int y, const char *s, uint32_t rgb, uint32_t behind) {
    uint8_t shade[16];
    int x0 = x;
    for(int i = 0; i < 16; i++) shade[i] = blend(i < 2 ? behind : i > 13 ? rgb : mix(rgb, behind, i < 5 ? 4 : i < 8 ? 7 : i < 11 ? 10 : 13));
    for(; *s; s++) {
        uint8_t ch = *s;
        if(ch < 32 || ch >= 32 + GLYPHS) continue;
        const glyph_t *g = &f->glyph[ch - 32];
        const uint8_t *b = f->bits + g->at;
        for(int j = 0; j < g->h; j++) for(int i = 0; i < g->w; i++) {
            int n = j * g->w + i, a = n & 1 ? b[n >> 1] >> 4 : b[n >> 1] & 15, px = x + g->left + i, py = y + g->top + j;
            if(a > 1 && px >= clip0 && px < clip1 && py >= 0 && py < H) fb[py * W + px] = shade[a];
        }
        x += g->width;
    }
    if(x0 < clip0) x0 = clip0;
    gfx_dirty(x0 - 1, y, (x < clip1 ? x : clip1) - x0 + 2, f->height);
}

/* ---- to the screen ---- */
static const char *const arrow[] = {                    /* the pointer: # white, . its black edge */
    "..          ", ".#.         ", ".##.        ", ".###.       ", ".####.      ", ".#####.     ", ".######.    ", ".#######.   ",
    ".########.  ", ".#########. ", ".##########.", ".######.....", ".###.##.    ", ".##. .##.   ", ".#.  .##.   ", "..    .##.  ", "      .##.  ", "       ..   "};
#define AW 12
#define AH 18
static int shown_x = -1, shown_y;

static void copy(int x, int y, int w, int h) {
    w += x & 1; x &= ~1; w = (w + 1) & ~1; h += y & 1; y &= ~1; h = (h + 1) & ~1;
    if(x + w > W) w = W - x;
    if(y + h > H) h = H - y;
    if(w > 0 && h > 0) plat_copy(fb + y * W + x, W, x, y, w, h);
}

/* the pointer is an arrow, or in a demonstration a finger: a ring, filled as it presses */
#define FD 42
static int look, shown_look;
void gfx_finger(int l) { look = l; }
static int dot_of(int i, int j, uint8_t white, uint8_t black, uint8_t gold) {      /* its colour there, or -1 */
    if(!look) return i >= AW || j >= AH || arrow[j][i] == ' ' ? -1 : arrow[j][i] == '#' ? white : black;
    const int x = 2 * i - FD + 1, y = 2 * j - FD + 1, d = (x * x + y * y) / 4;
    return d > 20 * 20 ? -1 : d > 18 * 18 ? black : d > 13 * 13 || look == 2 ? gold : d > 11 * 11 ? black : -1;
}

void gfx_show(int px, int py) {
    static uint8_t under[4][(FD + 4) * (FD + 4)] __attribute__((aligned(32)));
    static int turn, sw, sh;
    const int pw = look ? FD : AW, ph = look ? FD : AH;
    if(px >= 0 && look) { px = px > FD / 2 ? px - FD / 2 : 0; py = py > FD / 2 ? py - FD / 2 : 0; }     /* (its middle is where it points) */
    int again = px != shown_x || look != shown_look || (px >= 0 && py != shown_y);
    if(newcolours) {
        static uint8_t rgb[768];
        for(int i = 0; i < 256; i++) { rgb[3 * i] = colour[i] >> 16; rgb[3 * i + 1] = colour[i] >> 8; rgb[3 * i + 2] = colour[i]; }
        plat_palette(rgb);
        newcolours = 0;
    }
    if(shown_x >= 0 && again) gfx_dirty(shown_x, shown_y, sw, sh);
    for(int i = 0; i < nrects; i++) {
        if(px >= 0 && rect[i].x0 < px + pw + 2 && rect[i].x1 > px - 2 && rect[i].y0 < py + ph + 2 && rect[i].y1 > py - 2) again = 1;
        copy(rect[i].x0, rect[i].y0, rect[i].x1 - rect[i].x0, rect[i].y1 - rect[i].y0);
    }
    nrects = 0;
    const int strays = plat_strays();                   /* (a few lines again each time, down the screen and round) */
    if(strays) {
        static int line;
        copy(0, line, W, strays);
        if(px >= 0 && line < py + ph + 2 && line + strays > py - 2) again = 1;
        line = line + strays >= H ? 0 : line + strays;
    }
    if(px >= 0 && again) {                              /* the pointer over a copy of what is under it */
        uint8_t *u = under[turn++ & 3], white = ink(0xFFFFFF), black = ink(0), gold = ink(0xF3B431);
        int x = px & ~1, y = py & ~1, w = pw + 2, h = ph + 2;
        if(x + w > W) w = W - x;
        if(y + h > H) h = H - y;
        for(int j = 0; j < h; j++) memcpy(u + j * (FD + 4), fb + (y + j) * W + x, w);
        for(int j = 0; j < ph; j++) for(int i = 0; i < pw; i++) {
            const int a = px - x + i, b = py - y + j, c = dot_of(i, j, white, black, gold);
            if(c >= 0 && a < w && b < h) u[b * (FD + 4) + a] = c;
        }
        if(w > 0 && h > 0) plat_copy(u, FD + 4, x, y, w, h);
    }
    shown_x = px; shown_y = py; shown_look = look;
    sw = pw; sh = ph;
}
