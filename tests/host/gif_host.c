/***********************************************************************************************************************
gif_host.c - LOAD GIF (Src/Gif.c) and its decoder (Middlewares/Third_Party/libnsgif) run on a PC, the firmware's side
stubbed. On Linux or WSL, from tests/host:

    L=../../Middlewares/Third_Party/libnsgif
    gcc -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -DGIF_DECODER -DNDEBUG -I../../Inc -I$L \
        -include ../../Inc/Gif.h -c $L/gif.c $L/lzw.c
    gcc -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -I../../Inc -I$L gif_host.c gif.o lzw.o -o gif_host
    ./gif_host [cases] [seed]           (default 3000 cases, seed 2026)
    ./gif_host -dump file.gif frames    each frame's picture, R G B bytes, to the standard output (to compare with
                                        another decoder's)

Each case makes a GIF with an encoder of its own (GIF87a and 89a; 1 to 8-bit pixels; frames of any size and place, some
over the edge; interlaced or not; local palettes; transparency; every disposal; clear codes in odd places, tables left
full; comments and unknown extensions) and plays it one and a half times round. Every page GIF draws is compared with a
model written from the GIF89a specification and Gif.c's rules. Then it is damaged or cut short, played again with
memory running out, or stopped by a Ctrl-C, at places chosen at random: it must end, with its memory freed and nothing
read or written outside its buffers (the sanitizers). The routine checks play the animation too, as the firmware's do,
so a frame that started inside another would show. Prints "GIF HOST TEST PASSED", or the first case that is wrong.
***********************************************************************************************************************/
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// ------------------------------------------------------------------------------------------------- the firmware's side
#define GIF_HOST_TEST
#define FA_READ 1
#define FR_OK 0
#define getargs(a, b, c) int argc = Argc; char **argv = Argv
typedef struct { const uint8_t *data; unsigned size, pos; } FIL;
static struct { FIL *fptr; } FileTable[11];
static FIL TheFile;
static struct { int xmax, ymax; } PageTable[1] = { { 800, 600 } };
static int WritePage, optiony, FilesOpen, Argc, ShortRead;
static char *Argv[5], Name[300] = "x.gif", Numbers[2][12];
static volatile unsigned GifTimer;
static uint64_t Now;
static jmp_buf ErrorJump;
static const char *LastError;
static long Checks, StopAt = -1, Allocs, FailAt = -1, Blocks;
#define error(s) (LastError = (s), longjmp(ErrorJump, 1))
static void StandardErrorParam(int n, int m) { (void)n; (void)m; error("Not enough memory"); }
static int InitSDCard(void) { return 1; }
static char *getFstring(char *p) { return p; }
static int getinteger(char *p) { return atoi(p); }
static int FindFreeFileNbr(void) { return 10; }
static int BasicFileOpen(char *f, int n, int m) { (void)f; (void)m; FileTable[n].fptr = &TheFile; TheFile.pos = 0; FilesOpen++; return 1; }
static void FileClose(int n) { FileTable[n].fptr = NULL; FilesOpen--; }
static unsigned f_size(FIL *f) { return f->size; }
static int f_read(FIL *f, void *d, unsigned n, unsigned *got) {
    if(ShortRead && f->pos > f->size / 2) return 1;
    if(n > f->size - f->pos) n = f->size - f->pos;
    memcpy(d, f->data + f->pos, n);
    f->pos += n; *got = n;
    return FR_OK;
}
static uint64_t MicrosNow(void) { return Now; }
// the heap: each block at its exact size, which is in front of it
static void *GetMemoryNull(size_t n) {
    if(Allocs++ == FailAt || n > 0x8000000) return NULL;
    size_t *p = calloc(1, 16 + (n ? n : 1));
    *p = n; Blocks++;
    return (char *)p + 16;
}
static int MemSize(void *p) { return p ? (int)*(size_t *)((char *)p - 16) : 0; }
static void FreeMemorySafe(void **p) { if(*p) { free((char *)*p - 16); Blocks--; *p = NULL; } }
extern volatile char GifOn;
void GifTick(void);
void routinechecks(int all) {
    (void)all;
    if(Checks++ == StopAt) longjmp(ErrorJump, 2);                   // a Ctrl-C
    Now += 700;
    if(GifTimer) GifTimer--;
    if(GifOn && GifTimer == 0) GifTick();
}

static uint8_t *Page;                                               // what DrawBuffer was given last, R G B
static int PageW, PageH, PageX, PageY, Draws, Drawing;
static void DrawBuffer(int x1, int y1, int x2, int y2, void *p, int skip) {
    if(Drawing || skip != 3 || optiony) { printf("DrawBuffer: inside another, or wrong form\n"); exit(1); }
    Drawing = 1;
    PageX = x1; PageY = y1; PageW = x2 - x1 + 1; PageH = y2 - y1 + 1;
    Page = realloc(Page, (size_t)PageW * PageH * 3 + 1);
    uint8_t *s = p;
    for(size_t i = 0; i < (size_t)PageW * PageH; i++) {
        if(s[i * 4 + 3] != 255) { printf("a pixel that is not opaque\n"); exit(1); }
        memcpy(Page + i * 3, s + i * 4, 3);
    }
    for(int i = 0; i < 5; i++) routinechecks(1);
    Draws++;
    Drawing = 0;
}

#include "../../Src/Gif.c"

// ------------------------------------------------------------------------------------------------ a GIF, and its model
static uint32_t Seed;
static uint32_t rnd(uint32_t n) {                                   // 0 to n - 1
    Seed ^= Seed << 13; Seed ^= Seed >> 17; Seed ^= Seed << 5;
    return Seed % n;
}
static uint8_t Out[4000000];
static unsigned OutN;
static void put(int b) { Out[OutN++] = b; }
static void put2(int n) { put(n & 255); put(n >> 8 & 255); }

static uint32_t Bits; static int BitN, SubStart;
static void sub(int b) {                                            // a byte of the data's sub-blocks
    if(OutN - SubStart == 256) { Out[SubStart] = 255; SubStart = OutN; put(0); }
    put(b);
}
static void code(int c, int size) {
    Bits |= (uint32_t)c << BitN; BitN += size;
    while(BitN >= 8) { sub(Bits & 255); Bits >>= 8; BitN -= 8; }
}
// the pixels as LZW: the longest string in the table each time, by a linear trie
static int16_t Next[4096][256];
static void encode(const uint8_t *px, int n, int bits, int keepfull, int oddclears) {
    int clear = 1 << bits, size = bits + 1, count = clear + 2, i = 0;
    put(bits);
    SubStart = OutN; put(0); Bits = BitN = 0;
    memset(Next, -1, sizeof(Next));
    code(clear, size);
    if(oddclears && rnd(3) == 0) code(clear, size);                 // (two together)
    while(i < n) {
        int c = px[i++];
        while(i < n && Next[c][px[i]] >= 0) c = Next[c][px[i++]];
        code(c, size);
        if(i >= n) break;
        if(count < 4096) {
            Next[c][px[i]] = count++;
            if(count > 1 << size && size < 12) size++;              // (the decoder's table is one entry behind)
        }
        if((count == 4096 && !keepfull) || (oddclears && rnd(400) == 0)) {
            code(clear, size);
            memset(Next, -1, sizeof(Next));
            size = bits + 1; count = clear + 2;
        }
    }
    if(count == 1 << size && size < 12) size++;                     // (as it adds an entry for the last code too)
    if(rnd(8)) code(clear + 1, size);                               // the end code, or none
    if(BitN) sub(Bits & 255);
    Out[SubStart] = OutN - SubStart - 1;
    if(Out[SubStart]) put(0);
}

#define MAXFRAMES 8
typedef struct { int x, y, w, h, trans, disposal, delay; uint8_t *px, pal[768]; } s_frame;
static s_frame Fr[MAXFRAMES];
static int W, H, Frames, Bg;
static uint8_t Gct[768], *Canvas, *Before;

static void block(int label) {                                      // an extension to be passed over
    put(0x21); put(label);
    for(int k = rnd(3); k >= 0; k--) { int n = 1 + rnd(20); put(n); while(n--) put(rnd(256)); }
    put(0);
}
static void makegif(int single) {
    int old = rnd(6) == 0, big = rnd(12) == 0, bits, gbits = 1 + rnd(8);
    OutN = 0;
    W = 1 + rnd(big ? 700 : 60); H = 1 + rnd(big ? 500 : 60);
    if(rnd(25) == 0) { W = 640; H = 480; }
    Frames = single || old ? 1 : 1 + rnd(MAXFRAMES);
    memcpy(Out, old ? "GIF87a" : "GIF89a", 6); OutN = 6;
    put2(W); put2(H); put(0x80 | (gbits - 1)); Bg = rnd(1 << gbits); put(Bg); put(0);
    for(int i = 0; i < 3 << gbits; i++) put(Gct[i] = rnd(256));
    if(!old && rnd(2)) { put(0x21); put(0xff); put(11); memcpy(Out + OutN, "NETSCAPE2.0", 11); OutN += 11; put(3); put(1); put2(rnd(4)); put(0); }
    for(int f = 0; f < Frames; f++) {
        s_frame *r = &Fr[f];
        int whole = rnd(3) == 0, local = rnd(3) == 0, inter = rnd(3) == 0;
        r->x = whole ? 0 : rnd(W); r->y = whole ? 0 : rnd(H);
        r->w = whole ? W : 1 + rnd(W - r->x); r->h = whole ? H : 1 + rnd(H - r->y);
        if(f && !whole && rnd(8) == 0) { r->w += rnd(9); r->h += rnd(9); }   // (over the edge: cut off. The first makes it larger)
        bits = gbits;
        memcpy(r->pal, Gct, 768);
        r->trans = -1; r->disposal = 0; r->delay = 10;
        if(!old && rnd(5) == 0) block(rnd(2) ? 0xfe : 0x37);
        if(local) bits = 1 + rnd(8);
        if(!old && rnd(5)) {
            r->disposal = rnd(5); r->delay = rnd(4) ? rnd(12) : 0;
            if(rnd(2)) r->trans = rnd(1 << bits);
            put(0x21); put(0xf9); put(4); put(r->disposal << 2 | (r->trans >= 0)); put2(r->delay); put(r->trans >= 0 ? r->trans : rnd(256)); put(0);
        }
        put(0x2c); put2(r->x); put2(r->y); put2(r->w); put2(r->h); put((local ? 0x80 | (bits - 1) : 0) | (inter ? 0x40 : 0));
        if(local) for(int i = 0; i < 3 << bits; i++) put(r->pal[i] = rnd(256));
        int n = r->w * r->h, flat = rnd(3), v = 0;
        r->px = realloc(r->px, n);
        for(int i = 0; i < n; i++) { if(!flat || rnd(flat * 9) == 0) v = rnd(1 << bits); r->px[i] = v; }
        uint8_t *s = r->px, *t = NULL;
        if(inter) {                                                 // rows 0, 8, 16..; 4, 12..; 2, 6..; 1, 3..
            static const int from[] = { 0, 4, 2, 1 }, step[] = { 8, 8, 4, 2 };
            s = t = malloc(n);
            uint8_t *q = t;
            for(int p = 0; p < 4; p++) for(int y = from[p]; y < r->h; y += step[p], q += r->w) memcpy(q, r->px + y * r->w, r->w);
        }
        encode(s, n, bits < 2 ? 2 : bits, rnd(2), rnd(3) == 0);
        free(t);
    }
    put(0x3b);
}
// frame f of the model on Canvas (0 starts again)
static void model(int f) {
    int n = W * H * 3;
    if(f == 0) memset(Canvas, 0, n);
    else {
        s_frame *p = &Fr[f - 1];
        if(p->disposal == 2) {
            for(int y = p->y; y < p->y + p->h && y < H; y++) for(int x = p->x; x < p->x + p->w && x < W; x++)
                if(p->trans >= 0) memset(Canvas + (y * W + x) * 3, 0, 3);
                else memcpy(Canvas + (y * W + x) * 3, Gct + Bg * 3, 3);
        } else if(p->disposal == 3 || p->disposal == 4) memcpy(Canvas, Before, n);
    }
    memcpy(Before, Canvas, n);
    s_frame *r = &Fr[f];
    for(int y = 0; y < r->h && r->y + y < H; y++) for(int x = 0; x < r->w && r->x + x < W; x++) {
        int c = r->px[y * r->w + x];
        if(c != r->trans) memcpy(Canvas + ((r->y + y) * W + r->x + x) * 3, r->pal + c * 3, 3);
    }
}

static int load(int x, int y, int args) {                           // LOAD GIF: 0, or 1 an error, 2 a Ctrl-C
    int r;
    snprintf(Numbers[0], 12, "%d", x); snprintf(Numbers[1], 12, "%d", y);
    Argv[0] = Name; Argv[1] = Argv[3] = ","; Argv[2] = Numbers[0]; Argv[4] = Numbers[1]; Argc = args;
    TheFile.data = Out; TheFile.size = OutN;
    LastError = NULL; Drawing = 0;
    if((r = setjmp(ErrorJump)) == 0) LoadGIF(Name);
    if(r == 2) { Drawing = 0; FilesOpen = 0; optiony = 0; GifClose(); }   // (as the prompt does)
    return r;
}
static int play(int frames) {                                       // that many more: 0, or 2 a Ctrl-C
    int r, stop = Draws + frames;
    if((r = setjmp(ErrorJump)) == 0) while(GifOn && Draws < stop) {
        if(GifTimer > 655350) { printf("a delay of %u ms\n", GifTimer); exit(1); }
        int was = Draws;
        if(GifTimer > 200) GifTimer = 200;                          // (a damaged file's delay can be 11 minutes)
        for(int k = 0; GifOn && Draws == was; k++) {
            if(k > 1000) { printf("no frame in 1000 checks, %u ms to go\n", GifTimer); exit(1); }
            routinechecks(1);
        }
    }
    if(r == 2) { Drawing = 0; optiony = 0; GifClose(); }
    return r;
}
static void clean(int c, const char *what) {
    GifClose();
    if(Blocks || FilesOpen || GifOn) { printf("case %d, %s: %ld blocks and %d files left\n", c, what, Blocks, FilesOpen); exit(1); }
    StopAt = FailAt = -1; ShortRead = 0; optiony = 0;
}

int main(int argc, char **argv) {
    if(argc == 4 && !strcmp(argv[1], "-dump")) {
        FILE *f = fopen(argv[2], "rb");
        if(!f) return 1;
        OutN = fread(Out, 1, sizeof(Out), f);
        if(load(0, 0, 1)) { fprintf(stderr, "%s\n", LastError); return 1; }
        fprintf(stderr, "%d x %d\n", PageW, PageH);
        for(int n = atoi(argv[3]); ; ) {
            fwrite(Page, 3, (size_t)PageW * PageH, stdout);
            if(--n <= 0) break;
            play(1);
        }
        clean(0, "dump");
        return 0;
    }
    int cases = argc > 1 ? atoi(argv[1]) : 3000, seed = argc > 2 ? atoi(argv[2]) : 2026, shown = 0, bad = 0, badshown = 0, oom = 0, stops = 0;
    Canvas = malloc(710 * 510 * 3); Before = malloc(710 * 510 * 3);
    for(int c = 0; c < cases; c++) {
        Seed = seed * 7919u + c * 104729u + 1;
        makegif(rnd(4) == 0);
        if(rnd(9) == 0) { TheFile.size = 0; }
        int x = (int)rnd(300) - 100, y = (int)rnd(300) - 100, up = rnd(4) == 0;
        optiony = up; Draws = 0;
        if(load(x, y, 5)) { printf("case %d (seed %d): %s\n", c, seed, LastError); return 1; }
        optiony = 0;
        if(PageX != x || PageY != (up ? 599 - y : y)) { printf("case %d: drawn at %d, %d\n", c, PageX, PageY); return 1; }
        if(GifOn != (Frames > 1)) { printf("case %d: %d frames, playing %d\n", c, Frames, GifOn); return 1; }
        for(int k = 0; k < (Frames > 1 ? Frames * 3 / 2 + 1 : 1); k++) {
            if(k) play(1);
            model(k % Frames);
            if(Draws != k + 1 || PageW != W || PageH != H || memcmp(Page, Canvas, W * H * 3)) {
                int i = 0;
                while(PageW == W && PageH == H && i < W * H * 3 && Page[i] == Canvas[i]) i++;
                printf("case %d (seed %d): frame %d of %d (draw %d) is wrong at %d, %d; %d x %d for %d x %d\n", c, seed, k % Frames, Frames, Draws, i / 3 % W, i / 3 / W, PageW, PageH, W, H);
                for(int f = 0; f < Frames; f++) printf("  frame %d: %d, %d, %d x %d, disposal %d, transparent %d\n", f, Fr[f].x, Fr[f].y, Fr[f].w, Fr[f].h, Fr[f].disposal, Fr[f].trans);
                for(int j = i, m = 0; j < W * H * 3 && m < 6; j++) if(Page[j] != Canvas[j]) { m++; printf("  at %d, %d: %d for %d\n", j / 3 % W, j / 3 / W, Page[j], Canvas[j]); }
                return 1;
            }
            shown++;
        }
        clean(c, "whole");

        long allocs = Allocs, checks = Checks;                      // memory running out
        load(0, 0, 1); play(Frames);
        allocs = Allocs - allocs; checks = Checks - checks;
        clean(c, "again");
        FailAt = Allocs + rnd(allocs);
        load(0, 0, 1); if(LastError) oom++; else play(Frames);
        clean(c, "no memory");
        StopAt = Checks + rnd(checks);                              // a Ctrl-C
        if(load(0, 0, 1) == 2 || play(Frames) == 2) stops++;
        clean(c, "Ctrl-C");
        ShortRead = 1;                                              // the card fails half way
        load(0, 0, 1);
        clean(c, "a read error");

        unsigned whole = OutN;                                      // damaged, and cut short
        for(int k = 0; k < 6; k++) {
            if(k & 1) OutN = rnd(whole);
            else {
                OutN = whole;
                for(int j = 1 + rnd(6); j > 0; j--) Out[rnd(3) ? rnd(whole) : rnd(whole < 60 ? whole : 60)] = rnd(256);
            }
            Draws = 0;
            load(0, 0, 1);
            if(!LastError) play(Frames + 2);
            bad++; badshown += Draws > 0;
            clean(c, "damaged");
        }
    }
    printf("%d GIFs, %d frames right; %d damaged or cut short, %d of them shown; %d out of memory, %d stopped\nGIF HOST TEST PASSED\n", cases, shown, bad, badshown, oom, stops);
    return 0;
}
