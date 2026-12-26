/* st_play.c: the Atari ST's picture on the CMM2's screen, and the display as its clock (docs/Atari_ST_Plan.md). In the AXI RAM (make.py), so
   nothing here may be called before cmm2_axi_load(). MIT License, as esp32ste.

   In colour the screen is 720 x 576 at 50 Hz in 16 bits (st_576p.c, in the SDRAM), a row two lines and an ST's pixel two: of the 288 rows the
   ST's 200 from the 42nd, where a television has them, and round them its border as the machine shows it (st_show_borders), 20 pixels each side.
   With -60 it is MODE 8 (640 x 480 at 60 Hz): 240 rows, the 200 with 20 of the border above and below, of which there are as many of the
   picture's own when a program opens it. In black and white it is MODE 19 (720 x 400 at 70 Hz), a row a line, with 40 black pixels each side.
   Rows are made in the AXI RAM, four at a time, those that changed, and the DMA2D copies each batch to the page, one batch waiting at most.

   The display is the clock: a beat (frame_hook) is one of its frames. An ST at 50 Hz runs a frame a beat, one at 60 Hz six in five, of which
   one is not drawn; with -60, five in six beats and a frame a beat. In black and white an ST makes 71.47 and MODE 19 shows 70.11, so one in 52
   is run and not drawn, as is any whose beat has gone by. */
#include <stdio.h>
#include <string.h>
#include "st.h"
#include "st_cmm2.h"
static uint64_t micros(void) { return cmm2->micros(); }

#define BATCH  4
#define MAX_W  720
#define PAD    40                               /* the most of a side a picture without its border leaves */
static int pic_w, above;                        /* a row's pixels; the rows above the ST's 200 */
static volatile uint32_t beats;
static void beat(void) { beats++; }
static st_screen_mode_t m;
static cmm2_video *vid;
static uint32_t keys[400];
static int nrows, first;                        /* the screen's rows; the picture's row its first one shows */
static uint16_t edge[2];                        /* the border's colour, above and below */

/* the display had no pixels in time: bit 1 of the LTDC's status, which stays set. Only a test looks (-frames), and clears it */
#define LTDC_ISR  (*(volatile uint32_t *)0x50001038u)
#define LTDC_ICR  (*(volatile uint32_t *)0x5000103Cu)

static void frame_shape(void) {                 /* where the frame's picture goes */
    const st_screen_mode_t was = m;
    st_get_screen_mode(&m);
    if(was.width != m.width || was.height != m.height || was.hz != m.hz) memset(keys, 0xFF, sizeof(keys));
    nrows = opt.mono ? 400 : vid->height / 2;
    /* 276 rows: a frame with its border, from line 34 of the ST's; the 200 begin at line 63 at 50 Hz, at 34 at 60 */
    first = (m.height == 276 && m.hz == 50 ? 63 - 34 : 0) - above;
    edge[0] = opt.mono ? 0 : st_border_rgb565(0);
    edge[1] = opt.mono ? 0 : st_border_rgb565(m.height - 1);
}
static uint32_t row_key(int r) {
    const int y = first + r;
    return y < 0 || y >= m.height ? 0xB0000000u | edge[y >= m.height] : st_line_key(y);
}
static void make_row(int r, uint16_t *out) {
    static uint16_t line[PAD + 832 + PAD];
    const int y = first + r;
    uint32_t *d = (uint32_t *)out;
    if(y < 0 || y >= m.height) {
        const uint32_t two = edge[y >= m.height] * 0x10001u;
        for(int x = 0; x < pic_w / 2; x++) d[x] = two;
    } else if(m.width == pic_w) st_render_line_rgb565(y, out);
    else {
        /* its middle, as much as there is room for, or with the border's colour each side (the ST at 60 Hz) */
        const int n = m.width >= 640 ? pic_w : pic_w / 2, cut = (m.width - n) / 2;
        const uint16_t *s = line + PAD + cut;
        st_render_line_rgb565(y, line + PAD);
        if(cut < 0) {
            const uint16_t c = st_border_rgb565(y);
            for(int x = 1; x <= -cut; x++) line[PAD - x] = line[PAD + m.width - 1 + x] = c;
        }
        if(n == pic_w) memcpy(out, s, n * 2);
        else for(int x = 0; x < n; x++) d[x] = s[x] * 0x10001u;
    }
}
static uint8_t *row_at(int r) { return opt.mono ? vid->fb + r * vid->pitch + 40 * 2 : vid->fb + 2 * r * vid->pitch; }

static void put_rows(int all, uint32_t *rows) {
    static uint16_t batch[3][BATCH][MAX_W];     /* (a row MAX_W apart, whatever its length) */
    static int b;
    const uint32_t pitch = vid->pitch;
    for(int r0 = 0; r0 < nrows; r0 += BATCH) {
        int changed = all;
        for(int r = r0; r < r0 + BATCH; r++) { uint32_t k = row_key(r); if(k != keys[r]) { keys[r] = k; changed = 1; } }
        if(!changed) continue;
        while(cmm2->dma2d_busy() > 1) { }       /* (the batch before last is out: its buffer is free, and there is room for two) */
        for(int r = 0; r < BATCH; r++) make_row(r0 + r, batch[b][r]);
        uint8_t *to = row_at(r0);
        if(opt.mono) cmm2->dma2d_copy(batch[b], MAX_W * 2, to, pitch, pic_w * 2, BATCH);
        else {
            cmm2->dma2d_copy(batch[b], MAX_W * 2, to, 2 * pitch, pic_w * 2, BATCH);
            cmm2->dma2d_copy_nc(batch[b], MAX_W * 2, to + pitch, 2 * pitch, pic_w * 2, BATCH);
        }
        b = (b + 1) % 3;
        *rows += BATCH;
        input_poll();
    }
}

/* Ctrl-P: the rows as they are now kept for the file, and what became of it said for two seconds at the screen's foot, where the border is */
static void take_picture(void) {
    uint16_t *to = picture_begin(pic_w, nrows, opt.mono ? 1 : 2);
    for(int r = 0; to && r < nrows; r++) make_row(r, to + r * pic_w);
}
static void notice(void) {
    static int left;                            /* frames it stays; its rows are then drawn again */
    if(picture_said[0]) {
        while(cmm2->dma2d_busy()) { }
        cmm2->gfx_text((vid->width - 66 * 8) / 2, vid->height - 24, "                                                                  ", "", 1, 1, 0xFFFFFF, 0);
        cmm2->gfx_text((vid->width - (int)strlen(picture_said) * 8) / 2, vid->height - 24, picture_said, "", 1, 1, 0xFFFFFF, 0);
        picture_said[0] = 0;
        left = 100;
    } else if(left && !--left) for(int r = nrows - 24; r < nrows; r++) keys[r] = 0xFFFFFFFFu;
}

/* a test's end: each line of the page read back, and compared with its row made again */
static void page_check(void) {
    static uint16_t want[MAX_W];
    int right = 0, lines = opt.mono ? 1 : 2;
    uint32_t rows = 0;
    put_rows(1, &rows);
    while(cmm2->dma2d_busy()) { }
    for(int r = 0; r < nrows; r++) {
        make_row(r, want);
        for(int i = 0; i < lines; i++) right += !memcmp(row_at(r) + i * vid->pitch, want, pic_w * 2);
    }
    printf("page read back: %d of %d lines right\n", right, nrows * lines);
}

int st_play(cmm2_video *v) {
    uint32_t rows = 0, shown = 0, skipped = 0, late = 0, starved = 0, seen;
    uint64_t draw = 0, run = 0, most_draw = 0, most = 0, began = micros();
    int owed = 0, fresh = 0, n = 0, said = 0, take = 0;
    const int test = opt.frames > 0;
    vid = v;
    pic_w = opt.mono ? 640 : v->width;
    above = opt.mono ? 0 : opt.hz60 ? 20 : 41;
    memset(keys, 0xFF, sizeof(keys));
    input_start(v->width, v->height);
    st_line_hook = input_poll;
    if(test) LTDC_ICR = 2;
    if(!test && !opt.disk[0] && !opt.folder && !opt.script && menu_run(v->width, v->height)) return 0;
    cmm2->frame_hook(beat);
    seen = beats;
    while(!(input_wants & WANT_QUIT) && !(test && n >= opt.frames)) {
        if(input_wants) {
            const int w = input_wants;
            input_wants = 0;
            if(w & WANT_PICTURE) take = 1;
            if(w & WANT_RESET) { st_reset(); printf("atarist: reset\n"); }
            if(w & WANT_MENU) {
                while(cmm2->dma2d_busy()) { }
                sound_hush();
                if(menu_run(v->width, v->height)) break;
                memset(keys, 0xFF, sizeof(keys));
                fresh = 1;
                seen = beats;
                owed = 0;
            }
        }
        while(beats == seen) input_poll();
        const uint32_t now = beats, passed = now - seen;
        seen = now;
        if(passed > 1) late += passed - 1;
        const uint64_t t0 = micros();
        frame_shape();
        if(fresh) { put_rows(opt.all, &rows); shown++; }
        if(take && !picture_left) { take_picture(); take = 0; }
        notice();
        const uint64_t t1 = micros();
        fresh = 0;
        /* (after a wait, for the card say, at most four frames are made up for) */
        const int part = opt.mono ? 61164 : (m.hz == 60 ? 60000 : 50000) * (opt.hz60 ? 5 : 6) / 5;     /* of a frame, in 60,000ths, that a beat is worth */
        owed += (int)(passed > 5 && !test ? 5 : passed) * part;
        for(; owed >= 60000 && !(test && n >= opt.frames); owed -= 60000) {
            if(fresh) skipped++;
            script_frame(++n);
            st_run_frame(); fresh = 1;
            if(sound_rate > 0) sound_frame();
            disks_frame();
            if(input_wants & ~WANT_PICTURE) break;
        }
        const uint64_t t2 = micros();
        if(test && LTDC_ISR & 2) { starved++; LTDC_ICR = 2; }
        draw += t1 - t0; run += t2 - t1;
        if(t1 - t0 > most_draw) most_draw = t1 - t0;
        if(t2 - t0 > most) most = t2 - t0;
        if((test || opt.stats) && (n / 1000 != said || (test && n >= opt.frames))) {
            said = n / 1000;
            printf("%6d in %lu ms: %lu shown, %lu not, %lu beats late, draw %lu us (%lu most), run %lu, both %lu most, %lu rows, starved %lu\n", n,
                   (unsigned long)((micros() - began) / 1000), (unsigned long)shown, (unsigned long)skipped, (unsigned long)late,
                   (unsigned long)(shown ? draw / shown : 0), (unsigned long)most_draw, (unsigned long)(run / n), (unsigned long)most,
                   (unsigned long)rows, (unsigned long)starved);
            if(sound_rate > 0) {
                int low, gaps;
                sound_report(&low, &gaps);
                printf("       sound %d a second: at least %d waiting (1024 are wanted), %d gaps", sound_rate, low, gaps);
            } else printf("       no sound");
            printf("; a disk's saving %lu us at most\n", (unsigned long)disk_most);
            disk_most = 0;
            most = most_draw = 0;
        }
    }
    cmm2->frame_hook(NULL);
    st_line_hook = NULL;
    while(cmm2->dma2d_busy()) { }
    if(test) { frame_shape(); page_check(); }
    return 0;
}
