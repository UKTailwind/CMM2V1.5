/***********************************************************************************************************************
Gif.c: LOAD GIF [file$ [, x [, y]]], a picture or an animation that plays while the program goes on.

The decoder is NetSurf's libnsgif (Middlewares/Third_Party/libnsgif, MIT), which the browser app has too. It replaced
gifdec, whose loops had no way out of a file that ends early (the machine hung, Ctrl-C and all), which trusted every
code it read (a damaged file wrote past its buffers), refused GIF87a, and read the card a byte at a time.

The file is read into memory whole and closed, so an animation holds no file number, goes on if the card is taken out,
and never reads the card between a program's statements. The picture is held at 4 bytes a pixel, and once more while a
frame that puts back what was under it (disposal 3) is about. All of it is in MMBasic's heap (GifAlloc).

An animation's frames are drawn whole, on the write page of the moment, by GifTick: CheckSDCard calls it between
statements when GifTimer has run out. It repeats until LOAD GIF stops or replaces it, whatever the file says, as the
manual has always had it. A frame's delay is counted from the start of the last one, so decoding does not slow the
animation; one of less than 20 ms is 100 ms, as in every browser (files that say 0 mean "no hurry", not "flat out").
A transparent pixel with nothing under it is black.

Sound: the decoder calls routinechecks(1) for each row, and GifCopy, GifFill and the read here as they go.
Nothing here is run by an interrupt or while the flash is written: it is in bank 2 (.net, STM32H743II_FLASH.ld).
tests/host/gif_host.c runs all of this on a PC.
***********************************************************************************************************************/
#ifndef GIF_HOST_TEST
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "ff.h"
#include "Loader.h"                             // MicrosNow
#endif
#include "Gif.h"
#include "nsgif.h"

#define GIF_READ 16384                          // the bytes read between two routine checks
#define GIF_STEP 8192                           // the pixels copied or filled between two

volatile char GifOn = 0;
static struct {
    nsgif_t *nsgif;                             // the decoder
    uint8_t *file;                              // the file it reads
    void *pixels;                               // its picture: R, G, B, A
    int x, y;                                   // where its top left corner goes
    int frame;                                  // the frame shown
    char busy;                                  // a frame is being made: not another inside it
} gif;

void *GifAlloc(size_t n) {
    routinechecks(1);                           // (before, not after: a Ctrl-C there would lose the block)
    return GetMemoryNull(n);
}

void GifFree(void *p) {
    FreeMemorySafe((void *)&p);
}

void *GifRealloc(void *p, size_t n) {
    if(p == NULL) return GifAlloc(n);
    size_t have = MemSize(p);
    if(n <= have) return p;
    void *q = GifAlloc(n);
    if(q == NULL) return NULL;
    memcpy(q, p, have);
    GifFree(p);
    return q;
}

void GifCopy(uint32_t *d, const uint32_t *s, size_t n) {
    while(n) {
        size_t k = n > GIF_STEP ? GIF_STEP : n;
        memcpy(d, s, k * 4);
        d += k; s += k; n -= k;
        routinechecks(1);
    }
}

void GifFill(uint32_t *d, uint32_t colour, size_t n) {
    while(n) {
        size_t k = n > GIF_STEP ? GIF_STEP : n;
        for(size_t i = 0; i < k; i++) d[i] = colour;
        d += k; n -= k;
        routinechecks(1);
    }
}

// the decoder's picture (its bitmap callbacks): NULL if there is no room, or if its size does not fit an int
static nsgif_bitmap_t *GifBitmap(int width, int height) {
    if(width <= 0 || height <= 0 || (uint64_t)width * height > 0x4000000) return NULL;
    return gif.pixels = GifAlloc((size_t)width * height * 4);
}
static void GifBitmapFree(nsgif_bitmap_t *bitmap) {
    GifFree(bitmap);
    gif.pixels = NULL;
}
static uint8_t *GifBitmapBuffer(nsgif_bitmap_t *bitmap) {
    return bitmap;
}
static const nsgif_bitmap_cb_vt GifCallbacks = { .create = GifBitmap, .destroy = GifBitmapFree, .get_buffer = GifBitmapBuffer };

void GifClose(void) {
    GifOn = 0;
    GifTimer = 0;
    nsgif_destroy(gif.nsgif);                   // (NULL too)
    GifFree(gif.file);
    memset(&gif, 0, sizeof(gif));
}

// the next frame decoded and drawn, and GifTimer set for the one after: 0 if there is none to draw
static int GifFrame(void) {
    uint64_t start = MicrosNow();
    nsgif_bitmap_t *bitmap;
    const nsgif_info_t *info = nsgif_get_info(gif.nsgif);
    const nsgif_frame_info_t *frame;
    int k = info->frame_count;
    do {                                        // (the decoder's nsgif_frame_prepare ends as the file's loop count says)
        if(k-- == 0) return 0;
        if(++gif.frame >= (int)info->frame_count) gif.frame = 0;
        frame = nsgif_get_frame_info(gif.nsgif, gif.frame);
    } while(!frame->display);                   // (one cut short before its picture)
    nsgif_frame_decode(gif.nsgif, gif.frame, &bitmap);  // (one with a fault in it: as much of it as there is)
    if(gif.pixels == NULL) return 0;
    int savey = optiony;
    optiony = 0;                                // (LoadGIF has turned y round)
    DrawBuffer(gif.x, gif.y, gif.x + (int)info->width - 1, gif.y + (int)info->height - 1, gif.pixels, 3);   // RGBA
    optiony = savey;
    // the rest of this frame's time, but never less than the program needs to get on: as long as the frame took, or
    // the whole of its time if that is shorter
    int delay = frame->delay * 10, took = (int)((MicrosNow() - start) / 1000);
    if(delay < 20) delay = 100;
    int least = took < delay ? took : delay;
    GifTimer = delay - took > least ? delay - took : (least > 0 ? least : 1);
    return 1;
}

void GifTick(void) {
    if(!GifOn || gif.busy) return;
    gif.busy = 1;
    if(GifFrame()) gif.busy = 0;
    else GifClose();
}

void LoadGIF(char *p) {
    unsigned int got = 0;
    // get the command line arguments
    getargs(&p, 5, ",");                                            // this MUST be the first executable line in the function
    GifClose();                                                     // LOAD GIF alone stops the animation, a new one replaces it
    if(argc == 0) return;
    if(!InitSDCard()) return;
    int maxH = PageTable[WritePage].ymax;

    p = getFstring(argv[0]);                                        // get the file name
    int x = 0, y = 0;
    if(argc >= 3 && *argv[2]) x = getinteger(argv[2]);              // get the x origin (optional) argument
    if(argc == 5 && *argv[4]) {
        y = getinteger(argv[4]);                                    // get the y origin (optional) argument
        if(optiony) y = maxH - 1 - y;
    }

    // the file, into memory
    if(strchr(p, '.') == NULL) strcat(p, ".GIF");
    int fnbr = FindFreeFileNbr();
    if(!BasicFileOpen(p, fnbr, FA_READ)) return;
    unsigned int size = f_size(FileTable[fnbr].fptr);
    gif.file = GifAlloc(size);
    while(gif.file != NULL && got < size) {
        unsigned int n = 0;
        if(f_read(FileTable[fnbr].fptr, gif.file + got, size - got > GIF_READ ? GIF_READ : size - got, &n) != FR_OK || n == 0) break;
        got += n;
        routinechecks(1);
    }
    FileClose(fnbr);
    if(gif.file == NULL) StandardErrorParam(48, (int)size);         // Not enough memory
    if(got < size) {
        GifClose();
        error("File read error");
    }

    // a file cut short, or with a fault in it, gives the frames it has
    if(nsgif_create(&GifCallbacks, NSGIF_BITMAP_FMT_R8G8B8A8, &gif.nsgif) == NSGIF_OK) {
        nsgif_data_scan(gif.nsgif, size, gif.file);
        nsgif_data_complete(gif.nsgif);
        const nsgif_info_t *info = nsgif_get_info(gif.nsgif);
        int frames = info->frame_count;
        uint64_t bytes = (uint64_t)info->width * info->height * 4;
        if(frames == 0) {
            GifClose();
            error("Invalid GIF file");
        }
        gif.x = x; gif.y = y;
        gif.frame = -1;
        if(GifFrame()) {
            if(frames > 1) GifOn = 1;
            else GifClose();                                        // a single picture: it is drawn
            return;
        }
        GifClose();
        StandardErrorParam(48, bytes > 0x7fffffff ? 0x7fffffff : (int)bytes);
    }
    GifClose();
    StandardErrorParam(48, sizeof(nsgif_info_t));
}
