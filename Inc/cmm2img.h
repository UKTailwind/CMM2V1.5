/*
 * cmm2img.h: loadable programs for the Colour Maximite 2. The image header, the start block a program is called
 * with, and the table of firmware services it uses. The firmware (Src/Loader.c, Src/OPL.c) and the SDK (tools/sdk)
 * are both built from this file.
 *
 * MIT License. Copyright (c) 2026 Peter Mather.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this file, to deal in it without
 * restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of it, and to permit persons to whom it is furnished to do so, subject to the following condition:
 * the above copyright notice and this permission notice shall be included in all copies or substantial portions.
 * THE FILE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
 * OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE FILE OR THE USE OR OTHER DEALINGS IN IT.
 *
 * The file, as RUN "name.app" reads it:
 *   the header (64 bytes, below);
 *   image_size bytes: the program as linked, from link_base: its code, constants, init/fini arrays and data;
 *   reloc_count words: what to adjust when the image is not loaded at link_base.
 * A relocation word is the offset, from the image's start, of the word or instruction to adjust, with its kind in the
 * top 4 bits. The loader only moves an image by a multiple of 64 KB, so a MOVW never changes and a MOVT's immediate
 * takes the top half of the difference. tools/sdk/mkimage.py makes the file from an ELF linked with --emit-relocs.
 *
 * A program runs on its own stack (the process stack) at the top of its area (a G2: the 8 MB; a G1: the heap it
 * borrows), with its heap between its .bss and the stack. It returns from its entry, or calls leave(), to go back to
 * MMBasic.
 */
#ifndef CMM2IMG_H
#define CMM2IMG_H
#include <stddef.h>
#include <stdint.h>

#define CMM2IMG_MAGIC        "CMM2IMG"         /* the header's first 8 bytes, its NUL included */
#define CMM2IMG_HDR_VERSION  1
#define CMM2IMG_API_VERSION  27                /* the services below (2: the screen and the keys held; 3: sound;
                                                  4: the mouse; 5: Ctrl-C taken, a file's details; 6: a display in
                                                  the program's memory, the DMA2D; 7: I/O; 8: the start block's
                                                  heap2, a G1's display memory lent; 9: the keyboard's own codes;
                                                  10: drawing, by MMBasic's own routines; 11: the firmware's memcpy,
                                                  memset, memmove and libm; 12: an expression's value, the sound's
                                                  state; 13: the USB gamepads; 14: COM4-7, the USB serial devices, by the com_ services;
                                                  15: com_connected; 16: a gamepad's right stick and analogue
                                                  triggers, gamepad_axes; 17: video_mode and video_scaled take depth
                                                  12; 18: dma2d_copy_nc; 19: file_truncate; 20: the start
                                                  block's basic, a USER module's interpreter table (cmm2user.h);
                                                  21: rtc_alarm, the clock's daily alarm, and the network; 22: led,
                                                  gp_pin, and pin_setup's pull for an open-drain output; 23:
                                                  picture_info and picture_decode, JPEG and PNG; 24: clock_ntp;
                                                  25: touch, a USB touch screen; 26: clock_utc, clock_zone and
                                                  clock_to_utc, the clock in UTC; 27: tls_ca and sock_tls, TLS) */
#define CMM2IMG_KIND_APP     1                 /* an application: it runs, then MMBasic goes on */
#define CMM2IMG_KIND_MODULE  2                 /* a module (7.00.00RC6, docs/SQL_Plan.md): loaded into MMBasic's heap beside the
                                                  BASIC program and kept there, its functions called by the firmware
                                                  (the SQL command's SQLite); forgotten with the heap (RUN, NEW, CHAIN).
                                                  Its entry, called once with the start block (argc 0, its own heap),
                                                  returns its table of functions, which begins with a cmm2mod_head */
#define CMM2IMG_FLAG_G2      0x01              /* needs a G2: a G1 refuses it (mkimage --g2) */
#define CMM2IMG_FLAG_VRAM    0x02              /* a G1 lends it its display memory too (mkimage --vram): the 3 MB of
                                                  pages at 0xD0000000, which holds the program if it fits there (else
                                                  the program is in the heap it borrows, and the 3 MB is its heap2).
                                                  Meanwhile only the modes whose page fits the internal RAM can be set
                                                  (MODE 7,8 is set at the start); MMBasic's pages are cleared after */
#define CMM2IMG_FLAG_PAGES   0x04              /* a G2 or G3 lends it the display memory not shown (mkimage --pages;
                                                  V8, 28 Nov 2026, the web browser), as heap2: from the end of the page
                                                  shown to 0xD0700000 (5.5 MB in MODE 9,16), in the mode as it is. No
                                                  mode can be set meanwhile, so it is for a program that keeps the
                                                  mode it is given; it is not lent if the page drawn to is in it or the
                                                  mode is merged (4-bit, 1-bit). The pages are cleared after. A flag of
                                                  its own: the programs built --vram set their own modes on a G2 */
#define CMM2IMG_BASE         0xD1800000u       /* where a G2 loads an application: link here and nothing is moved
                                                  there (a G1 moves it, by its relocations) */
#define CMM2IMG_AREA         0x00800000u       /* a G2's 8 MB: image, .bss, heap, stack */
#define CMM2IMG_STACK        0x00010000u       /* the stack when the header asks for none: 64 KB */

#define CMM2IMG_REL_ABS32    0u                /* add the difference to the word */
#define CMM2IMG_REL_MOVT     1u                /* add the difference's top half to a Thumb-2 MOVT's immediate */
#define CMM2IMG_REL_KIND(r)   ((uint32_t)(r) >> 28)
#define CMM2IMG_REL_OFFSET(r) ((uint32_t)(r) & 0x0FFFFFFFu)

typedef struct {
    char     magic[8];                         /* "CMM2IMG\0" */
    uint16_t hdr_version;                      /* CMM2IMG_HDR_VERSION */
    uint16_t api_version;                      /* the version of the services it needs */
    uint8_t  kind;                             /* CMM2IMG_KIND_APP */
    uint8_t  flags;                            /* CMM2IMG_FLAG_... */
    uint16_t reserved;
    uint32_t link_base;                        /* the address it was linked at, a multiple of 64 KB */
    uint32_t image_size;                       /* the bytes after the header that are loaded */
    uint32_t bss_size;                         /* zeroed after the image */
    uint32_t entry;                            /* the entry point's offset (odd: a Thumb address) */
    uint32_t stack_size;                       /* 0: CMM2IMG_STACK */
    uint32_t heap_min;                         /* the least heap it can run with */
    uint32_t reloc_count;                      /* relocation words after the image */
    uint32_t crc32;                            /* of the image and the relocation words (zlib's CRC-32) */
    char     name[16];                         /* NUL padded */
} cmm2img_header;                              /* 64 bytes */

/* A runtime the firmware carries in its own flash and runs where it is (Peter, 4 Nov 2026: mmbrun, the C compiler's
   runtime bcrun with the BASIC runtime, which from the SDRAM lost much of its time to instruction cache refills; it runs
   C and translated BASIC programs alike). The SDK's xip.ld (build.py
   --xip) links its code, constants and .data's values at CMM2XIP_FLASH, this header first, and its .data and .bss at
   CMM2XIP_RAM: the same addresses on a G1 and a G2, so nothing is moved. The loader copies .data, zeroes .bss and
   starts it as it starts a program, its stack and heap in the loader's area. */
#define CMM2XIP_MAGIC        "CMM2XIP"
#define CMM2XIP_FLASH        0x08141000u       /* mmbrun's (the one runtime: bcrun with the BASIC runtime): bank 2's
                                                  sector 2 after the options' 4 KB, right after the firmware (flash.c;
                                                  the link script's .xip), so the one .bin has it */
#define CMM2XIP_FLASH_SIZE   0x0001F000u
#define CMM2XIP_RAM          0x30004000u       /* 16 KB of D2 RAM: the top half of the SDRAM heap's page map, which a
                                                  G2's 15.5 MB heap does not reach (Memory.h SDMAP_SIZE) */
#define CMM2XIP_RAM_SIZE     0x00004000u

typedef struct {
    char     magic[8];                         /* "CMM2XIP\0" */
    uint32_t api_version;                      /* the version of the services it needs */
    uint32_t entry;                            /* its _start (odd: a Thumb address) */
    uint32_t data_load;                        /* .data's values, in the flash after the code */
    uint32_t data_start, data_end;             /* .data, from CMM2XIP_RAM */
    uint32_t bss_start, bss_end;               /* .bss, zeroed */
    uint32_t stack_size;                       /* 0: CMM2IMG_STACK */
    uint32_t heap_min;                         /* the least heap it can run with */
} cmm2xip_header;                              /* 44 bytes */

struct cmm2_services;
struct cmm2_basic;
typedef struct {
    const struct cmm2_services *svc;
    int      argc;
    char   **argv;                             /* argv[0] the file's name, then the words after RUN's comma */
    void    *heap;                             /* the program's heap: from its .bss to its stack, 8-byte aligned (on a
                                                  G1 with CMM2IMG_FLAG_VRAM, the larger of its two blocks) */
    uint32_t heap_size;
    uint32_t base;                             /* where the image is */
    void    *heap2;                            /* version 8: a second block, 8-byte aligned, or NULL: a G1 with
                                                  CMM2IMG_FLAG_VRAM gives the other of its two blocks here */
    uint32_t heap2_size;
    const struct cmm2_basic *basic;            /* version 20: a USER module's table of the interpreter's routines
                                                  (Inc/cmm2user.h); NULL for anything else */
} cmm2img_start;

typedef struct {                               /* the display after video_mode: page 0, the one shown */
    uint8_t *fb;                               /* its first pixel; a line is pitch bytes on from the one before */
    uint32_t width, height, pitch, bpp;
    uint32_t copies;                           /* 1, or 2 in a mode whose lines are shown twice (3, 5, 6, 7...): each line
                                                  is stored twice, so line y is written at fb + y*pitch and again width
                                                  bytes later (pitch is then 2*width) */
} cmm2_video;

typedef struct {                               /* the page drawing goes to (gfx_target, version 11) */
    uint8_t *fb;                               /* its first row */
    uint32_t width, height, pitch;             /* pitch: bytes from a row to the next */
    uint32_t bpp;                              /* 1 or 4: the PicoMite's pages, the left pixel in the low bits (4: RGB121,
                                                  bit 3 red, 2-1 green, 0 blue); 8, 16 or 32 the CMM2's own */
} cmm2_target;

typedef struct {                               /* a file's or directory's details (file_stat) */
    uint32_t size;                             /* 0 for a directory */
    uint8_t  is_dir;
    uint8_t  month, day, hour, minute, second; /* its last change (0 for a drive's root) */
    uint16_t year;
} cmm2_stat;

typedef struct {                               /* one directory entry (dir_read) */
    char     name[256];
    uint32_t size;
    uint8_t  is_dir;
} cmm2_dirent;

#define CMM2_O_READ    0x01                    /* file_open's modes */
#define CMM2_O_WRITE   0x02
#define CMM2_O_CREATE  0x04                    /* with WRITE: created, or emptied if it is there */
#define CMM2_O_APPEND  0x08                    /* with WRITE: created if need be, and written at its end */

/* a picture for picture_info and picture_decode (version 23): a JPEG or a PNG, from a file or from memory, decoded by
   the firmware's own decoders (LOAD JPG's and LOAD PNG's) into rows of R, G, B, A bytes handed to the program */
typedef struct {
    const char *file;                          /* a file's name, as MMBasic takes it, or NULL: the bytes at data */
    const void *data;                          /* the file's bytes in memory (size of them): kept until the call ends */
    uint32_t    size;
    void     *(*alloc)(uint32_t size, void *user);   /* the decoders' memory, all of it the program's: a file's bytes
                                                  (when file is given); for a JPEG about 2 KB, 52 bytes a pixel across,
                                                  and for a progressive one its coefficients (2 bytes each: 3 bytes a
                                                  pixel for 4:2:0, 6 for 4:4:4); for a PNG about 43 KB and 9 bytes a
                                                  pixel across. NULL from it fails the call (CMM2_PICTURE_EMEM) */
    void      (*release)(void *p, void *user); /* each block given back, before the call returns */
    int       (*row)(void *user, uint32_t y, const uint8_t *rgba, uint32_t width);   /* each row, top down (y from
                                                  0): width pixels of R, G, B, A (255 for a JPEG). 0 from it stops the
                                                  decode, which then returns 0 */
    void       *user;                          /* (passed to alloc, release and row) */
    uint32_t    scale;                         /* a JPEG's: 1 (or 0), 2, 4 or 8, each block of scale x scale pixels
                                                  averaged into one (LOAD JPG's), the rows (width + scale - 1) / scale
                                                  wide and (height + scale - 1) / scale of them; a PNG's must be 1 */
} cmm2_picture;
typedef struct {
    uint32_t width, height;                    /* the picture's (scale 1) */
    uint32_t kind;                             /* CMM2_PICTURE_JPEG or CMM2_PICTURE_PNG */
    uint32_t flags;                            /* CMM2_PICTURE_PROGRESSIVE (JPEG), CMM2_PICTURE_ALPHA (a PNG with an
                                                  alpha channel or a palette's transparency) */
} cmm2_picture_info;
#define CMM2_PICTURE_JPEG         1
#define CMM2_PICTURE_PNG          2
#define CMM2_PICTURE_PROGRESSIVE  1
#define CMM2_PICTURE_ALPHA        2
#define CMM2_PICTURE_EKIND        (-32)        /* neither a JPEG nor a PNG (the errors besides the file services':
                                                  minus FatFs's FRESULT, a file that cannot be read) */
#define CMM2_PICTURE_EMEM         (-33)        /* alloc gave NULL */
#define CMM2_PICTURE_EFORMAT      (-34)        /* a kind the decoders do not take (io_error says which: an interlaced
                                                  or 16-bit PNG, an arithmetic-coded or CMYK JPEG, say), or a bad scale */
#define CMM2_PICTURE_EDAMAGED     (-35)        /* the data are not as their kind says (or an MMBasic error: io_error) */

/* The services. A program must never meet an MMBasic error: each returns a status instead, negative for an error
   (for the files, minus FatFs's FRESULT). The table only grows: check version before using a later entry. */
struct cmm2_services {
    uint32_t version;                          /* CMM2IMG_API_VERSION */
    uint32_t size;                             /* sizeof(struct cmm2_services) in the firmware */
    /* the console: the serial port and the screen, as PRINT */
    void     (*con_putc)(int c);
    void     (*con_puts)(const char *s);
    int      (*con_getc)(void);                /* the next key, or -1: it never waits */
    /* time */
    uint64_t (*micros)(void);                  /* microseconds since start-up */
    void     (*delay_us)(uint32_t us);
    void     (*datetime)(int t[6]);            /* year, month, day, hour, minute, second */
    /* files: names as MMBasic takes them (A:/dir/name, C:..., or relative to the current directory); handles 0-7 */
    int      (*file_open)(const char *name, int mode);
    int      (*file_close)(int h);
    int32_t  (*file_read)(int h, void *buf, uint32_t n);          /* the bytes read */
    int32_t  (*file_write)(int h, const void *buf, uint32_t n);   /* the bytes written */
    int      (*file_seek)(int h, uint32_t pos);
    int32_t  (*file_tell)(int h);
    int32_t  (*file_size)(int h);
    int      (*file_sync)(int h);
    int      (*file_remove)(const char *name);
    int      (*file_rename)(const char *from, const char *to);
    int      (*dir_make)(const char *name);
    int      (*dir_open)(const char *path);    /* a handle 0-3 */
    int      (*dir_read)(int h, cmm2_dirent *e);   /* 1: an entry, 0: the end */
    int      (*dir_close)(int h);
    /* the system */
    int      (*poll)(void);                    /* the USB devices and keyboards seen to; 1 once Ctrl-C has been pressed:
                                                  the program should end, and the BASIC program that ran it stops too */
    void     (*leave)(int code);               /* back to MMBasic from anywhere, as if the entry had returned code */
    uint32_t (*cpu_hz)(void);
    void    *(*alloc)(uint32_t size);          /* a block of MMBasic's heap (outside the 8 MB), or NULL: freed at the end */
    void     (*release)(void *p);
    /* the firmware's OPL3 synth (ymfm's YMF262: Src/OPLChip.cpp), its code in flash */
    void    *(*opl_new)(uint32_t rate);        /* a chip, reset, making rate Hz stereo; NULL if there is no room */
    void     (*opl_write)(void *chip, uint32_t reg, uint32_t value);   /* reg 0-0x1FF, written at once */
    void     (*opl_generate)(void *chip, int16_t *buf, uint32_t frames);   /* frames of 16-bit stereo */
    void     (*opl_free)(void *chip);
    /* version 2: the screen and the keys held. The mode and the palette BASIC had are put back when the program ends. */
    int      (*video_mode)(int mode, int depth, cmm2_video *v);   /* MODE mode,depth (depth 8: 256 colours from the
                                                  palette; 16 from version 6; 12 from version 17: ARGB4444 on one layer,
                                                  each pixel's alpha not used, so a pixel is 0x0RGB, two bytes as in 16,
                                                  in any mode 16 is); 0 with v filled, or negative if the mode can't be
                                                  set */
    int      (*video_palette)(int start, int count, const uint8_t *rgb);   /* entries from R,G,B bytes, shown from the
                                                  next frame (it waits for it) */
    void     (*video_wait)(void);              /* until the display starts its next frame */
    int      (*keys_held)(int keys[7]);        /* KEYDOWN's: [0]-[5] the keys held (MMBasic's codes: ASCII, &H80-&H89
                                                  the arrows and editing keys, &H91 up F1...), [6] the modifier bits (1
                                                  left Alt, 2 left Ctrl, 4 left GUI, 8 left Shift, 16-128 the right
                                                  ones); returns how many keys are held */
    /* version 3: sound. The stream is 16-bit stereo, made by the program's fill, which the firmware calls from an
       interrupt (PendSV, below every other) each time a buffer is wanted: 1024 frames, 23 ms. fill runs on MMBasic's
       stack, not the program's: it must be quick, keep its locals small and call no service, malloc or stdio. Its
       sound goes out at PLAY VOLUME's level. */
    int      (*audio_start)(void (*fill)(int16_t *buf, uint32_t frames));   /* the rate in Hz (44.1 kHz as the timer
                                                  makes it), or negative: -2 sound already playing, -3 no room */
    void     (*audio_stop)(void);              /* (ended for it when the program ends) */
    void     (*audio_lock)(void);              /* fill held off, while the program changes what fill reads: briefly */
    void     (*audio_unlock)(void);
    /* the music: a Standard MIDI File in the program's memory (kept there while it plays), played by the firmware's
       OPL3 synth with Doom's DMX patches and added to the stream after fill (audio_start first). bank: a GENMIDI
       lump's 175 instruments of 36 bytes (after its 8-byte "#OPL_II#"), or NULL for the firmware's (Freedoom's). */
    int      (*music_play)(const void *midi, uint32_t size, int loop, const uint8_t *bank);   /* 0, or -1 not a MIDI
                                                  file, -2 its timing not supported, -3 no room */
    void     (*music_stop)(void);
    void     (*music_volume)(int volume);      /* 0-127 (127 at the start) */
    void     (*music_pause)(int paused);
    int      (*music_playing)(void);           /* 0 once a file not looped has ended */
    void     (*music_rate)(int divisor);       /* the synth's output at its full rate, 49,716 Hz (1, the default), or
                                                  at 1/2, 1/3 or 1/4 of it: less CPU (Doom's music, 50% at 1, 37% at
                                                  2), less treble; pitch and timing are kept. Held till the end */
    /* version 4: the mouse in use (USB, PS/2 or I2C: MM.MOUSE's), its position kept by the firmware in the screen's
       pixels (clamped to it, and centred by video_mode) */
    int      (*mouse)(int m[4]);               /* 1 with m: x, y, the buttons (1 left, 2 right, 4 middle), the wheel's
                                                  count; 0 if there is no mouse (m all 0) */
    void     (*mouse_set)(int x, int y);       /* its position moved there */
    void     (*con_screen)(int on);            /* 0: con_putc, con_puts (and so stdout) to the serial console only,
                                                  not drawn over a program's display, nor are the firmware's own
                                                  messages (a USB device plugged in...), which 8.00.00RC6 and before
                                                  still draw; 1 (the start): both */
    /* version 5 */
    int      (*break_take)(void);              /* 1 if Ctrl-C has been pressed since the last call, which clears it:
                                                  the program deals with it (a BASIC program that ran it goes on);
                                                  poll() reports it too, until it is taken */
    int      (*file_stat)(const char *name, cmm2_stat *st);   /* 0, or minus FatFs's FRESULT (4: no such file) */
    /* version 6: a display the program keeps in its own memory, put on the screen each frame. video_mode takes depth 16
       too from this version (RGB565, two bytes a pixel; not in modes 15 and 16) */
    int      (*video_scaled)(int mode, int depth, int scale, cmm2_video *v);   /* as video_mode, the display 1/scale of
                                                  the mode's size, each pixel scale x scale (scale 1, or 2 where the
                                                  mode's lines are not shown twice already: the page then holds each
                                                  line twice, copies 2) */
    void     (*frame_hook)(void (*fn)(void));  /* fn called at the start of each frame's blanking, in PendSV as audio's
                                                  fill is (its rules: quick, and only the dma2d services); NULL: no more
                                                  (ended for it when the program ends) */
    int      (*dma2d_copy)(const void *src, uint32_t src_pitch, void *dst, uint32_t dst_pitch, uint32_t width,
                           uint32_t height);   /* width bytes from each of height rows (pitch bytes apart), moved by the
                                                  DMA2D while the program goes on, after any copies before it (the
                                                  source written from the cache to the SDRAM first): 0, or -1 with 3
                                                  waiting or a size or address odd */
    int      (*dma2d_busy)(void);              /* the copies not yet done */
    /* version 7: I/O, by the PicoMite's GP numbers: each GP is the connector pin the firmware gives it (External.c's
       map), where the CMM2 has that function: COM1 on GP0/1, PWM 1A, 1B, 2A, 2B on GP2-5, SPI2 on GP10-12, I2C2 on
       GP14/15, I2C on GP16/17, SPI on GP18-20, the analog inputs on GP26-28, COM2 on GP36/37. Each returns 0 (or a
       value) or a negative error: -1 no such GP or bus, -2 its pins are in use (a COM port, SPI...), -3 not possible
       (that mode on that pin, a bus not open...), -4 the firmware's error, whose message io_error() gives. What a
       program sets up is put back when it ends: pins unconfigured, buses and ports closed, PWM stopped. */
    int      (*pin_setup)(int gp, int mode, int pull);   /* CMM2_PIN_*, CMM2_PULL_* (for an input; from version 22
                                                  for an open-drain output too, as a software I2C's lines want) */
    int      (*pin_read)(int gp);              /* 0 or 1 (an output's level too) */
    void     (*pin_write)(int gp, int v);      /* an output's level (nothing if it is not one) */
    int      (*adc_read)(int gp, uint32_t *uv);   /* an analog input (CMM2_PIN_ANALOG): 0-65535, and its microvolts
                                                  (from VCC, 3.3 V or OPTION VCC's) */
    int      (*pwm_set)(int gp, uint32_t freq, uint32_t duty);   /* GP2-5: freq Hz (1-20 MHz; a channel's A and B, GP2/3
                                                  and GP4/5, share theirs), duty 0-65535 */
    int      (*pwm_stop)(int gp);              /* that output stopped (the channel, when neither runs) */
    int      (*i2c_open)(int bus, int khz, int timeout_ms);   /* bus 0: I2C (GP16/17), 1: I2C2 (GP14/15); 100, 400 or
                                                  1000 kHz; timeout 0 (none) or 100 ms up */
    int      (*i2c_close)(int bus);
    int      (*i2c_xfer)(int bus, int addr, const uint8_t *w, uint32_t wn, uint8_t *r, uint32_t rn, int stop);   /*
                                                  wn bytes written, then rn read (a repeated start between), the bus
                                                  released at the end if stop; neither: the address alone. 0, 1 a NACK,
                                                  2 timed out (MM.I2C's), or negative */
    int      (*spi_open)(int bus, uint32_t hz, int mode);   /* bus 0: SPI (GP18-20), 1: SPI2 (GP10-12); mode 0-3, 8 bits */
    int      (*spi_close)(int bus);
    int      (*spi_xfer)(int bus, const uint8_t *tx, uint8_t *rx, uint32_t n);   /* n bytes, tx NULL: 0s out, rx
                                                  NULL: what comes in dropped */
    int      (*com_open)(int com, uint32_t baud, int bits, int parity, int stop, uint32_t rxbuf);   /* com 1 (GP0/1)
                                                  or 2 (GP36/37), or 4-7 for a USB serial device (version 14), as OPEN
                                                  COMn: bits 7 or 8, parity 0 none, 1 even, 2 odd, stop 1 or 2 */
    int      (*com_close)(int com);
    int      (*com_write)(int com, const uint8_t *buf, uint32_t n);   /* queued (waiting while the queue is full) */
    int      (*com_read)(int com, uint8_t *buf, uint32_t n);   /* the bytes waiting, up to n: 0 if none (no wait) */
    int      (*com_avail)(int com);            /* the bytes waiting */
    const char *(*io_error)(void);             /* the firmware's message for the last -4 */
    /* version 9 */
    int      (*keys_raw)(uint8_t report[8]);   /* the USB keyboard's last report as it sent it: [0] its modifier bits
                                                  (HID's order: 1 left Ctrl, 2 left Shift, 4 left Alt, 8 left GUI,
                                                  16-128 the right ones), [1] 0, [2]-[7] the HID usage codes of
                                                  the keys held (4 = A ... 0x65: each key's place, before any layout),
                                                  0 for none. Returns how many keys are held; all 0 with no keyboard */
    /* version 10: drawing, by MMBasic's routines (CLS, PIXEL, LINE, BOX, RBOX, CIRCLE, TRIANGLE, TEXT, FONT, COLOUR and
       BLIT READ/WRITE's), on the display video_mode set or, if the program set none, MMBasic's. Colours are MMBasic's,
       RGB888 (0xRRGGBB), made the mode's own; a fill or a background of -1 is none. Each returns 0, or -4 with
       io_error()'s message (a font that is not there, a mode with no display) */
    int      (*gfx_cls)(int colour);
    int      (*gfx_pixel)(int x, int y, int colour);
    int      (*gfx_line)(int x1, int y1, int x2, int y2, int width, int colour);
    int      (*gfx_box)(int x, int y, int w, int h, int width, int colour, int fill);   /* BOX's: w and h the size */
    int      (*gfx_rbox)(int x, int y, int w, int h, int radius, int colour, int fill);
    int      (*gfx_circle)(int x, int y, int r, int width, float aspect, int colour, int fill);   /* aspect 1: round */
    int      (*gfx_triangle)(int x1, int y1, int x2, int y2, int x3, int y3, int colour, int fill);
    int      (*gfx_text)(int x, int y, const char *s, const char *just, int font, int scale, int colour, int bg);
                                               /* TEXT's: just "" or as TEXT's ("CM": centred and middle...), font
                                                  1-16 and scale 1-15, or 0 for FONT's */
    int      (*gfx_font)(int font, int scale, int *w, int *h);   /* FONT's, the console's (font 0: as it is), and the
                                                  size of its characters in pixels (either pointer may be NULL) */
    int      (*gfx_colour)(int colour, int bg);   /* COLOUR's: the console's, and the drawing's when none is given */
    int      (*gfx_read)(int x, int y, int w, int h, uint8_t *bgr);   /* the area's pixels into bgr, 3 bytes each:
                                                  blue, green, red (BLIT READ's buffer) */
    int      (*gfx_write)(int x, int y, int w, int h, const uint8_t *bgr);   /* and back */
    int      (*gfx_save)(const char *name);   /* the screen to a file, as SAVE PNG saves it (Print Screen's), or as
                                                  SAVE IMAGE does if the name ends in .BMP */
    int      (*dir_change)(const char *path);  /* CHDIR's: MMBasic's current directory, which names are relative to,
                                                  and which stays when the program ends, as CHDIR's does */
    int      (*dir_current)(char *buf, uint32_t size);   /* CWD$'s ("A:/GAMES"): 0, or -3 if size is too small */
    /* version 11: the firmware's own copy and fill (Memory.c: a word at a time, eight by LDM/STM, from ITCM), which
       the SDK's memcpy, memset and memmove call in place of newlib-nano's byte loops (Peter, 4 Nov 2026) */
    void    *(*mem_copy)(void *d, const void *s, size_t n);
    void    *(*mem_fill)(void *d, int c, size_t n);
    void    *(*mem_move)(void *d, const void *s, size_t n);
    const struct cmm2_libm *libm;              /* and its libm (below), which a runtime run in place calls (the SDK's
                                                  fwlibm.c, built --xip) rather than carry 19 KB of its own */
    /* and the firmware's BASIC for a translated program (Peter, 4 Nov 2026: its commands, not copies of them) */
    int      (*basic_cmd)(const char *line);   /* one MMBasic statement, a command with its arguments as text (constants
                                                  only), run as the interpreter runs it: MODE 7,4, FRAMEBUFFER MERGE 9,
                                                  LOAD IMAGE "f",0,10, PRINT @(8,16);...: 0, or -4 with io_error()'s
                                                  message; -3 if the line is too long. Not a SUB call */
    int      (*gfx_target)(cmm2_target *t);    /* the page drawing goes to (FRAMEBUFFER WRITE's): 0 with t filled, -1
                                                  if there is no display */
    int      (*font_size)(int font, int *w, int *h);   /* font 1-16's character size: 0, or -1 if there is no such font */
    int      (*font_define)(int font, const uint8_t *data);   /* font 10-16 from the program's memory, in DefineFont's
                                                  layout (width, height, first character, count, then the glyphs),
                                                  until it ends; NULL: the one it replaced back. 0, or -1 */
    int      (*basic_eval)(const char *expr, char *out);   /* an MMBasic expression (constants only), for what only the
                                                  firmware knows, MM.INFO(SOUND): its value in out, 256 bytes, as
                                                  text: 0, or -4 with io_error()'s message; -3 if it is too long */
    int      (*sound_state)(void);             /* what is playing (Audio.h's CurrentlyPlaying, 0 nothing), and 0x100 once
                                                  the last PLAY EFFECT has ended: a compiled program's interrupt,
                                                  which the firmware cannot call, is watched by this */
    int      (*basic_prep)(const char *line, char *tokens, int size);   /* a statement as basic_cmd's, \001 for each value
                                                  to come, tokenised once: tokens, with \001 where they go, and their
                                                  length with the end's zeros; -3 if it will not fit, -4 as basic_cmd */
    int      (*basic_exec)(char *tokens);      /* those tokens with the values written in, as digits or a quoted string (a
                                                  minus sign is a token: basic_cmd has those), run: 0, or -4. Tokenising
                                                  costs far more than most statements: 85 against 4 us for PAGE WRITE */
    int      (*image_resize)(const long long *a);   /* IMAGE RESIZE_FAST without its parsing: x, y, w, h, new x, new y, new w,
                                                  new h, the page read (-1 the FRAMEBUFFER, -2 as it is), 1 to leave
                                                  black alone (-2 as 0): 0, or -4 */
    /* version 13: a USB gamepad, as DEVICE(GAMEPAD n, ...) gives it (poll keeps it up to date) */
    int      (*gamepad)(int n, int *lx, int *ly);   /* the buttons of the pad in HID slot n (1 up): DEVICE(GAMEPAD n, B)'s
                                                  bitmap, and the left stick, 0-255 with 128 centred (always, on a pad
                                                  with no sticks), in lx and ly if they are not NULL; -1 if no pad is
                                                  there */
    /* version 15: is a port's device there? */
    int      (*com_connected)(int com);        /* 1 if it is, 0 if a USB serial device (com 4-7) is unplugged or restarting, -1
                                                  if com is not 1, 2 or 4-7; open or not. COM1 and COM2 are always 1. An open
                                                  port stays open while its device is away, and when it comes back the firmware
                                                  sets the line up again as it was: the program need do nothing */
    /* version 16: all of a gamepad's axes (Peter, 9 Nov 2026: a twin-stick game's second joystick on one pad) */
    int      (*gamepad_axes)(int n, int v[6]);   /* gamepad's buttons, and in v DEVICE(GAMEPAD n, ...)'s LX, LY, RX, RY
                                                  (0-255, 128 centred; always 128 on a pad with no sticks) and L, R
                                                  (the analogue L2 and R2, 0-255; 0 on a pad without them); -1 if no
                                                  pad is there */
    /* version 18 (V8; Peter, 10 Nov 2026): a copy whose source the program knows is already in the SDRAM */
    int      (*dma2d_copy_nc)(const void *src, uint32_t src_pitch, void *dst, uint32_t dst_pitch, uint32_t width,
                              uint32_t height);   /* as dma2d_copy, but the source is not written back from the cache
                                                  first: the program has seen to it, a dma2d_copy of the same source
                                                  say, with no write to it since (the Amiga's rows each copied to two
                                                  lines: the second clean was 1.5% of its time) */
    /* version 19 (7.00.00RC6; 13 Nov 2026, docs/SQL_Plan.md: SQLite cuts a database back when a transaction that made it
       longer is rolled back) */
    int      (*file_truncate)(int h);          /* the file ends at its position (FatFs's f_truncate): 0, or an error
                                                  (-7, FR_DENIED, if it was not opened for writing) */
    /* version 21 (V8; 17 Nov 2026, docs/MicroPython_Book_Gaps.md M2): the clock's daily alarm, for MicroPython's ds3231
       module (a PC3's DS3231 alarm): the DS3231's alarm 1 with OPTION DS3231 ON, else the H743's own RTC's alarm A.
       Polled: neither raises an interrupt (the DS3231's INT line is not on the connector). DATE$ and TIME$ set the
       time. */
    int      (*rtc_alarm)(int op, int hour, int minute, int second);   /* op 0: the alarm off; 1: on, every day at
                                                  hour:minute:second (0-23, 0-59, 0-59), its flag cleared; 2: has it
                                                  gone off since the flag was cleared (1 or 0); 3: the flag cleared.
                                                  0 (or op 2's answer), -1 the DS3231 did not answer, -3 a bad op or
                                                  time */
    /* version 21 too (docs/MicroPython_Book_Gaps.md M7): the network, for MicroPython's network and socket modules:
       the firmware's Wi-Fi and lwIP (V8 with the Wi-Fi module and OPTION WIFI, which starts it at power-up), as eight
       BSD-style handles over TCP and UDP (Src/net/LoaderNet.c). While a program runs the firmware does not pump the
       network: net_poll does, and must be called every few ms while it is in use. Errors are negative errno values
       (Linux's numbers, as MicroPython's): -11 EAGAIN nothing yet, -19 ENODEV no Wi-Fi, -107 ENOTCONN, -111
       ECONNREFUSED... A program's handles are closed when it ends; its joins and leaves do not change the options. */
    int      (*net_poll)(void);                /* the network pumped: 0 no Wi-Fi here (no module or OPTION WIFI), 1 not
                                                  joined, 2 joined (with an address) */
    int      (*net_join)(const char *ssid, const char *password);   /* that network joined (password "" or NULL: an open
                                                  one), waiting up to 30 s for an address: 0, -13 a wrong password,
                                                  -110 timed out, -113 not joined */
    int      (*net_leave)(void);               /* the network left */
    int      (*net_ifconfig)(uint8_t a[16]);   /* address, mask, gateway and DNS server, 4 bytes each */
    int      (*net_dns)(const char *name, uint8_t ip[4]);   /* a name's address (or a dotted address's): 0 in ip; 1
                                                  asked: net_poll, then ask again with the same name; -2 not found */
    int      (*sock_open)(int type);           /* 1 TCP, 2 UDP: a handle 0-7, or -24 none free */
    int      (*sock_bind)(int h, int port);    /* the local port (any address) */
    int      (*sock_connect)(int h, const uint8_t ip[4], int port);   /* TCP: started, sock_state says when it is made
                                                  (or its error); UDP: the peer for sock_send without an address */
    int      (*sock_listen)(int h, int backlog);   /* TCP: listening on its bound port */
    int      (*sock_accept)(int h, uint8_t ip[4], int *port);   /* a connection to a listening handle: its own handle
                                                  and the peer's address, or -11 none yet */
    int      (*sock_send)(int h, const uint8_t *buf, int n, const uint8_t *ip, int port);   /* TCP: the bytes taken (0:
                                                  no room now; ip unused); UDP: one datagram to ip:port, or the
                                                  connected peer if ip is NULL */
    int      (*sock_recv)(int h, uint8_t *buf, int n, uint8_t *ip, int *port);   /* TCP: up to n bytes, 0 once the
                                                  peer has closed and all is taken; UDP: one datagram (cut to n) and,
                                                  if ip and port are not NULL, its sender; -11 nothing yet */
    int      (*sock_state)(int h);             /* bits: 1 connected, 2 data (or, listening, a connection) waiting, 4
                                                  room to send, 8 the peer closed; or its error */
    int      (*sock_close)(int h);
    /* version 22 (17 Nov 2026, the PC3 book's pin examples): the SD card's activity LED, which is on the front, as a
       program's LED (MicroPython's Pin("LED"); card access lights it too, and puts it out after); and a GP's pin, for a
       program that keeps account of pins by their GP numbers when some pins have two (GP40-46: External.c) */
    int      (*led)(int v);                    /* 1 on, 0 off, -1 left: its state (1 or 0) */
    int      (*gp_pin)(int gp);                /* the connector pin of GPn, 0 if it has none */
    /* version 23 (28 Nov 2026, the web browser): pictures, decoded by LOAD JPG's and LOAD PNG's decoders (cmm2_picture
       above). JPEG: baseline and progressive, 8-bit, grey or YCbCr sampled 4:4:4, 4:2:2, 4:4:0 or 4:2:0, Huffman
       tables 0-1. PNG: 8-bit RGB, RGBA, grey, grey with alpha or indexed, not interlaced. The kind is told by the
       first bytes. 0, or a negative error (CMM2_PICTURE_E* or a file's), io_error saying why */
    int      (*picture_info)(const cmm2_picture *p, cmm2_picture_info *info);   /* its size and kind, from its
                                                  header alone (a file's bytes are read, but none decoded) */
    int      (*picture_decode)(const cmm2_picture *p);   /* every row (or until row gives 0) through p->row */
    /* version 24 (8 Dec 2026, the internet radio, as the PicoMite's loader): the clock set by NTP, as WEB NTP does, in
       OPTION TIMEZONE's offset (and the DS3231 too if OPTION DS3231 is ON), without its message */
    int      (*clock_ntp)(int timeout_ms);     /* waiting up to timeout_ms (0: 5 s) for the answer: 0 set, 1 left alone
                                                  (OPTION TIMEZONE OFF), -4 not set, io_error() saying why (no network
                                                  joined, no answer...), -19 no Wi-Fi here */
    /* version 25 (8 Dec 2026, the internet radio worked without a keyboard, as the PicoMite's loader): a USB touch
       screen */
    int      (*touch)(int t[3]);               /* 1 if a USB touch screen is plugged in, with t: its first contact's x
                                                  and y in the pixels of the mode the screen is in (as TOUCH(X) and
                                                  TOUCH(Y) give them), and 1 while it is touched (x and y are -1 when
                                                  it is not); 0 if there is none (t -1, -1, 0) */
    /* version 26 (9 Dec 2026, the clock in UTC: Src/Clock.c). The clock holds UTC, and datetime's date and time are
       local: UTC with OPTION TIMEZONE's offset and daylight saving rule (the same thing while no zone is set). The C
       library's time() is clock_utc's and its localtime() the zone's (tools/sdk/syscalls.c) */
    long long (*clock_utc)(void);              /* the clock: seconds since 1 January 1970, UTC. A certificate's dates
                                                  are checked against this */
    int      (*clock_zone)(char *tz, int size);   /* the seconds to add to UTC for the local time now, daylight saving
                                                  included. With tz not NULL (size 48 or more): the zone as a POSIX TZ
                                                  string for tzset(), "LCL-1LDT,M3.5.0/2,M10.5.0/3" for OPTION
                                                  TIMEZONE 1, EU; "UTC0" with no zone */
    long long (*clock_to_utc)(long long local);   /* a local date and time (seconds since 1 January 1970, as if it
                                                  were UTC: a file's date from file_stat) as UTC, by the zone's rule
                                                  for that date */
    /* version 27 (14 Dec 2026, the GIT command's module: docs/Git_Plan.md). TLS on a TCP handle, by the firmware's
       own mbedTLS (as WEB's HTTPS): the certificate always checked, against a bundle the program gives, and the
       handshake done before sock_state reports the connection (a refused certificate is an error there instead). The
       bundle and the handles go when the program ends, or when a module goes (RUN, NEW) */
    int      (*tls_ca)(const char *pem, int len);   /* len bytes of PEM certificates, the roots every TLS handle's
                                                  server is checked against from now on (NULL: none); -22 if none of
                                                  it is a certificate, -114 while a TLS handle is open */
    int      (*sock_tls)(int h, const char *host);   /* TCP handle h, before sock_connect, made TLS to host: its name,
                                                  for SNI and for the certificate's check. -22 with no bundle */
};

/* the start of a module's table of functions (CMM2IMG_KIND_MODULE): what the loader itself calls */
typedef struct {
    uint32_t magic;                            /* CMM2MOD_MAGIC */
    uint32_t version;                          /* the table's version, the firmware command's to check */
    void     (*forget)(void);                  /* called before the module goes: its files closed, its work given up */
} cmm2mod_head;
#define CMM2MOD_MAGIC        0x444F4D43u       /* "CMOD" */

/* the firmware's libm (services version 11): the 19 functions the PC3's kernel shares with its programs, in the
   order of bcrun's maths table. Pure functions only: the firmware's strtod and printf allocate from its own heap,
   which a program must never grow, so those stay the program's */
struct cmm2_libm {
    double (*sin)(double), (*cos)(double), (*tan)(double), (*asin)(double), (*acos)(double), (*atan)(double);
    double (*sinh)(double), (*cosh)(double), (*tanh)(double), (*sqrt)(double), (*exp)(double), (*log)(double);
    double (*log10)(double), (*floor)(double), (*ceil)(double), (*fabs)(double);
    double (*pow)(double, double), (*atan2)(double, double), (*fmod)(double, double);
};

#define CMM2_PIN_OFF     0                     /* pin_setup's modes */
#define CMM2_PIN_IN      1
#define CMM2_PIN_OUT     2
#define CMM2_PIN_OD      3                     /* open drain */
#define CMM2_PIN_ANALOG  4
#define CMM2_PULL_NONE   0
#define CMM2_PULL_UP     1
#define CMM2_PULL_DOWN   2

#endif
