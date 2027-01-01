/***************************************************************************
CMM2 MMBasic

TTF.c

TrueType fonts for TEXT, FONT, PRINT and the GUI controls (Peter, 29 Dec 2026: docs/TrueType_Fonts_Study.md, whose five
recommendations he agreed). The module A:/ttf/ttf.mod (apps/ttf: FreeType, and the drawing) is loaded by the first LOAD FONT of a
TrueType file and stays while there is such a font. The table between the two is Inc/ttfmod.h.

    LOAD FONT file$ [, [#]font [, size [, smooth]]]    a .ttf file as font 2 to 5 or 8 to 16 (8 if not given), its lines size pixels
                                            high (20), its edges smooth (1) or sharp (0). A name with no path is looked for in the
                                            current folder, A:/ttf and A:/browser/fonts
    FONT [#]font [, size]                   and in TEXT: 1 to 5 multiply the size the font was loaded with, 6 to 250 are pixels. A
                                            font's name can stand where its number does: it is loaded if it is not there, as the
                                            first free number from 10 on
    FONT CLOSE font | ALL                   its memory given back
    MM.INFO(TEXT WIDTH text$ [, font [, size]])
    MM.INFO(TEXT FIT text$, pixels [, font [, size]])   how many of its characters go in, up to the end of a word if one does

Whether a font has letters of one width or each its own is the font's: DejaVuSansMono.ttf, or DejaVuSans.ttf.

FontTable has a header for each (Inc/TTF.h's TTFONT), so whatever reads a font's cell from the table goes on working. The size that
FONT set is kept with the font and not in gui_font, whose low four bits are a scale of 1 to 15: threads and GUI controls that use
one number share its size.

The files are in BASIC's heap, a file under two numbers once. The module's functions are called on its own stack (LoaderModFnIn):
FreeType needs 18 KB of it.

In bank 2 with the network (.net, STM32H743II_FLASH.ld): statements and the console's output run this, and an interrupt never does.

Copyright 2026 Peter Mather. (The firmware's licence: see the other files.)
***************************************************************************/
#include <string.h>
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "Loader.h"
#include "Rgb121.h"
#include "ttfmod.h"
#include "TTF.h"

#define TTF_MODULE "A:/ttf/ttf.mod"
#define TTF_SIZE   20                                               // a font's size if none is given
#define TTF_FIRST  10                                               // the first number a font loaded by its name takes
#define TTF_CHUNK  16384                                            // read at a time (Audio.c's sound goes on between)

extern int ExistsFile(char *p);                                     // (Src/net/WebMite_cmm2.c)
extern char EchoOption;
extern char fullfilepathname[FF_MAX_LFN];                           // (FileIO.c: the last open's)
extern int PromptFont;
extern volatile int ConsoleRedirect;
extern volatile int MonoDirty;
extern char *BIT_4, *BIT_5, *BIT_6;                                 // a colour's levels as this board's display has them

typedef struct {
    char *data;                                                     // the file's bytes, and after them its path; NULL: none
    uint32_t size;
    uint8_t px, now, smooth;                                        // the size it was loaded with, and FONT's
    unsigned char hdr[4];                                           // FontTable's
    unsigned char *under;                                           // what it had there before: put back when this one is closed
} ttffont;
static ttffont *ttf;                                                // FONT_TABLE_SIZE of them, in the heap; NULL: no such font
static const ttfmod *mod;                                           // the module's table
static struct { uint32_t last; int x, y, fc, bc; uint8_t font, px, page; } was;   // the letter that PRINT put last, where it ended

#define CALL(T, f) ((T)LoaderModFnIn(LOADER_MOD_TTF, (const void *)(f)))   // (its arguments are plain values)

static int mine(int i) { return ttf != NULL && ttf[i].data != NULL && FontTable[i] == ttf[i].hdr; }

/***********************************************************************************************************************
The fonts
***********************************************************************************************************************/

static void failed(int r) { error(r == TTFMOD_MEMORY ? "Not enough memory to draw the font" : "Invalid font"); }

static void measure(ttfmod_text *t, int i, int px, const char *s, int n) {
    int r;
    memset(t, 0, sizeof(*t));
    t->font = i + 1;
    t->px = px;
    t->s = (const uint8_t *)s;
    t->n = n;
    t->room = 0x7FFFFFFF;
    if((r = CALL(int (*)(ttfmod_text *), mod->measure)(t))) failed(r);
}

static void setsize(int i, int px) {                                // font i + 1's size, and its cell in the table
    ttfmod_text t;
    measure(&t, i, px, "0", 1);
    ttf[i].now = px;
    ttf[i].hdr[0] = t.w < 1 ? 1 : t.w > 255 ? 255 : t.w;
    ttf[i].hdr[1] = px;
    ttf[i].hdr[2] = ' ';
    ttf[i].hdr[3] = 0;
}

// font i + 1 gone; its file's memory too, unless it is keep or another font has it
static void drop(int i, char *keep) {
    char *data = ttf[i].data;
    if(data == NULL) return;
    CALL(void (*)(int), mod->close)(i + 1);
    if(FontTable[i] == ttf[i].hdr) FontTable[i] = ttf[i].under;
    ttf[i].data = NULL;
    if(was.font == i) was.last = 0;
    for(int k = 0; k < FONT_TABLE_SIZE; k++) if(ttf[k].data == data) return;
    if(data != keep) FreeMemorySafe((void **)&data);
}

void TTFDrop(void) {
    if(ttf == NULL) return;
    for(int i = 0; i < FONT_TABLE_SIZE; i++) {
        drop(i, NULL);
        if(gui_font >> 4 == i) FontMetrics(FontTable[i] ? gui_font : Option.DefaultFont);
    }
    FreeMemorySafe((void **)&ttf);
    ttf = NULL;
    mod = NULL;
    was.last = 0;
    LoaderModuleDrop(LOADER_MOD_TTF);
}

// the table has been made again (PrepareProgram, which each line at the prompt runs too): these over it, or a font loaded at the
// prompt would be gone at the next line
void TTFBack(void) {
    if(ttf) for(int i = 0; i < FONT_TABLE_SIZE; i++) if(ttf[i].data && FontTable[i] != ttf[i].hdr) {
        ttf[i].under = FontTable[i];
        FontTable[i] = ttf[i].hdr;
    }
}

// after a font has gone: the module too if it was the last, and FONT's back to the default if it was that one
static void tidy(int current) {
    int i;
    for(i = 0; i < FONT_TABLE_SIZE && ttf[i].data == NULL; i++);
    if(i == FONT_TABLE_SIZE) TTFDrop();
    if(current) SetFont(Option.DefaultFont);
}

// a .FNT file's font is ready to be font n (LoadFONT, FileIO.c): a TrueType one there goes
void TTFOff(int n) {
    if(!mine(n - 1)) return;
    drop(n - 1, NULL);
    tidy(0);
}

static void need(void) {
    const ttfmod *t;
    if(ttf) return;
    if(ExistsFile(TTF_MODULE) <= 0) error("TrueType fonts need $: copy the programs zip's ttf folder to the card", TTF_MODULE);
    t = LoaderModuleLoad(LOADER_MOD_TTF, TTF_MODULE, 0, NULL);
    if(t->head.version != TTFMOD_VERSION) {
        LoaderModuleDrop(LOADER_MOD_TTF);
        error("$ is not for this firmware", TTF_MODULE);
    }
    if((ttf = GetMemoryNull(FONT_TABLE_SIZE * sizeof(ttffont))) == NULL) {
        LoaderModuleDrop(LOADER_MOD_TTF);
        error("Not enough memory");
    }
    mod = t;
}

// path (STRINGSIZE) = the TrueType file that name is: 0 if there is none
static int findfile(const char *name, char *path) {
    static const char *const dir[3] = {"", "A:/ttf/", "A:/browser/fonts/"};
    int bare = strpbrk(name, "/\\:") == NULL, ext = strrchr(name, '.') != NULL;
    for(int d = 0; d < (bare ? 3 : 1); d++) {
        if(strlen(dir[d]) + strlen(name) + 5 > STRINGSIZE) return 0;
        strcpy(path, dir[d]);
        strcat(path, name);
        if(!ext) strcat(path, ".ttf");
        if(ExistsFile(path) > 0) return 1;
    }
    return 0;
}

// what a file is, by its first four bytes: 1 TrueType (or a collection of them, whose first is used), -1 OpenType's other sort
// of outline (.otf: not in the module, for the room it takes), 0 neither
static int filekind(char *path) {
    unsigned char h[4] = {0};
    UINT got = 0;
    int f = FindFreeFileNbr();
    if(!BasicFileOpen(path, f, FA_READ)) return 0;
    FSerror = f_read(FileTable[f].fptr, h, 4, &got);
    FileClose(f);
    if(got < 4) return 0;
    if(!memcmp(h, "OTTO", 4)) return -1;
    return !memcmp(h, "\0\1\0\0", 4) || !memcmp(h, "true", 4) || !memcmp(h, "ttcf", 4);
}

// the file at path as font i + 1
static void load(char *path, int i, int px, int smooth) {
    int f, r, current = gui_font >> 4 == i;
    uint32_t size, got, k;
    char *data = NULL, *full;
    UINT br;
    if(i < 1 || i == 5 || i == 6) error("Cannot redefine fonts 1, 6 or 7");
    if(i == PromptFont >> 4 || i == Option.DefaultFont >> 4) error("Font % is the prompt's", i + 1);
    r = filekind(path);
    if(r < 0) error("$ is an OpenType font: only TrueType ones can be used", path);
    if(r == 0) error("$ is not a TrueType font", path);
    need();
    f = FindFreeFileNbr();
    if(!BasicFileOpen(path, f, FA_READ)) return;
    full = GetTempStrMemory();
    strncpy(full, fullfilepathname, STRINGSIZE - 1);                // (its whole path, as the open worked it out)
    size = f_size(FileTable[f].fptr);
    for(int j = 0; j < FONT_TABLE_SIZE; j++) if(ttf[j].data && ttf[j].size == size && !strcasecmp(ttf[j].data + size, full)) data = ttf[j].data;
    drop(i, data);
    if(data == NULL) {
        if((data = GetMemoryNull(size + strlen(full) + 1)) == NULL) {
            FileClose(f);
            tidy(current);
            error("Not enough memory for $", path);
        }
        for(got = 0; got < size; got += k) {
            k = size - got > TTF_CHUNK ? TTF_CHUNK : size - got;
            FSerror = f_read(FileTable[f].fptr, data + got, k, &br);
            if(FSerror || br != k) {
                FreeMemorySafe((void **)&data);
                tidy(current);
                ErrorCheck(f);
                error("Cannot read $", path);
            }
            routinechecks(1);
        }
        strcpy(data + size, full);
    }
    FileClose(f);
    if((r = CALL(int (*)(int, const uint8_t *, uint32_t, int), mod->open)(i + 1, (const uint8_t *)data, size, smooth))) {
        for(k = 0; k < FONT_TABLE_SIZE && ttf[k].data != data; k++);
        if(k == FONT_TABLE_SIZE) FreeMemorySafe((void **)&data);
        tidy(current);
        error(r == TTFMOD_MEMORY ? "Not enough memory for $" : "$ is damaged, or not a font that can be used", path);
    }
    ttf[i].data = data;
    ttf[i].size = size;
    ttf[i].px = px;
    ttf[i].smooth = smooth;
    ttf[i].under = FontTable[i];
    FontTable[i] = ttf[i].hdr;
    setsize(i, px);
    if(current) SetFont((i << 4) | 1);                              // (the font that is in use changed under it)
}

// LOAD FONT, name its file and argv the arguments, name's first: 0 if it is for the .FNT loader
int TTFLoad(char *name, int argc, char **argv) {
    char *path = GetTempStrMemory();
    int n = 8, px = TTF_SIZE, smooth = 1;
    if(!(argc & 1)) error("Argument count");
    if(argc == 1) {                                                 // a .FNT, as ever: its own extension first
        int bare = strchr(name, '.') == NULL, fnt = 0;
        if(strlen(name) + 5 <= STRINGSIZE) {
            strcpy(path, name);
            if(bare) strcat(path, ".FNT");
            fnt = ExistsFile(path) > 0;
        }
        if((bare && fnt) || !findfile(name, path) || !filekind(path)) return 0;
    } else if(!findfile(name, path)) error("Cannot find $", name);
    if(argc > 1 && *argv[2]) {
        if(*argv[2] == '#') argv[2]++;
        n = getint(argv[2], 1, FONT_TABLE_SIZE);
    }
    if(argc > 3 && *argv[4]) px = getint(argv[4], TTFMOD_MINPX, TTFMOD_MAXPX);
    if(argc > 5 && *argv[6]) smooth = getint(argv[6], 0, 1);
    load(path, n - 1, px, smooth);
    return 1;
}

// where a name's last part starts, and how long it is without .ttf
static int stem(const char *s, const char **at) {
    const char *p;
    int n;
    for(p = s; *p; p++) if(*p == '/' || *p == '\\' || *p == ':') s = p + 1;
    n = strlen(s);
    if(n > 4 && !strcasecmp(s + n - 4, ".ttf")) n -= 4;
    *at = s;
    return n;
}

// the number of the font named s, loaded if it is not there and there is a file; 0: none
static int named(char *s, int toload) {
    const char *a, *b;
    int i, n = stem(s, &a);
    char *path;
    if(ttf) for(i = 0; i < FONT_TABLE_SIZE; i++) if(mine(i) && stem(ttf[i].data + ttf[i].size, &b) == n && !strncasecmp(a, b, n)) return i + 1;
    if(!toload) return 0;
    path = GetTempStrMemory();
    if(n == 0 || !findfile(s, path)) error("Cannot find the font $", s);
    for(i = TTF_FIRST - 1; i < FONT_TABLE_SIZE && FontTable[i]; i++);
    if(i == FONT_TABLE_SIZE) error("No free font number for $", s);
    load(path, i, TTF_SIZE, 1);
    return i + 1;
}

static int fontarg(char *p, int toload) {
    MMFLOAT f;
    long long int n;
    char *s;
    int t = T_NOTYPE;
    if(*p == '#') p++;
    evaluate(p, &f, &n, &s, &t, false);
    if(t & T_STR) {
        char *c = GetTempStrMemory();
        memcpy(c, s + 1, *(unsigned char *)s);
        return named(c, toload);
    }
    if(t & T_NBR) n = FloatToInt64(f);
    if(n < 1 || n > FONT_TABLE_SIZE) error("% is invalid (valid is % to %)", (int)n, 1, FONT_TABLE_SIZE);
    return (int)n;
}
int FontArg(char *p) { return fontarg(p, 1); }

// a size as FONT and TEXT take it, for font i + 1
static int sizearg(int i, char *p) {
    int k = getint(p, 1, TTFMOD_MAXPX);
    if(k < TTFMOD_MINPX) k *= ttf[i].px;
    if(k > TTFMOD_MAXPX) error("The size is % pixels: % at most", k, TTFMOD_MAXPX);
    return k;
}

// with none given it is FONT's for the current font, and for another the size it was loaded with
int TTFSize(int font, char *p) {
    int i = font - 1;
    if(!mine(i)) return 1;
    if(p && *p) return sizearg(i, p);
    return gui_font >> 4 == i ? ttf[i].now : ttf[i].px;
}

int TTFSelect(int font, char *p) {
    int i = font - 1;
    if(!mine(i)) return 0;
    if(!CurrentLinePtr) error("A TrueType font cannot be the prompt's");
    setsize(i, p && *p ? sizearg(i, p) : ttf[i].px);
    SetFont((i << 4) | 1);
    return 1;
}

int TTFClose(char *cmd) {
    char *p = checkstring(cmd, "CLOSE");
    int n, current;
    if(p == NULL || *p == '%' || *p == '$' || *p == '!' || *p == '(' || *p == ',' || *p == 0 || *p == '\'') return 0;   // (a variable's name)
    if(checkstring(p, "ALL")) {
        current = ttf && mine(gui_font >> 4);
        TTFDrop();
        if(current) SetFont(Option.DefaultFont);
        return 1;
    }
    n = fontarg(p, 0);
    if(n == 0) error("That font is not loaded");
    if(!mine(n - 1)) error("Font % is not a TrueType font", n);
    current = gui_font >> 4 == n - 1;
    drop(n - 1, NULL);
    tidy(current);
    return 1;
}

/***********************************************************************************************************************
The drawing
***********************************************************************************************************************/

// colour c as the write page stores it: what DrawPixel8, 12, 16, 32 and 4 store
static uint32_t stored(int c) {
    switch(VideoColour) {
        case 8:  return RGB332(c);
        case 12: return BIT_4[(c >> 20) & 15] << 8 | BIT_4[(c >> 12) & 15] << 4 | BIT_4[(c >> 4) & 15] | ((c >> 12) & 0xF000);
        case 16: return BIT_5[(c >> 19) & 31] << 11 | BIT_6[(c >> 10) & 63] << 5 | BIT_5[(c >> 3) & 31];
        case 4:  return RGB121(c);
        default: return c;
    }
}

static void modecolours(int *fc, int *bc) {                         // PRINT @'s mode, as GUIPrintChar has it
    int s = *bc;
    if(PrintPixelMode == 1) *bc = -1;
    if(PrintPixelMode == 2) { *bc = *fc; *fc = s; }
    if(PrintPixelMode == 5) { *fc = s; *bc = -1; }
}

// text t (its place, font and letters) on the write page. t->x and y are BASIC's before and after
static void draw(ttfmod_text *t, int fc, int bc) {
    struct s_pagetable *pg = &PageTable[WritePage];
    int r, cursor = cursoron;
    if(pg->address == NULL) return;
    t->page = pg->address;
    t->width = pg->xmax;
    t->height = pg->ymax;
    t->depth = VideoColour;
    t->twice = VideoColour >= 8 && pg->expand;
    t->pitch = VideoColour == 1 ? pg->xmax >> 3 : VideoColour == 4 ? (pg->xmax + 1) >> 1
                                : pg->xmax * (VideoColour == 8 ? 1 : VideoColour == 32 ? 4 : 2) * (t->twice ? 2 : 1);
    t->fill = bc != -1;
    if(VideoColour == 1) {                                          // (as DrawBitmap1: black on a colour is its clear pixels)
        t->fc = (fc & 0xFFFFFF) != 0;
        t->bc = !t->fc && bc != -1 && (bc & 0xFFFFFF) != 0;
    } else {
        t->fc = stored(fc);
        t->bc = stored(bc);
    }
    if(t->x > 0x100000) t->x = 0x100000;                            // (far off the page: no sum of these runs over)
    if(t->x < -0x100000) t->x = -0x100000;
    if(t->y > 0x100000) t->y = 0x100000;
    if(t->y < -0x100000) t->y = -0x100000;
    if(optiony) t->y = pg->ymax - 1 - t->y;
    if(cursor) hidecursor(0);
    r = CALL(int (*)(ttfmod_text *), mod->draw)(t);
    if(cursor) showcursor(0, xcursor, ycursor);
    if(VideoColour == 1) MonoDirty = 1;
    if(optiony) t->y = pg->ymax - 1 - t->y;
    if(r) failed(r);
}

int TTFDraw(int x, int y, int font, int px, int jh, int jv, int jo, int fc, int bc, char *s) {
    ttfmod_text t;
    if(!mine(font - 1)) return 0;
    memset(&t, 0, sizeof(t));
    t.font = font;
    t.px = px;
    t.s = (const uint8_t *)s;
    t.n = strlen(s) > 255 ? 255 : strlen(s);
    t.x = x;
    t.y = y;
    t.h = jh;                                                       // (ttfmod.h's values are these)
    t.v = jv;
    t.turn = jo;
    modecolours(&fc, &bc);
    was.last = 0;
    draw(&t, fc, bc);
    CurrentX = t.x;
    CurrentY = t.y;
    return 1;
}

// a GUI control's text or a loadable program's: fnt is as gui_font. (0xFF is a FORMATBOX's mark that the next character is dim)
int TTFString(int x, int y, int fnt, int jh, int jv, int jo, int fc, int bc, char *s) {
    int i = fnt >> 4, px, n = 0;
    char *c;
    if(!mine(i)) return 0;
    px = ttf[i].now * (fnt & 15);
    c = GetTempStrMemory();
    for(; *s && n < 255; s++) if(*(unsigned char *)s != 0xFF) c[n++] = *s;
    c[n] = 0;
    TTFDraw(x, y, i + 1, px > TTFMOD_MAXPX ? TTFMOD_MAXPX : px < TTFMOD_MINPX ? TTFMOD_MINPX : px, jh, jv, jo, fc, bc, c);
    ClearSpecificTempMemory(c);
    return 1;
}

/***********************************************************************************************************************
The console's output: PRINT
***********************************************************************************************************************/

// n characters, none of them a control one, at the print position: a new line before each that would go over the right-hand edge.
// Each text goes on from the letter before it if that ended here, in the same font and colours: kerned to it, and with what it
// put past its end (an italic f) drawn again over this one's background
static void put(const char *s, int n) {
    int i = gui_font >> 4, fc = gui_fcolour, bc = gui_bcolour, k;
    ttfmod_text t;
    modecolours(&fc, &bc);
    while(n > 0) {
        uint32_t before = was.last && was.font == i && was.px == ttf[i].now && was.x == CurrentX && was.y == CurrentY &&
                          was.fc == fc && was.bc == bc && was.page == WritePage ? was.last : 0;
        k = n > 255 ? 255 : n;
        if(k < n) while(k > 252 && (s[k] & 0xC0) == 0x80) k--;      // (not in the middle of a UTF-8 character)
        measure(&t, i, ttf[i].now, s, 0);                           // (the block set up)
        t.n = k;
        t.before = before;
        t.room = PageTable[WritePage].xmax - CurrentX;
        if((k = CALL(int (*)(ttfmod_text *), mod->measure)(&t))) failed(k);
        if(t.fit == 0) {
            if(CurrentX > 0) { DisplayPutC('\r'); DisplayPutC('\n'); continue; }
            t.fit = 1;                                              // (a page narrower than the letter: it is cut)
            while(t.fit < t.n && t.fit < 4 && (s[t.fit] & 0xC0) == 0x80) t.fit++;
        }
        t.n = t.fit;
        t.x = CurrentX;
        t.y = CurrentY;
        draw(&t, fc, bc);
        CurrentX = t.x;
        s += t.n;
        n -= t.n;
        was.last = t.last; was.x = CurrentX; was.y = CurrentY; was.fc = fc; was.bc = bc;
        was.font = i; was.px = ttf[i].now; was.page = WritePage;
    }
}

int TTFPut(char c) {
    if(!mine(gui_font >> 4)) return 0;
    if(c == '\t') {                                                 // PRINT's comma: stops eight widths of "0" apart, so that
        int fc = gui_fcolour, bc = gui_bcolour, stop = gui_font_width * 8, x = (CurrentX / stop + 1) * stop, end = x;   // columns line up
        modecolours(&fc, &bc);
        if(end > PageTable[WritePage].xmax) end = PageTable[WritePage].xmax;
        if(VideoColour == 1 && bc != -1) bc = (fc & 0xFFFFFF) == 0 && (bc & 0xFFFFFF) ? WHITE : BLACK;
        if(bc != -1 && end > CurrentX) DrawRectangle(CurrentX, CurrentY, end - 1, CurrentY + (optiony ? 1 - gui_font_height : gui_font_height - 1), bc);
        CurrentX = x;
        was.last = 0;
        return 1;
    }
    if(c == '\r' || c == '\n' || c == '\b') { was.last = 0; return 0; }
    put(&c, 1);
    return 1;
}

int TTFPrint(const char *s, int n) {
    int i, k;
    if(ConsoleRedirect || !mine(gui_font >> 4)) return 0;
    if(BasicRunning && (OptionConsole & 2)) for(i = 0; i < n; ) {
        for(k = i; k < n && s[k] != '\r' && s[k] != '\n' && s[k] != '\b' && s[k] != '\t'; k++);
        if(k > i) put(s + i, k - i);
        if(k < n) DisplayPutC(s[k++]);
        i = k;
    }
    for(i = 0; i < n; i++) {
        int tab = s[i] == '\t' ? ConsoleTab() : 0;                 // (the consoles that are not the screen, as putConsole's)
        MMCharPos += tab;
        if(!tab) SerUSBPutC(s[i]);
        while(tab--) SerUSBPutC(' ');
        if(IsPrint(s[i])) MMCharPos++;
        if(s[i] == '\r') MMCharPos = 1;
    }
    return 1;
}

// INPUT and LINE INPUT: what is typed is in the prompt's font, as rubbing out steps back by one width for every letter. font 0:
// that font from here on, its letters down towards the line's foot; the current one is returned, to be given back when the line is
// in (0: it is not a TrueType one)
int TTFTyping(int font) {
    static int y, down;
    int h = gui_font_height, maxH = ConsoleVRes();
    if(!font) {
        if(!mine(gui_font >> 4) || !(OptionConsole & 2)) return 0;
        font = gui_font;
        SetFont(PromptFont);
        y = CurrentY;
        down = !optiony && h > gui_font_height ? (h - gui_font_height) * 3 / 4 : 0;
        CurrentY += down;
    } else {
        SetFont(font);
        if(!EchoOption) CurrentY = y;
        else if(!optiony && gui_font_height > down + h) CurrentY += gui_font_height - down - h;
    }
    if(!optiony && CurrentY + gui_font_height > maxH) {
        y -= CurrentY + gui_font_height - maxH;
        ScrollLCD(CurrentY + gui_font_height - maxH, 1);
        CurrentY = maxH - gui_font_height;
    }
    return font;
}

/***********************************************************************************************************************
MM.INFO(TEXT WIDTH ...) and MM.INFO(TEXT FIT ...), of a built in font too: 1 if ep is one of them (from WebInfo)
***********************************************************************************************************************/
int TTFInfo(char *ep) {
    int fit = 0, i, n, room = 0x7FFFFFFF, w, k;
    char *tp, *s, *size;
    if((tp = checkstring(ep, "TEXT WIDTH")) == NULL) {
        if((tp = checkstring(ep, "TEXT FIT")) == NULL) return 0;
        fit = 2;
    }
    getargs(&tp, 7, ",");
    if(!(argc & 1) || argc < 1 + fit || argc > 5 + fit) error("Argument count");
    s = getstringkept(argv, argc, 0);
    n = *(unsigned char *)s++;
    if(fit) room = getint(argv[2], -0x7FFFFFFF, 0x7FFFFFFF);
    i = (argc > 2 + fit && *argv[2 + fit] ? FontArg(argv[2 + fit]) : (gui_font >> 4) + 1) - 1;
    if(FontTable[i] == NULL) error("Invalid font #%", i + 1);
    size = argc > 4 + fit && *argv[4 + fit] ? argv[4 + fit] : NULL;
    if(mine(i)) {
        ttfmod_text t;
        int px = TTFSize(i + 1, size), r;
        measure(&t, i, px, s, 0);
        t.n = n;
        t.room = room;
        if((r = CALL(int (*)(ttfmod_text *), mod->measure)(&t))) failed(r);
        w = t.w;
        k = t.fit;
    } else {
        int cell = FontTable[i][0] * (size ? getint(size, 1, 15) : gui_font & 15);
        w = n * cell;
        k = room < 0 ? 0 : cell == 0 || room / cell > n ? n : room / cell;
    }
    if(fit && k < n) {                                              // up to a word's end, with the space after it; if the first
        int e = s[k] == ' ' ? k + 1 : k;                            // word is too long, what goes in
        while(e > 0 && s[e - 1] != ' ') e--;
        if(e) k = e;
    }
    iret = fit ? k : w;
    targ = T_INT;
    return 1;
}
