/* st_input.c: the Atari ST's keyboard, mouse, joysticks and disk menu on the CMM2's (docs/Atari_ST_Plan.md). MIT License, as esp32ste; the
   key table is its main.c's.

   Keys go by place: the ST's are where a PC's are. Page Up is Help and Page Down Undo; F11 is the disk menu, F12 (or Ctrl+Alt+End) goes back
   to MMBasic, Ctrl+Alt+Del starts the ST again, Ctrl-P or Print Screen saves a picture (the ST is not given that Ctrl-P). The mouse is in port 0. The first gamepad is a joystick in port 1, a second one a joystick
   in port 0: the d-pad or the left stick, any face button fire. On the serial console what is typed is typed on the ST, Ctrl-D is the disk
   menu, Ctrl-P a picture, Ctrl-] goes back to MMBasic. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "st.h"
#include "st_cmm2.h"

static int home_x, home_y;                      /* where the mouse's pointer is put back: the middle */

/* ---- the keyboard ---- */
/* HID keyboard usages (US positions) to the ST's scancodes; 0: no such key */
static const uint8_t usage_to_st[0x68] = {
    [0x04] = 0x1E, [0x05] = 0x30, [0x06] = 0x2E, [0x07] = 0x20, [0x08] = 0x12, [0x09] = 0x21, [0x0A] = 0x22, [0x0B] = 0x23,   /* a-h */
    [0x0C] = 0x17, [0x0D] = 0x24, [0x0E] = 0x25, [0x0F] = 0x26, [0x10] = 0x32, [0x11] = 0x31, [0x12] = 0x18, [0x13] = 0x19,   /* i-p */
    [0x14] = 0x10, [0x15] = 0x13, [0x16] = 0x1F, [0x17] = 0x14, [0x18] = 0x16, [0x19] = 0x2F, [0x1A] = 0x11, [0x1B] = 0x2D,   /* q-x */
    [0x1C] = 0x15, [0x1D] = 0x2C,                                                                                          /* y z */
    [0x1E] = 0x02, [0x1F] = 0x03, [0x20] = 0x04, [0x21] = 0x05, [0x22] = 0x06, [0x23] = 0x07, [0x24] = 0x08, [0x25] = 0x09,   /* 1-8 */
    [0x26] = 0x0A, [0x27] = 0x0B,                                                                                          /* 9 0 */
    [0x28] = 0x1C, [0x29] = 0x01, [0x2A] = 0x0E, [0x2B] = 0x0F, [0x2C] = 0x39,                               /* Return Esc Backspace Tab Space */
    [0x2D] = 0x0C, [0x2E] = 0x0D, [0x2F] = 0x1A, [0x30] = 0x1B, [0x31] = 0x2B, [0x32] = 0x2B,                              /* - = [ ] \ # */
    [0x33] = 0x27, [0x34] = 0x28, [0x35] = 0x29, [0x36] = 0x33, [0x37] = 0x34, [0x38] = 0x35, [0x39] = 0x3A,               /* ; ' ` , . / Caps */
    [0x3A] = 0x3B, [0x3B] = 0x3C, [0x3C] = 0x3D, [0x3D] = 0x3E, [0x3E] = 0x3F, [0x3F] = 0x40, [0x40] = 0x41, [0x41] = 0x42,   /* F1-F8 */
    [0x42] = 0x43, [0x43] = 0x44,                                                                                          /* F9 F10 */
    [0x49] = 0x52, [0x4A] = 0x47, [0x4B] = 0x62, [0x4C] = 0x53, [0x4E] = 0x61,                 /* Insert, Clr/Home, Help, Delete, Undo */
    [0x4F] = 0x4D, [0x50] = 0x4B, [0x51] = 0x50, [0x52] = 0x48,                                                            /* the arrows */
    [0x53] = 0x63, [0x54] = 0x65, [0x55] = 0x66, [0x56] = 0x4A, [0x57] = 0x4E, [0x58] = 0x72,             /* the keypad: Num Lock ( / * - + Enter */
    [0x59] = 0x6D, [0x5A] = 0x6E, [0x5B] = 0x6F, [0x5C] = 0x6A, [0x5D] = 0x6B, [0x5E] = 0x6C, [0x5F] = 0x67, [0x60] = 0x68,   /* 1-8 */
    [0x61] = 0x69, [0x62] = 0x70, [0x63] = 0x71, [0x64] = 0x60, [0x67] = 0x64,                               /* 9 0 . the key left of Z, ) */
};
static const uint8_t modifier_to_st[8] = {0x1D, 0x2A, 0x38, 0, 0x1D, 0x36, 0x38, 0};       /* Ctrl Shift Alt GUI, left then right */
static uint8_t held[128], mute[128];            /* the ST's keys held; those held as the menu went, not the ST's until let go */
static int mute_all, f11_was, del_was;

static void tap(int code) { st_ikbd_key((uint8_t)code, true); st_ikbd_key((uint8_t)code, false); }

static int next_byte(void) {                    /* of an ESC sequence: the serial line may still be bringing it (2 ms is 20 bytes' time) */
    const uint64_t t = cmm2->micros();
    int k;
    while((k = cmm2->con_getc()) < 0 && cmm2->micros() - t < 2000) cmm2->poll();
    return k;
}
/* the next key of the console's queue: a terminal's ESC [ sequences as the USB keyboard's codes (0x80-0x83 the arrows up, down, left, right,
   0x86-0x89 Home End PgUp PgDn, 0x9B F11, 0x9C F12); -1: none */
static int con_key(void) {
    static int after_cr;
    const int k = cmm2->con_getc();
    if(k >= 0) { const int lf = k == '\n' && after_cr; after_cr = k == '\r'; if(lf) return 0; }     /* (CR and LF together are one Enter) */
    if(k != 27) return k;
    const int k2 = next_byte();
    if(k2 < 0) return 27;
    if(k2 != '[' && k2 != 'O') return 0;
    int k3 = next_byte();
    switch(k3) {
    case 'A': return 0x80; case 'B': return 0x81; case 'C': return 0x83; case 'D': return 0x82; case 'H': return 0x86; case 'F': return 0x87;
    }
    if(k3 < '0' || k3 > '9') return 0;
    int v = k3 - '0';
    while((k3 = next_byte()) >= '0' && k3 <= '9') v = v * 10 + k3 - '0';
    switch(v) {
    case 1: case 7: return 0x86; case 4: case 8: return 0x87; case 5: return 0x88; case 6: return 0x89; case 23: return 0x9B; case 24: return 0x9C;
    }
    return 0;
}

static void keyboard(uint64_t t) {
    static uint64_t busy;                       /* when a USB key was last down */
    uint8_t r[8], now[128];
    static int print_was;
    int f11 = 0, del = 0, print = 0;
    const int n = cmm2->keys_raw(r);
    memset(now, 0, sizeof(now));
    if(opt.keys) {                              /* (-keys: each change of the keyboard's report on the console) */
        static uint8_t last[8];
        if(memcmp(r, last, 8)) printf("keys %d: %02X %02X %02X %02X %02X %02X %02X\n", n, r[0], r[2], r[3], r[4], r[5], r[6], r[7]);
        memcpy(last, r, 8);
    }
    const int both = r[0] & 0x11 && r[0] & 0x44;        /* Ctrl and Alt */
    for(int b = 0; b < 8; b++) if(r[0] >> b & 1) now[modifier_to_st[b]] = 1;
    for(int i = 2; i < 8; i++) {
        const uint8_t u = r[i];
        if(u == 0x44) f11 = 1;
        else if(u == 0x45 || (u == 0x4D && both)) input_wants |= WANT_QUIT;
        else if(u == 0x4C && both) del = 1;
        else if(u == 0x46) print = 1;
        else if(u < sizeof(usage_to_st)) now[usage_to_st[u]] = 1;
    }
    now[0] = 0;
    if(f11 && !f11_was) input_wants |= WANT_MENU;
    if(del && !del_was) input_wants |= WANT_RESET;
    if(print && !print_was) input_wants |= WANT_PICTURE;
    f11_was = f11; del_was = del; print_was = print;
    if(mute_all) { memcpy(mute, now, sizeof(mute)); mute_all = 0; }
    if(now[0x19] && r[0] & 0x11 && !held[0x19] && !mute[0x19]) { input_wants |= WANT_PICTURE; mute[0x19] = 1; }         /* (Ctrl-P) */
    for(int c = 1; c < 128; c++) {
        if(mute[c]) { if(now[c]) continue; mute[c] = 0; }
        if(now[c] != held[c]) { st_ikbd_key((uint8_t)c, now[c]); held[c] = now[c]; }
    }
    /* the serial console. A USB key's character comes to this queue as well: it is emptied, not read, while one is down and just after */
    if(n > 0 || r[0]) busy = t;
    const int usb = busy && t - busy < 100000;
    for(int k; (k = con_key()) >= 0; ) {
        if(usb) continue;
        static const uint8_t arrows[4] = {0x48, 0x50, 0x4B, 0x4D};
        if(k == 0x1D || k == 0x9C) input_wants |= WANT_QUIT;
        else if(k == 0x04 || k == 0x9B) input_wants |= WANT_MENU;
        else if(k == 0x10) input_wants |= WANT_PICTURE;
        else if(k == 27) tap(0x01);
        else if(k >= 0x80 && k <= 0x83) tap(arrows[k - 0x80]);
        else if(k == '\r' || k == '\n') st_type("\n");
        else if(k == 8 || k == 127) st_type("\b");
        else if(k == '\t' || (k >= ' ' && k < 127)) { const char s[2] = {(char)k, 0}; st_type(s); }
    }
}

/* ---- the mouse ---- */
/* The firmware keeps its pointer within the screen, so it is put back in the middle after each look, and what it moved is the ST's: a pixel a
   count, as the ST's own mouse gives (-mouse n: n per cent of that) */
static void mouse(void) {
    static int here, rx, ry, was;
    int p[4];
    const int there = cmm2->mouse(p);
    if(opt.keys) {                              /* (-keys: the mouse found or gone, its buttons, and where it has moved to, not more than twice a second) */
        static int last = -2, x, y;
        static uint64_t next;
        const int now = there ? p[2] : -1;
        if(there && here) { x += p[0] - home_x; y += p[1] - home_y; }
        if(now != last) { if(there) printf("mouse: buttons %X\n", now); else printf("mouse: none\n"); last = now; }
        else if((x || y) && cmm2->micros() > next) { printf("mouse: moved %d %d\n", x, y); x = y = 0; next = cmm2->micros() + 500000; }
    }
    if(!there) { if(was) st_ikbd_mouse(0, 0, false, false); here = was = 0; return; }
    if(!here) { here = 1; cmm2->mouse_set(home_x, home_y); return; }
    int dx = p[0] - home_x, dy = p[1] - home_y;
    const int b = p[2] & 3;
    if(dx || dy) cmm2->mouse_set(home_x, home_y);
    rx += dx * opt.mouse; ry += dy * opt.mouse;
    dx = rx / 100; dy = ry / 100;
    rx -= dx * 100; ry -= dy * 100;
    if(dx || dy || b != was) st_ikbd_mouse(dx, dy, b & 1, b & 2);
    was = b;
}

/* ---- the gamepads ---- */
/* one's state as the ST's joystick: bit 0 up, 1 down, 2 left, 3 right, 7 fire; -1: no pad in that slot. DEVICE(GAMEPAD n, B)'s bits: up 7,
   down 5, left 8, right 6, the face buttons 10-13 */
static int pad(int slot) {
    int lx = 128, ly = 128;
    const int b = cmm2->gamepad(slot, &lx, &ly);
    if(opt.keys) {                              /* (-keys: a gamepad's buttons, and its stick in fifths) */
        static int last[9];
        const int now = b < 0 ? 0 : 0x1000000 | (b & 0xFFFF) << 8 | (lx * 5 >> 8 & 15) << 4 | (ly * 5 >> 8 & 15);
        if(slot <= 8 && now != last[slot]) { if(now) printf("gamepad %d: buttons %04X stick %d %d\n", slot, b, lx, ly); else printf("gamepad %d: gone\n", slot); last[slot] = now; }
    }
    if(b < 0) return -1;
    return ((b >> 7 & 1) || ly < 64) | ((b >> 5 & 1) || ly > 192) << 1 | ((b >> 8 & 1) || lx < 64) << 2 | ((b >> 6 & 1) || lx > 192) << 3 |
           ((b >> 10 & 15) != 0) << 7;
}
static int pads_mute;                           /* the menu has gone: nothing until they are let go */
static void pads(void) {
    static int was[2];
    int now[2] = {0, 0}, n = 0;
    for(int slot = 1; slot <= 8 && n < 2; slot++) { const int s = pad(slot); if(s >= 0) now[n++] = s; }
    if(pads_mute) { was[0] = was[1] = 0; if(now[0] | now[1]) return; pads_mute = 0; }
    for(int i = 0; i < 2; i++) if(now[i] != was[i]) { st_ikbd_joystick(1 - i, (uint8_t)now[i]); was[i] = now[i]; }
}

void input_start(int width, int height) { home_x = width / 2; home_y = height / 2; }
void input_poll(void) {
    static uint64_t last;
    const uint64_t t = cmm2->micros();
    if(t - last < 1000) return;
    last = t;
    cmm2->poll();
    if(cmm2->break_take() && opt.frames) input_wants |= WANT_QUIT;          /* (Ctrl-C is the ST's Ctrl and C, but in a test) */
    if(opt.frames && opt.script) return;                                    /* (nor do hands disturb a test with a script) */
    keyboard(t);
    mouse();
    pads();
}

/* ---- the disk menu ----
   F11 at any time, and at the start with no disk or folder given. The ST stops while it is up. A folder's disk images (disk_name) and
   folders, a new blank disk to make there, and the folder itself to be the ST's drive C:, or no longer. A disk chosen is started with, put in
   A: as a disk change, or put in B:. Drawn by the firmware's TEXT in its font 1, 8 x 12, every line whole, so nothing flickers. */
#define MENU_MAX 400
#define COLS     66
#define ROWS     16                             /* of the list */
#define LINES    (ROWS + 8)                     /* with those above and below it */
#define WHITE    0xFFFFFF
#define BLACK    0x000000
#define GREEN    0x00C000
#define GREY     0xC8C8C8
enum { E_UP, E_C, E_NEW, E_DIR, E_FILE };
typedef struct { char name[100]; uint8_t kind; } entry_t;
static entry_t *list;
static int nlist, sel, top, act, act_sel, left_x, top_y;
static char dir[160], msg[96];

static int is_root(const char *d) { return d[0] && d[1] == ':' && (!d[2] || (d[2] == '/' && !d[3])); }
static int is_c(void) { return opt.folder && !strcasecmp(opt.folder, dir); }                /* the folder shown is drive C: */
static void join(char *out, size_t n, const char *d, const char *name) {
    const size_t l = strlen(d);
    snprintf(out, n, "%s%s%s", d, l && d[l - 1] == '/' ? "" : "/", name);
}
static int by_name(const void *a, const void *b) {
    const entry_t *x = a, *y = b;
    return x->kind != y->kind ? x->kind - y->kind : strcasecmp(x->name, y->name);
}
static const char *base(const char *p) { const char *s = p ? strrchr(p, '/') : NULL; return s ? s + 1 : p; }
static int in_drive(const char *path) {         /* the drive with that disk: 0, 1, or -1 */
    for(int i = 0; i < 2; i++) if(st_floppy_path(i) && !strcasecmp(st_floppy_path(i), path)) return i;
    return -1;
}
static void clamp_list(void) {
    if(sel >= nlist) sel = nlist - 1;
    if(sel < 0) sel = 0;
    if(sel < top) top = sel;
    if(sel >= top + ROWS) top = sel - ROWS + 1;
}
static void read_dir(const char *choose) {
    static cmm2_dirent e;
    nlist = 0;
    if(!is_root(dir)) { strcpy(list[nlist].name, ".."); list[nlist++].kind = E_UP; }
    list[nlist].name[0] = 0; list[nlist++].kind = E_C;
    list[nlist].name[0] = 0; list[nlist++].kind = E_NEW;
    const int h = cmm2->dir_open(dir);
    if(h < 0) snprintf(msg, sizeof(msg), "That folder cannot be read");
    else {
        while(nlist < MENU_MAX && cmm2->dir_read(h, &e) > 0) {
            if(e.name[0] == '.' || (!e.is_dir && !disk_name(e.name, e.size)) || strlen(e.name) >= sizeof(list->name)) continue;
            strcpy(list[nlist].name, e.name);
            list[nlist++].kind = e.is_dir ? E_DIR : E_FILE;
        }
        cmm2->dir_close(h);
    }
    qsort(list, nlist, sizeof(*list), by_name);
    sel = top = act = 0;
    for(int i = nlist - 1; i >= 0; i--) if(list[i].kind >= E_DIR) sel = i;           /* (the first folder or disk) */
    if(choose) for(int i = 0; i < nlist; i++) if(list[i].kind >= E_DIR && !strcasecmp(list[i].name, choose)) sel = i;
    clamp_list();
}
static void text(int row, int fg, int bg, const char *s, const char *right) {        /* a whole line of the box */
    char t[COLS + 1];
    int l = (int)strlen(s), n = right ? (int)strlen(right) : 0;
    memset(t, ' ', COLS); t[COLS] = 0;
    if(l > COLS - 1 - (n ? n + 1 : 0)) l = COLS - 1 - (n ? n + 1 : 0);
    memcpy(t + 1, s, l);
    if(n) memcpy(t + COLS - 1 - n, right, n);
    for(int i = 0; i < COLS; i++) if((uint8_t)t[i] < ' ' || (uint8_t)t[i] > 126) t[i] = '?';
    cmm2->gfx_text(left_x, top_y + row * 14, t, "", 1, 1, fg, bg);
    cmm2->gfx_box(left_x, top_y + row * 14 + 12, COLS * 8, 2, 0, bg, bg);
}
static void draw(void) {
    char t[256];
    int row = 0;
    const char *d = dir;
    if(strlen(d) > COLS - 24) d += strlen(d) - (COLS - 24);
    snprintf(t, sizeof(t), "Atari ST disks in %s", d);
    text(row++, WHITE, BLACK, t, NULL);
    for(int i = 0; i < 2; i++) {
        const char *p = st_floppy_path(i);
        snprintf(t, sizeof(t), "%c: %s", 'A' + i, p ? base(p) : "empty");
        text(row++, BLACK, GREY, t, p && st_floppy_write_protected(i) ? "read only" : NULL);
    }
    d = opt.folder ? opt.folder : "no folder";
    if(strlen(d) > COLS - 6) d += strlen(d) - (COLS - 6);
    snprintf(t, sizeof(t), "C: %s", d);
    text(row++, BLACK, GREY, t, NULL);
    text(row++, BLACK, WHITE, "", NULL);
    char full[300];
    if(act) join(full, sizeof(full), dir, list[sel].name);
    const int at = act ? in_drive(full) : -1;
    const char *what[4] = {"Start the ST again with it in A:", at == 0 ? "Take it out of A:" : "Put it in A: (a disk change)",
                           at == 1 ? "Take it out of B:" : "Put it in B:, the second drive", "Leave it"};
    for(int k = 0; k < ROWS; k++, row++) {
        const int j = top + k, on = act ? k - 2 == act_sel : j == sel;
        const char *tag = NULL;
        t[0] = 0;
        if(act) {
            if(k == 0) snprintf(t, sizeof(t), "%s", list[sel].name);
            else if(k >= 2 && k < 6) snprintf(t, sizeof(t), "  %s", what[k - 2]);
        } else if(j < nlist) {
            const entry_t *e = &list[j];
            if(e->kind == E_UP) strcpy(t, ".. (the folder above)");
            else if(e->kind == E_C) strcpy(t, is_c() ? "[ No drive C:, and start the ST again ]" : "[ This folder as drive C:, and start the ST again ]");
            else if(e->kind == E_NEW) strcpy(t, "[ A new blank disk, made here ]");
            else snprintf(t, sizeof(t), "%s%s", e->name, e->kind == E_DIR ? "/" : "");
            if(e->kind == E_FILE) {
                join(full, sizeof(full), dir, e->name);
                const int w = in_drive(full);
                tag = w == 0 ? "A:" : w == 1 ? "B:" : NULL;
            }
        } else if(j == nlist && (!nlist || list[nlist - 1].kind < E_DIR)) strcpy(t, "No disk images (.st .msa .stx .dim .img) or folders here");
        text(row, on ? WHITE : BLACK, on ? GREEN : WHITE, t, tag);
    }
    text(row++, BLACK, WHITE, msg[0] ? msg : disk_error, NULL);
    text(row++, BLACK, GREY, act ? "Enter: do it   Esc: back to the list" : "Enter: choose   Backspace: the folder above", NULL);
    text(row++, BLACK, GREY, "F11: back to the ST   F12: back to MMBasic", NULL);
}
static void go_up(void) {
    if(is_root(dir)) return;
    char name[100];
    char *s = strrchr(dir, '/');
    snprintf(name, sizeof(name), "%s", s ? s + 1 : "");
    if(s) { if(s == dir + 2) s[1] = 0; else *s = 0; }
    read_dir(name);
}
static void new_disk(void) {
    char name[32], full[300];
    cmm2_stat st;
    int n = 1;
    do { snprintf(name, sizeof(name), "blank%d.st", n); join(full, sizeof(full), dir, name); } while(cmm2->file_stat(full, &st) >= 0 && ++n < 100);
    if(n == 100) { snprintf(msg, sizeof(msg), "blank1.st to blank99.st are all here"); return; }
    snprintf(msg, sizeof(msg), "Making %s ...", name);
    draw();
    msg[0] = 0;
    if(!st_floppy_create(full)) { snprintf(msg, sizeof(msg), "%s could not be made here", name); return; }
    read_dir(name);
    act = 1;
    act_sel = st_floppy_path(0) ? 2 : 1;
    snprintf(msg, sizeof(msg), "Made %s, a blank 720 KB disk", name);
}
static int use(void) {                          /* what was chosen for the disk done: 1 if the menu is done with */
    char full[300];
    join(full, sizeof(full), dir, list[sel].name);
    const int at = in_drive(full), drive = act_sel == 2;
    act = 0;
    if(act_sel == 3) return 0;
    if(act_sel > 0 && at == drive) { st_floppy_eject(drive); return 0; }
    if(at >= 0 && at != drive) st_floppy_eject(at);                         /* (one disk is never in both) */
    if(at != drive && !st_floppy_insert(drive, full)) {
        snprintf(msg, sizeof(msg), "%s cannot be used: it is not a disk image, or damaged", list[sel].name);
        return 0;
    }
    disk_error[0] = 0;
    if(act_sel == 0) st_reset();
    printf("atarist: %c: %s%s\n", 'A' + drive, full, act_sel ? "" : ", the ST started again");
    return 1;
}
static int menu_key(int k) {                    /* 1: the menu is done with; 2: so is the program */
    if(!k) return 0;
    if(k == 0x9B) return 1;
    if(k == 0x9C || k == 0x1D) return 2;
    msg[0] = 0;
    const int enter = k == '\r' || k == '\n' || k == 0x83, back = k == 8 || k == 127 || k == 0x82;
    if(act) {
        if(k == 0x80 && act_sel > 0) act_sel--;
        else if(k == 0x81 && act_sel < 3) act_sel++;
        else if(k == 27 || back) act = 0;
        else if(enter) return use();
        return 0;
    }
    if(k == 27) return 1;
    if(k == 0x80) sel--;
    else if(k == 0x81) sel++;
    else if(k == 0x88) sel -= ROWS - 1;
    else if(k == 0x89) sel += ROWS - 1;
    else if(k == 0x86) sel = 0;
    else if(k == 0x87) sel = nlist - 1;
    else if(back) go_up();
    else if(enter) {
        const entry_t *e = &list[sel];
        if(e->kind == E_UP) go_up();
        else if(e->kind == E_C) {
            folder_as_c(is_c() ? NULL : dir);
            printf("atarist: %s%s, the ST started again\n", opt.folder ? "C: " : "no drive C:", opt.folder ? opt.folder : "");
            return 1;
        } else if(e->kind == E_NEW) new_disk();
        else if(e->kind == E_DIR) {
            char sub[300];
            join(sub, sizeof(sub), dir, e->name);
            if(strlen(sub) < sizeof(dir)) { strcpy(dir, sub); read_dir(NULL); }
        } else { act = 1; act_sel = 0; }
    } else if(k > ' ' && k < 127) {             /* a letter: the next name that starts with it */
        for(int i = 1; i <= nlist; i++) {
            const int j = (sel + i) % nlist;
            if(tolower((uint8_t)list[j].name[0]) == tolower(k)) { sel = j; break; }
        }
    }
    clamp_list();
    return 0;
}
int menu_run(int width, int height) {
    static int before;                          /* it has been up: its folder is kept */
    char choose[100] = "";
    if(!list && !(list = malloc(MENU_MAX * sizeof(*list)))) { printf("atarist: no memory for the disk menu\n"); return 0; }
    for(int c = 1; c < 128; c++) if(held[c]) { st_ikbd_key((uint8_t)c, false); held[c] = 0; }           /* (the ST's keys let go) */
    for(int i = 0; i < 2; i++) st_ikbd_joystick(i, 0);
    left_x = (width - COLS * 8) / 2;
    top_y = (height - LINES * 14) / 2;
    const char *p = st_floppy_path(0);
    if(!before) {
        if(cmm2->dir_current(dir, sizeof(dir)) < 0) strcpy(dir, "A:/");
        if(p && strrchr(p, '/')) { snprintf(dir, sizeof(dir), "%.*s", (int)(strrchr(p, '/') - p), p); if(strlen(dir) == 2) strcat(dir, "/"); }
    } else if(sel < nlist && list[sel].kind >= E_DIR) strcpy(choose, list[sel].name);
    before = 1;
    if(p && !strncasecmp(p, dir, strlen(dir))) snprintf(choose, sizeof(choose), "%s", base(p));
    read_dir(choose[0] ? choose : NULL);
    cmm2->gfx_box(left_x - 4, top_y - 4, COLS * 8 + 8, LINES * 14 + 8, 4, BLACK, BLACK);
    while(cmm2->con_getc() >= 0) { }
    int done = 0, dirty = 1, pad_was = 0xFF, hold = 1;              /* hold: F11 is still down from opening it */
    uint64_t again = 0;
    while(!done) {
        uint8_t r[8];
        int f11 = 0;
        cmm2->poll();
        cmm2->break_take();
        if(cmm2->keys_raw(r) > 0) for(int i = 2; i < 8; i++) f11 |= r[i] == 0x44;
        if(!f11) hold = 0;
        for(int k; !done && (k = con_key()) >= 0; ) { if(k == 0x9B && hold) continue; done = menu_key(k); dirty = 1; }
        /* the first gamepad: up, down (held: again every 100 ms after 400), fire to choose, left to go back */
        int now = 0;
        for(int slot = 1; slot <= 8; slot++) { const int s = pad(slot); if(s >= 0) { now = s; break; } }
        const uint64_t t = cmm2->micros();
        int fire = now & ~pad_was;
        if(fire) again = t + 400000;
        else if((now & 3) && t > again) { fire = now & 3; again = t + 100000; }
        pad_was = now;
        if(!done && fire) {
            done = menu_key(fire & 1 ? 0x80 : fire & 2 ? 0x81 : fire & 0x80 ? '\r' : fire & 4 ? 0x82 : 0);
            dirty = 1;
        }
        if(dirty && !done) { draw(); dirty = 0; }
        while(cmm2->micros() < t + 5000) { }
    }
    msg[0] = 0;
    f11_was = del_was = mute_all = pads_mute = 1;           /* (the keys down now are not the ST's until they are let go) */
    input_wants = 0;
    while(cmm2->con_getc() >= 0) { }
    cmm2->mouse_set(home_x, home_y);
    return done == 2;
}
