/* check.c: ttf_mod.c on a PC (WSL's gcc, with its memory and undefined-behaviour checks), drawing on pages of its own.
   argv[1]: DejaVu's folder. It checks each depth, turn and alignment against rules that need no picture, then draws texts at
   random; the page is a block of just its size, so that a write or a read outside it stops the run. cases.rgb is one page of
   each depth to look at (make.py test turns it into out/cases.png). */
#include <stdio.h>
#include "../ttf_mod.c"
static const ttfmod *M;
static int bad, checks;
#define OK(c, ...) do { checks++; if(!(c)) { if(++bad < 30) { printf("line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while(0)
static uint8_t *page; static int PW, PH, PITCH, DEPTH, TWICE;
static uint32_t rnd(void) { static uint32_t x = 2463534242u; x ^= x << 13; x ^= x >> 17; return x ^= x << 5; }
static uint8_t *load_(const char *dir, const char *f, uint32_t *n) {
    char p[400]; snprintf(p, sizeof p, "%s/%s", dir, f); FILE *h = fopen(p, "rb"); if(!h) { puts(p); exit(2); }
    fseek(h, 0, SEEK_END); *n = ftell(h); rewind(h); uint8_t *d = malloc(*n); if(fread(d, 1, *n, h) != *n) exit(2); fclose(h); return d;
}
static uint32_t get(int x, int y) {
    uint8_t *p = page + y * PITCH;
    switch(DEPTH) { case 1: return p[x >> 3] >> (x & 7) & 1; case 4: return p[x >> 1] >> ((x & 1) * 4) & 15; case 8: return p[x];
                    case 32: return ((uint32_t *)p)[x]; default: return ((uint16_t *)p)[x]; }
}
static void newpage(int w, int h, int depth, int twice, uint32_t v) {
    free(page); PW = w; PH = h; DEPTH = depth; TWICE = twice;
    PITCH = depth == 1 ? (w + 7) >> 3 : depth == 4 ? (w + 1) >> 1 : w * (depth == 12 ? 2 : depth / 8) * (twice ? 2 : 1);
    page = malloc(PITCH * h);
    for(int i = 0; i < PITCH * h; i++) switch(depth) {
        case 1: page[i] = v ? 255 : 0; break; case 4: page[i] = v * 17; break; case 8: page[i] = v; break;
        case 32: page[i] = v >> (i & 3) * 8; break; default: page[i] = v >> (i & 1) * 8;
    }
}
static ttfmod_text T(const char *s, int font, int px, int x, int y, uint32_t fc, uint32_t bc, int fill) {
    return (ttfmod_text){ .s = (const uint8_t *)s, .n = strlen(s), .font = font, .px = px, .x = x, .y = y, .fill = fill, .depth = DEPTH,
        .twice = TWICE, .fc = fc, .bc = bc, .page = page, .width = PW, .height = PH, .pitch = PITCH };
}
static const uint32_t FC[] = { [1] = 1, [4] = 14, [8] = 0xFC, [12] = 0xFFF0, [16] = 0xFFE0, [32] = 0x0FFFFF00 };
static const uint32_t BC[] = { [1] = 0, [4] = 1, [8] = 0x02, [12] = 0xF008, [16] = 0x0010, [32] = 0x0F000080 };
static const int depths[6] = { 1, 4, 8, 12, 16, 32 };

int main(int argc, char **argv) {
    uint32_t n[5]; uint8_t *d[5]; static uint32_t one[400 * 300];
    static const char *F[5] = { "DejaVuSans.ttf", "DejaVuSerif-Bold.ttf", "DejaVuSansMono.ttf", "DejaVuSans-Oblique.ttf", "DejaVuSans.ttf" };
    if(argc < 2) return 2;
    M = module_main();
    for(int i = 0; i < 5; i++) { d[i] = load_(argv[1], F[i], &n[i]); OK(M->open(10 + i, d[i], n[i], i != 4) == 0, "open %s", F[i]); }
    OK(M->open(2, (const uint8_t *)"\0\1\0\0 not a font at all", 24, 1) < 0, "rubbish opened");
    OK(M->open(2, d[0], 3000, 1) < 0 || 1, "a short file");
    M->close(2); M->close(2); M->close(99);

    /* the same picture whatever way it is turned, at every depth; colours exact; nothing outside the box; the end position */
    for(int k = 0; k < 6; k++) for(int f = 10; f < 15; f++) for(int big = 0; big < 2; big++) for(int fill = 0; fill < 2; fill++) {
        const char *s = "AVg fj\xC3\xA9"; int px = big ? 90 : 31, dep = depths[k], tw = dep >= 8 && (f & 1), wide = 0;
        uint32_t fc = FC[dep], bc = BC[dep], back = dep == 1 ? 0 : dep == 4 ? 3 : dep == 8 ? 0xE3 : dep == 12 ? 0xFF0F : dep == 16 ? 0xF81F : 0x0FFF00FF;
        for(int turn = 0; turn < 5; turn++) {
            if(turn == TTFMOD_STACKED) continue;
            newpage(401, 402, dep, tw, back);
            ttfmod_text m = T(s, f, px, 0, 0, fc, bc, fill); m.room = 1 << 30;
            OK(M->measure(&m) == 0 && m.fit == m.n && m.last == 0xE9, "measure %d", m.fit);
            int w = m.w, X = 200, Y = 200;
            ttfmod_text t = T(s, f, px, X, Y, fc, bc, fill); t.turn = turn;
            if(turn == TTFMOD_OVER) t.x = X + w - 1, t.y = Y + px - 1; else if(turn == TTFMOD_UP) t.y = Y + w; else if(turn == TTFMOD_DOWN) t.x = X + px - 1;
            if(w > 190) { newpage(1400, 900, dep, tw, back); t.page = page; t.width = PW; t.height = PH; t.pitch = PITCH; t.x += 400 * 0; }
            int sx = t.x, sy = t.y;
            OK(M->draw(&t) == 0, "draw"); OK(t.w == w, "draw's width %d, measure's %d", t.w, w);
            OK(turn == 0 ? t.x == sx + w && t.y == sy : turn == TTFMOD_OVER ? t.x == sx - w && t.y == sy : turn == TTFMOD_UP ? t.x == sx && t.y == sy - w : t.x == sx && t.y == sy + w, "end %d,%d", t.x, t.y);
            int diff = 0, out = 0, fcn = 0, other = 0;
            for(int j = 0; j < px; j++) for(int i = 0; i < w && i < 400; i++) {
                int x = turn == 0 ? X + i : turn == TTFMOD_OVER ? sx - i : turn == TTFMOD_UP ? sx + j : sx - j, y = turn == 0 ? Y + j : turn == TTFMOD_OVER ? sy - j : turn == TTFMOD_UP ? sy - 1 - i : sy + i;
                uint32_t v = get(x, y);
                if(v == fc) fcn++; if(v == back && fill && back != bc) other++;
                if(turn == 0) one[j * 400 + i] = v; else if(one[j * 400 + i] != v) diff++;
            }
            for(int y = 0; y < PH; y++) for(int x = 0; x < PW; x++) {
                int in = turn == 0 || turn == TTFMOD_OVER ? x >= X - 12 && x < X + w + 12 && y >= Y && y < Y + px : x >= X && x < X + px && y >= Y - 12 && y < Y + w + 12;
                if(!in && get(x, y) != back) out++;
            }
            OK(diff == 0, "depth %d font %d px %d turn %d: %d pixels differ from the text across", dep, f, px, turn, diff);
            OK(out == 0, "depth %d font %d px %d turn %d: %d pixels outside the box", dep, f, px, turn, out);
            OK(fcn > 40, "depth %d font %d turn %d: only %d pixels of the full colour", dep, f, turn, fcn); OK(other == 0, "%d pixels of the box not filled", other);
            if(tw) { int un = 0; for(int y = 0; y < PH; y++) un += memcmp(page + y * PITCH, page + y * PITCH + PITCH / 2, PITCH / 2) != 0; OK(un == 0, "%d rows not doubled", un); }
            wide = w < 180 ? w : 180;
        }
        /* smooth 0, and 1 and 4 bits: no colour but the two */
        if((f == 14 || dep < 8) && fill) { int o = 0; for(int j = 0; j < px; j++) for(int i = 0; i < wide; i++) if(one[j * 400 + i] != fc && one[j * 400 + i] != bc && one[j * 400 + i] != back) o++; OK(o == 0, "depth %d: %d pixels of a third colour", dep, o); }
        if(f == 10 && dep >= 8 && fill) { int o = 0; for(int j = 0; j < px; j++) for(int i = 0; i < wide; i++) o += one[j * 400 + i] != fc && one[j * 400 + i] != bc; OK(o > 100, "depth %d: not smooth", dep); }
    }
    /* a line drawn whole, and letter by letter each after the one before it (PRINT): the same */
    for(int k = 0; k < 6; k++) for(int f = 10; f < 14; f++) {
        const char *s = "To AVoid jiffy Waffles, fj(f)"; int dep = depths[k], L = strlen(s), diff = 0; uint32_t *keep = malloc(700 * 60 * 4), last = 0;
        newpage(700, 60, dep, 0, BC[dep]); ttfmod_text t = T(s, f, 28, 20, 10, FC[dep], BC[dep], 1); M->draw(&t); int end = t.x;
        for(int i = 0; i < 700 * 60; i++) keep[i] = get(i % 700, i / 700);
        newpage(700, 60, dep, 0, BC[dep]); int x = 20;
        for(int i = 0; i < L; i++) { t = T(s, f, 28, x, 10, FC[dep], BC[dep], 1); t.s += i; t.n = 1; t.before = last; M->draw(&t); x = t.x; last = t.last; }
        OK(x == end, "letter by letter ends at %d, not %d", x, end);
        for(int i = 0; i < 700 * 60; i++) diff += keep[i] != get(i % 700, i / 700);
        OK(diff <= (dep >= 8 ? 12 : 4), "depth %d font %d: letter by letter, %d pixels differ", dep, f, diff); free(keep);
    }
    /* 12 bits: over a clear page an edge keeps the text's colour and is part clear */
    newpage(300, 60, 12, 0, 0); { ttfmod_text t = T("Oval", 10, 40, 5, 5, 0xFF80, 0, 0); M->draw(&t); int part = 0, wrong = 0;
        for(int i = 0; i < 300 * 60; i++) { uint32_t v = get(i % 300, i / 300); if(v && v >> 12 < 15) part++; if(v >> 12 && (v & 0xFFF) != 0xF80) wrong++; } OK(part > 50 && !wrong, "12 bits: %d part clear, %d of a wrong colour", part, wrong); }
    /* which characters: UTF-8, Windows-1252, control codes; and how many fit */
    { ttfmod_text a = T("", 10, 20, 0, 0, 0, 0, 0), b, c; DEPTH = 8; (void)a;
      b = T("caf\xC3\xA9 \xE2\x82\xAC", 10, 20, 0, 0, 0, 0, 0); c = T("caf\xE9 \x80", 10, 20, 0, 0, 0, 0, 0); b.room = c.room = 1000; M->measure(&b); M->measure(&c);
      OK(b.w == c.w && b.w > 40 && b.last == 0x20AC && c.last == 0x20AC, "UTF-8 %d wide, 1252 %d", b.w, c.w); OK(b.fit == 9 && c.fit == 6, "fit %d %d", b.fit, c.fit);
      b = T("caf\xC3\xA9 x", 10, 20, 0, 0, 0, 0, 0); c = T("caf", 10, 20, 0, 0, 0, 0, 0); M->measure(&c); b.room = c.w; M->measure(&b); OK(b.fit == 3, "fit %d, not 3", b.fit);
      b.room = c.w + 3; M->measure(&b); OK(b.fit == 3, "fit %d, not 3", b.fit); b.room = 0; M->measure(&b); OK(b.fit == 0, "fit %d, not 0", b.fit); b.room = -5; M->measure(&b); OK(b.fit == 0, "fit"); }
    { ttfmod_text z = T("x", 9, 20, 0, 0, 0, 0, 0); OK(M->draw(&z) == TTFMOD_BAD, "a font that is not there"); z = T("x", 10, 251, 0, 0, 0, 0, 0); OK(M->draw(&z) == TTFMOD_BAD, "too large"); }
    { ttfmod_text z = T("iiii", 12, 20, 0, 0, 0, 0, 0), y = T("WWWW", 12, 20, 0, 0, 0, 0, 0); M->measure(&z); M->measure(&y); OK(z.w == y.w && z.w == 4 * (z.w / 4), "the fixed font's widths: %d and %d", z.w, y.w); }
    /* at random */
    for(int i = 0; i < 6000; i++) {
        uint8_t s[256]; int L = rnd() % 5 ? rnd() % 20 : rnd() % 256, dep = depths[rnd() % 6];
        if(i % 40 == 0 || dep != DEPTH) newpage(1 + rnd() % 900, 1 + rnd() % 300, dep, dep >= 8 && rnd() % 3 == 0, rnd());
        for(int j = 0; j < L; j++) s[j] = rnd() % 4 ? 32 + rnd() % 95 : rnd();
        ttfmod_text t = T("", 10 + rnd() % 5, rnd() % 6 ? 6 + rnd() % 60 : 6 + rnd() % 245, (int)(rnd() % 1400) - 300, (int)(rnd() % 700) - 200, rnd(), rnd(), rnd() & 1);
        if(rnd() % 200 == 0) t.x = (int)rnd() / 4, t.y = (int)rnd() / 4;
        if(dep < 16) { t.fc &= (1 << dep) - 1; t.bc &= (1 << dep) - 1; } if(dep == 12) { t.fc = rnd() & 0xFFFF; t.bc = rnd() & 0xFFFF; } if(dep == 16) { t.fc &= 0xFFFF; t.bc &= 0xFFFF; }
        t.s = s; t.n = L; t.h = rnd() % 3; t.v = rnd() % 3; t.turn = rnd() % 5; t.before = rnd() % 3 ? 0 : 32 + rnd() % 200; t.room = rnd() % 500;
        ttfmod_text m = t; OK(M->measure(&m) == 0 && m.fit >= 0 && m.fit <= L, "measure at random"); OK(M->draw(&t) == 0, "draw at random"); OK(m.w == t.w, "widths at random: %d and %d", m.w, t.w);
        if(TWICE) OK(memcmp(page, page + PITCH / 2, PITCH / 2) == 0, "rows");
    }
    /* a page of each depth to look at */
    { FILE *o = fopen("cases.rgb", "wb"); for(int k = 0; k < 6; k++) { int dep = depths[k]; newpage(800, 160, dep, 0, BC[dep]);
        ttfmod_text t = T("Colour Maximite 2", 11, 48, 10, 5, FC[dep], BC[dep], 1); M->draw(&t); t = T("The quick brown fox jumps over the lazy dog. \xC3\xA9\xC3\xBC\xC3\x9F 21\xC2\xB0", 10, 20, 10, 60, FC[dep], BC[dep], 0); M->draw(&t);
        t = T("fixed 0123 iiii WWWW", 12, 20, 10, 85, FC[dep], BC[dep], 0); M->draw(&t); t = T("office jiffy", 13, 30, 10, 115, FC[dep], BC[dep], 0); M->draw(&t);
        t = T("up", 10, 30, 640, 150, FC[dep], BC[dep], 0); t.turn = TTFMOD_UP; M->draw(&t); t = T("down", 10, 30, 720, 20, FC[dep], BC[dep], 0); t.turn = TTFMOD_DOWN; M->draw(&t); t = T("over", 10, 30, 620, 150, FC[dep], BC[dep], 0); t.turn = TTFMOD_OVER; M->draw(&t); t = T("ABC", 10, 30, 750, 20, FC[dep], BC[dep], 0); t.turn = TTFMOD_STACKED; M->draw(&t);
        for(int i = 0; i < 800 * 160; i++) { uint32_t p = get(i % 800, i / 800); int c[3];
            switch(dep) { case 1: c[0] = c[1] = c[2] = p * 255; break; case 4: c[0] = (p >> 3) * 255; c[1] = ((p >> 1) & 3) * 85; c[2] = (p & 1) * 255; break; case 8: c[0] = (p >> 5) * 255 / 7; c[1] = ((p >> 2) & 7) * 255 / 7; c[2] = (p & 3) * 85; break;
                case 12: c[0] = ((p >> 8) & 15) * 17; c[1] = ((p >> 4) & 15) * 17; c[2] = (p & 15) * 17; break; case 16: c[0] = (p >> 11) * 255 / 31; c[1] = ((p >> 5) & 63) * 255 / 63; c[2] = (p & 31) * 255 / 31; break; default: c[0] = p >> 16 & 255; c[1] = p >> 8 & 255; c[2] = p & 255; }
            fputc(c[0], o); fputc(c[1], o); fputc(c[2], o); } } fclose(o); }
    for(int i = 0; i < 5; i++) { M->close(10 + i); free(d[i]); }
    printf("%d checks, %d wrong\n", checks, bad);
    fflush(stdout); return bad != 0;
}
