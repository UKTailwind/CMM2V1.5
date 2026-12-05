/* hexen_cmm2.c: Hexen on the Colour Maximite 2, a loadable program (RUN "hexen.app") through frank-idtech1's Hexen (Chocolate Hexen on
   doomgeneric), which make.py fetches: apps/heretic's heretic_cmm2.c, as the games share doomgeneric's layer, with the part of
   frank-idtech1's game selector that one game needs (doomgeneric_Create, the network's stubs, the settings its m_controls.c binds).
   MIT License, as Inc/cmm2img.h; the program built with it is GPL-2.0, as Hexen's source is.

     The picture: MODE 7,8 (320x240, 256 colours: frank-idtech1 draws 240 lines). The game's frame is copied to the page (each line twice: the mode shows each
       one twice) and its palette to the CLUT when it changes. -vsync waits for the display's frame before a copy.
     The keys: KEYDOWN's set, read each tic, its changes made the game's key events. Ctrl fires, Space opens, Shift runs, Alt strafes
       with the arrows, and , and . strafe; / jumps, [ and ] choose an artifact and Enter uses it. A shifted digit or symbol is taken
       as its key.
     The files: the IWAD is hexen.wad in the program's directory, unless -iwad names one (Deathkings: -file hexdd.wad). The
       configuration and the saved games go in the current directory: CHDIR "A:/hexen" first keeps them with the game.
     The sound: as Doom's and Heretic's: the effects mixed here in the firmware's sound stream, the music turned from MUS to MIDI and
       played by the firmware's OPL3 synth with the WAD's own GENMIDI patches. PLAY VOLUME sets the level of both.
     Ctrl-C quits (and stops the BASIC program that ran it). */
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "cmm2.h"
#include "doomgeneric.h"
#include "doomkeys.h"
#include "doomtype.h"
#include "i_video.h"
#include "i_system.h"
#include "i_sound.h"
#include "m_argv.h"
#include "memio.h"
#include "mus2mid.h"
#include "w_wad.h"
#include "z_zone.h"
#include "fui.h"
#include "i_glob.h"

static cmm2_video v;
static uint64_t start;
static int vsync;
static uint32_t frames;
static pixel_t screen[DOOMGENERIC_RESX * DOOMGENERIC_RESY];
pixel_t *DG_ScreenBuffer = NULL;                                     // (frank-idtech1's doomgeneric.c, left out, had it)
extern char *net_player_name, *chat_macros[10];

static void leave(void) { exit(0); }                               // (I_Quit and I_Error return; the list runs last in, first out)

void DG_Init(void) {
    I_AtExit(leave, true);
    if(cmm2->video_mode(7, 8, &v) < 0 || v.width != DOOMGENERIC_RESX || v.height != DOOMGENERIC_RESY) {
        fprintf(stderr, "MODE 7,8 could not be set\n");
        exit(1);
    }
    DG_ScreenBuffer = screen;
    vsync = M_CheckParm("-vsync") > 0;
    start = cmm2->micros();
}

static void keys(void);

void DG_DrawFrame(void) {
    const uint8_t *s = DG_ScreenBuffer;
    uint8_t *d = v.fb;
    int i;
    if(palette_changed) {                                           // (it waits for the next frame, as it is loaded then)
        uint8_t rgb[256 * 3];
        for(i = 0; i < 256; i++) {
            rgb[i * 3] = colors[i].r;
            rgb[i * 3 + 1] = colors[i].g;
            rgb[i * 3 + 2] = colors[i].b;
        }
        cmm2->video_palette(0, 256, rgb);
        palette_changed = false;
    } else if(vsync) cmm2->video_wait();
    for(i = 0; i < DOOMGENERIC_RESY; i++, s += DOOMGENERIC_RESX, d += v.pitch) {
        memcpy(d, s, DOOMGENERIC_RESX);
        if(v.copies == 2) memcpy(d + v.width, s, DOOMGENERIC_RESX);
    }
    frames++;
    keys();
}

void DG_SleepMs(uint32_t ms) {
    uint64_t end = cmm2->micros() + (uint64_t)ms * 1000;
    while(cmm2->micros() < end) {
        keys();                                                     // (the USB devices seen to while it waits)
        cmm2->delay_us(500);
    }
}

uint32_t DG_GetTicksMs(void) { return (uint32_t)((cmm2->micros() - start) / 1000); }

void DG_SetWindowTitle(const char *title) { (void)title; }

/* the keys: each KEYDOWN code held is turned into Doom's key, which is pressed when it joins the set and released when
   it leaves it; the modifiers' bits are Doom's fire, run and strafe keys. Shift changes the codes of the arrows, Del
   and the F keys (0xA0-0xA4, 0xB1-0xBC): they are the same keys, so an arrow stays held when Shift goes down to run
   (it stopped: a user's report on the PicoMite, 4 December 2026, whose fix this is) */
#define KQ 64
static uint16_t kq[KQ];                                             // (pressed << 8) | key
static int kqin, kqout, held[6], mods;                              // held: Doom's keys

static void kput(int pressed, int key) {
    if(key == 0 || (kqin + 1) % KQ == kqout) return;
    kq[kqin] = (uint16_t)(pressed << 8 | key);
    kqin = (kqin + 1) % KQ;
}

static int doomkey(int c, int m) {
    static const char shifted[] = "!1\"2@2#3$4%5^6&7*8(9)0_-+=<,>.?/:;{[}]|\\~`";
    const char *p;
    if(c >= 1 && c <= 26 && (m & 0x22)) return 'a' + c - 1;         // a letter with Ctrl held: its control code
    if(c >= 0xB1 && c <= 0xBC) c -= 0x20;                           // Shift+F1 to F12
    switch(c) {
        case 0x80: case 0xA4: return KEY_UPARROW;                   // (0xA0-0xA4: with Shift)
        case 0x81: case 0xA1: return KEY_DOWNARROW;
        case 0x82: case 0xA2: return KEY_LEFTARROW;
        case 0x83: case 0xA3: return KEY_RIGHTARROW;
        case 0x84: return KEY_INS;
        case 0x7F: case 0xA0: return KEY_DEL;
        case 0x86: return KEY_HOME;
        case 0x87: return KEY_END;
        case 0x88: return KEY_PGUP;
        case 0x89: return KEY_PGDN;
        case 0x08: return KEY_BACKSPACE;
        case 0x09: return KEY_TAB;
        case 0x0A: case 0x0D: return KEY_ENTER;
        case 0x1B: return KEY_ESCAPE;
        case ' ': return KEY_USE;
    }
    if(c >= 0x91 && c <= 0x9A) return KEY_F1 + c - 0x91;           // F1-F10 (Doom's are consecutive), F11, F12
    if(c == 0x9B) return KEY_F11;
    if(c == 0x9C) return KEY_F12;
    if(c >= 'A' && c <= 'Z') return c + 32;
    for(p = shifted; *p; p += 2) if(*p == c) return p[1];
    return c < 0x80 ? c : 0;
}

static void keys(void) {
    int k[7], d[6], i, j, m;
    if(cmm2->poll()) I_Quit();                                      // Ctrl-C (the settings saved, as Doom's quit does)
    cmm2->keys_held(k);
    m = k[6];
    for(j = 0; j < 6; j++) d[j] = k[j] ? doomkey(k[j], m) : 0;
    for(i = 0; i < 6; i++) {                                        // released: no longer in the set
        if(!held[i]) continue;
        for(j = 0; j < 6 && d[j] != held[i]; j++) {}
        if(j == 6) { kput(0, held[i]); held[i] = 0; }
    }
    if((m ^ mods) & 0x22) kput((m & 0x22) != 0, KEY_FIRE);          // Ctrl, either
    if((m ^ mods) & 0x88) kput((m & 0x88) != 0, KEY_RSHIFT);        // Shift
    if((m ^ mods) & 0x11) kput((m & 0x11) != 0, KEY_RALT);          // Alt
    mods = m;
    for(j = 0; j < 6; j++) {                                        // pressed: new in the set
        if(!d[j]) continue;
        for(i = 0; i < 6 && held[i] != d[j]; i++) {}
        if(i < 6) continue;
        for(i = 0; i < 6 && held[i]; i++) {}
        if(i == 6) break;
        held[i] = d[j];
        kput(1, d[j]);
    }
}

int DG_GetKey(int *pressed, unsigned char *key) {
    if(kqin == kqout) keys();
    if(kqin == kqout) return 0;
    *pressed = kq[kqout] >> 8;
    *key = (unsigned char)kq[kqout];
    kqout = (kqout + 1) % KQ;
    return 1;
}

/* the sound effects: voices of Doom's sound lumps (DMX: format 3, the rate, the length, then 8-bit unsigned samples, of
   which DMX played from the lump's 16th byte to 16 before the end), mixed in the stream's fill; a voice is set going
   with the fill held off, and stops by its data going */
#define NVOICE 16
typedef struct { const uint8_t *data; uint32_t pos, end, step; int left, right; } voice_t;   // pos, end: 16.16
typedef struct { const uint8_t *data; uint32_t len, rate; } sfx_t;
static voice_t voice[NVOICE];
static uint32_t rate;                                               // the stream's (0: not started)
static int sfxprefix;
int use_libsamplerate = 0;                                          // (i_sound.c's settings, for libsamplerate: unused)
float libsamplerate_scale = 0.65f;

static void fill(int16_t *buf, uint32_t frames) {
    uint32_t i;
    int v;
    for(i = 0; i < frames; i++) {
        int32_t l = 0, r = 0, s;
        for(v = 0; v < NVOICE; v++) {
            voice_t *x = &voice[v];
            if(x->data == NULL) continue;
            s = x->data[x->pos >> 16] - 128;
            l += s * x->left;
            r += s * x->right;
            if((x->pos += x->step) >= x->end) x->data = NULL;
        }
        l *= 2;                                                     // (a voice at full volume: +-32K)
        r *= 2;
        buf[2 * i] = l > 32767 ? 32767 : l < -32768 ? -32768 : l;
        buf[2 * i + 1] = r > 32767 ? 32767 : r < -32768 ? -32768 : r;
    }
}

static int audio(void) {                                            // the stream started, once
    int r;
    if(rate == 0 && (r = cmm2->audio_start(fill)) > 0) rate = r;
    return rate != 0;
}

static void gains(voice_t *x, int vol, int sep) {                   // vol 0-127; sep 0 (left) to 254 (right)
    int l = 254 - sep, r = sep;
    x->left = vol * (l > 127 ? 127 : l < 0 ? 0 : l) / 127;
    x->right = vol * (r > 127 ? 127 : r < 0 ? 0 : r) / 127;
}

static sfx_t *sfx(sfxinfo_t *s) {                                   // the lump, read when first played and kept
    const uint8_t *d;
    uint32_t n, len;
    sfx_t *x;
    if(s->driver_data) return s->driver_data;
    if(s->lumpnum < 0) return NULL;
    d = W_CacheLumpNum(s->lumpnum, PU_STATIC);
    n = W_LumpLength(s->lumpnum);
    if(n < 8 || d[0] != 3 || d[1] != 0) return NULL;
    len = d[4] | d[5] << 8 | d[6] << 16 | (uint32_t)d[7] << 24;
    if(len > n - 8 || len <= 48 || (x = malloc(sizeof(sfx_t))) == NULL) return NULL;
    x->data = d + 16;
    x->len = len - 32;
    x->rate = d[2] | d[3] << 8;
    s->driver_data = x;
    return x;
}

static boolean snd_init(boolean prefix) { sfxprefix = prefix; return audio(); }
static void snd_shutdown(void) { int v; for(v = 0; v < NVOICE; v++) voice[v].data = NULL; }
static int snd_lump(sfxinfo_t *s) {
    char name[9];
    if(s->link) s = s->link;
    snprintf(name, sizeof(name), sfxprefix ? "ds%s" : "%s", s->name);
    return W_CheckNumForName(name);
}
static void snd_update(void) {}
static void snd_params(int v, int vol, int sep) { if(v >= 0 && v < NVOICE) gains(&voice[v], vol, sep); }
static int snd_start(sfxinfo_t *s, int v, int vol, int sep) {
    sfx_t *x;
    if(!rate || v < 0 || v >= NVOICE || (x = sfx(s)) == NULL) return -1;
    cmm2->audio_lock();
    voice[v].pos = 0;
    voice[v].end = x->len << 16;
    voice[v].step = (x->rate << 16) / rate;
    gains(&voice[v], vol, sep);
    voice[v].data = x->data;
    cmm2->audio_unlock();
    return v;
}
static void snd_stop(int v) { if(v >= 0 && v < NVOICE) voice[v].data = NULL; }
static boolean snd_playing(int v) { return v >= 0 && v < NVOICE && voice[v].data != NULL; }
static void snd_cache(sfxinfo_t *s, int n) { (void)s; (void)n; }

static snddevice_t devices[] = { SNDDEVICE_SB, SNDDEVICE_PAS, SNDDEVICE_GUS, SNDDEVICE_WAVEBLASTER, SNDDEVICE_SOUNDCANVAS,
                                 SNDDEVICE_AWE32, SNDDEVICE_ADLIB, SNDDEVICE_GENMIDI };
sound_module_t DG_sound_module = {
    devices, sizeof(devices) / sizeof(devices[0]), snd_init, snd_shutdown, snd_lump, snd_update, snd_params, snd_start,
    snd_stop, snd_playing, snd_cache,
};

/* the music: each song made a MIDI file in memory (a MUS lump through mus2mid) and played by the firmware's synth,
   with the WAD's GENMIDI patches (Freedoom's are the firmware's own; Doom's differ) */
typedef struct { uint8_t *midi; uint32_t len; } song_t;
static const uint8_t *genmidi;

static boolean mus_init(void) {
    int l = W_CheckNumForName("GENMIDI"), r = M_CheckParmWithArgs("-musicrate", 1);
    if(cmm2->size > offsetof(struct cmm2_services, music_rate))     // the synth's output at half its rate: 37% of the CPU,
        cmm2->music_rate(r ? atoi(myargv[r + 1]) : 2);              // not 50% (-musicrate 1: the full rate)
    if(l >= 0 && W_LumpLength(l) >= 8 + 175 * 36) {
        const uint8_t *g = W_CacheLumpNum(l, PU_STATIC);
        if(memcmp(g, "#OPL_II#", 8) == 0) genmidi = g + 8;
    }
    return audio();
}
static void mus_shutdown(void) { cmm2->music_stop(); }
static void mus_volume(int v) { cmm2->music_volume(v); }
static void mus_pause(void) { cmm2->music_pause(1); }
static void mus_resume(void) { cmm2->music_pause(0); }
static void *mus_register(void *data, int len) {
    song_t *s = calloc(1, sizeof(song_t));
    if(s == NULL) return NULL;
    if(len > 4 && memcmp(data, "MThd", 4) == 0) {                   // a MIDI lump: kept as it is
        if((s->midi = malloc(len)) != NULL) { memcpy(s->midi, data, len); s->len = len; }
    } else {                                                        // MUS
        MEMFILE *in = mem_fopen_read(data, len), *out = mem_fopen_write();
        void *buf;
        size_t n;
        if(!mus2mid(in, out)) {
            mem_get_buf(out, &buf, &n);
            if((s->midi = malloc(n)) != NULL) { memcpy(s->midi, buf, n); s->len = n; }
        }
        mem_fclose(in);
        mem_fclose(out);
    }
    if(s->midi == NULL) { free(s); return NULL; }
    return s;
}
static void mus_unregister(void *h) {
    song_t *s = h;
    if(s) { free(s->midi); free(s); }
}
static void mus_play(void *h, boolean loop) {
    song_t *s = h;
    if(s && rate) cmm2->music_play(s->midi, s->len, loop, genmidi);
}
static void mus_stop(void) { cmm2->music_stop(); }
static boolean mus_playing(void) { return cmm2->music_playing(); }

music_module_t DG_music_module = {
    devices, sizeof(devices) / sizeof(devices[0]), mus_init, mus_shutdown, mus_volume, mus_pause, mus_resume,
    mus_register, mus_unregister, mus_play, mus_stop, mus_playing, NULL,
};

/* frank-idtech1's game selector (doomgeneric.c, game_dispatch.c), for one game: Hexen's D_DoomMain, no network (its client and
   server are left out, as there), and the settings window's values, which its m_controls.c binds to the configuration (the window
   is its board's: none here, so they are only kept in hexen.cfg) */
void M_FindResponseFile(void);
void D_DoomMain(void);

void doomgeneric_Create(int argc, char **argv) {
    myargc = argc;
    myargv = argv;
    M_FindResponseFile();
    DG_Init();
    D_DoomMain();
}

extern const fs_glue_t fs_glue;                                     // (src/hexen/fs_glue.c)
const fs_glue_t *fs_glue_active(void) { return &fs_glue; }
int mouse_invert_y, mouse_invert_x, mouse_novert, mouse_scale = 100, gamepad_dead_zone, gamepad_invert_look, gamepad_swap_sticks,
    show_fps, master_volume = 100, audio_stereo = 1;

void NET_SV_Init(void) {}
void NET_SV_Run(void) {}
void NET_SV_Shutdown(void) {}
void NET_SV_AddModule(void *module) { (void)module; }
void NET_SV_RegisterWithMaster(void) {}
void NET_SV_SendWaitingData(void *addr) { (void)addr; }
boolean NET_CL_Connect(void *addr, void *data) { (void)addr; (void)data; return false; }
void NET_CL_Disconnect(void) {}
void NET_CL_Run(void) {}
void NET_CL_SendTiccmd(void *ticcmd, int tic) { (void)ticcmd; (void)tic; }
boolean NET_CL_GetSettings(void *settings) { (void)settings; return false; }
void NET_CL_LaunchGame(void) {}
void NET_CL_StartGame(void *settings) { (void)settings; }
char *net_player_name;                                              // (net_client.c's, left out; main sets it)
int net_client_connected, net_client_received_wait_data, drone;

/* frank-idtech1's i_video.c asks its board for these three: nothing to do here, as DG_DrawFrame copies each frame to the page as
   it is drawn (no back buffer to wait for), and there is no FPS overlay or F12 settings window */
void DG_WaitBackBuffer(void) {}
void DG_Overlay(void) {}
void DG_CheckSettings(void) {}
void *net_client_wait_data;
char *net_client_reject_reason;

/* no directory listing (i_glob.c's is FatFs's in frank-idtech1): Chocolate Doom's stubs for a system without one, so the autoload
   directories (DeHackEd and WAD files loaded from a directory) find nothing */
glob_t *I_StartGlob(const char *directory, const char *glob, int flags) { (void)directory; (void)glob; (void)flags; return NULL; }
glob_t *I_StartMultiGlob(const char *directory, int flags, const char *glob, ...) { (void)directory; (void)flags; (void)glob; return NULL; }
void I_EndGlob(glob_t *glob) { (void)glob; }
const char *I_NextGlob(glob_t *glob) { (void)glob; return NULL; }

/* what frank-idtech1's board file has beside the game: common's i_system.c does not, and no joystick here */
void *I_Realloc(void *ptr, size_t size) {
    void *p = realloc(ptr, size);
    if(p == NULL && size != 0) I_Error("I_Realloc: failed on reallocation of %i bytes", (int)size);
    return p;
}
void I_SetOPLDriverVer(opl_driver_ver_t ver) { (void)ver; }
void I_InitJoystick(void) {}
void I_BindJoystickVariables(void) {}

static void report(void) {
    uint64_t t = cmm2->micros() - start;
    printf("%lu frames in %lu ms: %lu.%lu frames a second\n", (unsigned long)frames, (unsigned long)(t / 1000),
           (unsigned long)(frames * 1000000ull / t), (unsigned long)(frames * 10000000ull / t % 10));
}

int main(int argc, char **argv) {
    static const char *const wads[] = { "hexen.wad" };
    char **args = malloc((argc + 5) * sizeof(char *)), dir[256], *p;
    static char mb[8];
    int i, n = 0;
    FILE *f;
    for(i = 0; i < argc; i++) args[n++] = argv[i];
    for(i = 1; i < argc && strcmp(argv[i], "-mb"); i++) {}
    if(i == argc) {                                                 // no -mb: the zone as large as the heap allows, up to
        int m = (int)((cmm2_start->heap_size - (512 << 10)) >> 20); // doomgeneric's 6 MB, with 512 KB left for the rest (a
        if(m > 6) m = 6;                                            // G2 gives 6 MB, a G1 about 2)
        snprintf(mb, sizeof(mb), "%d", m);
        args[n++] = "-mb";
        args[n++] = mb;
    }
    for(i = 1; i < argc && strcmp(argv[i], "-iwad"); i++) {}
    if(i == argc) {                                                 // no -iwad: the first IWAD in the program's directory
        strncpy(dir, argv[0], sizeof(dir) - 32);
        dir[sizeof(dir) - 32] = 0;
        p = strrchr(dir, '/');
        if(p == NULL) p = strrchr(dir, '\\');
        if(p == NULL) p = (dir[0] && dir[1] == ':') ? dir + 1 : dir - 1;
        for(i = 0; i < (int)(sizeof(wads) / sizeof(wads[0])); i++) {
            strcpy(p + 1, wads[i]);
            if((f = fopen(dir, "rb")) != NULL) {
                fclose(f);
                args[n++] = "-iwad";
                args[n++] = strdup(dir);
                break;
            }
        }
    }
    args[n] = NULL;
    atexit(report);
    net_player_name = "";                                           // (nothing here sets these, and M_SaveDefaults prints them:
    for(i = 0; i < 10; i++) chat_macros[i] = "";                    // newlib-nano's %s has no check for NULL)
    doomgeneric_Create(n, args);
    for(;;) doomgeneric_Tick();
}
