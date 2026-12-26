/* main_pc.c: Plumb on a PC, to try it and to test it. In a window (Windows), or without one:
     plumb                      play it
     plumb -auto [FROM TO]      the bot plays the rooms (from 1), and a line is printed for each
     plumb -auto 3 3 -shots DIR N   and every Nth frame is written to DIR as a .bmp
     plumb -auto -rate 25       at so many frames a second (60)
     plumb -monkey ROOM SECONDS anything pressed, in one room
     plumb -look ROOM FILE.bmp [-keys auerUDLR]  the room as it is at the start (0: the front door)
   GPL-2.0 (LICENSE) */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp")
#pragma comment(lib, "user32")
#pragma comment(lib, "gdi32")
#pragma comment(lib, "winmm")
#include "engine.h"
#include "game.h"

static uint8_t pal[768];
static int quiet;

/* ---- what the engine asks for ---- */
static FILE *files[16];
int Sys_FileOpenRead(char *path, int *hndl) {
    int i, n;
    for(i = 1; i < 16 && files[i]; i++) {}
    if(i == 16 || (files[i] = fopen(path, "rb")) == NULL) { *hndl = -1; return -1; }
    fseek(files[i], 0, SEEK_END); n = ftell(files[i]); fseek(files[i], 0, SEEK_SET);
    *hndl = i;
    return n;
}
int Sys_FileOpenWrite(char *path) { int i; for(i = 1; i < 16 && files[i]; i++) {} files[i] = fopen(path, "wb"); return i; }
void Sys_FileClose(int h) { if(h > 0) { fclose(files[h]); files[h] = NULL; } }
void Sys_FileSeek(int h, int pos) { fseek(files[h], pos, SEEK_SET); }
int Sys_FileRead(int h, void *d, int n) { return (int)fread(d, 1, n, files[h]); }
int Sys_FileWrite(int h, void *d, int n) { return (int)fwrite(d, 1, n, files[h]); }
int Sys_FileTime(char *path) { FILE *f = fopen(path, "rb"); if(f) fclose(f); return f ? 1 : -1; }
void Sys_mkdir(char *path) { (void)path; }
void Sys_Error(char *error, ...) { va_list a; va_start(a, error); fprintf(stderr, "Sys_Error: "); vfprintf(stderr, error, a); fprintf(stderr, "\n"); va_end(a); exit(1); }
void Sys_HighFPPrecision(void) {}
void Sys_LowFPPrecision(void) {}
void Sys_Tick(void) {}
double Sys_FloatTime(void) { static LARGE_INTEGER f, s; LARGE_INTEGER n; QueryPerformanceCounter(&n); if(!f.QuadPart) { QueryPerformanceFrequency(&f); s = n; } return (double)(n.QuadPart - s.QuadPart) / f.QuadPart; }

void plat_palette(const uint8_t *rgb) { memcpy(pal, rgb, 768); }
void plat_print(const char *fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); fflush(stdout); }
int plat_save(const char *name, const void *d, int n) { FILE *f = quiet ? NULL : fopen(name, "wb"); if(!f) return 0; n = (int)fwrite(d, 1, n, f); fclose(f); return n; }
int plat_load(const char *name, void *d, int n) { FILE *f = quiet ? NULL : fopen(name, "rb"); if(!f) return 0; n = (int)fread(d, 1, n, f); fclose(f); return n; }

static void bmp(const char *name) {
    static uint8_t h[54 + 1024];
    FILE *f = fopen(name, "wb");
    uint32_t v[] = { sizeof h + SCR_W * SCR_H, 0, sizeof h, 40, SCR_W, SCR_H, 1 | 8 << 16, 0, SCR_W * SCR_H, 2835, 2835, 256, 0 };
    if(!f) return;
    h[0] = 'B'; h[1] = 'M';
    memcpy(h + 2, v, sizeof v);
    for(int i = 0; i < 256; i++) { h[54 + i * 4] = pal[i * 3 + 2]; h[55 + i * 4] = pal[i * 3 + 1]; h[56 + i * 4] = pal[i * 3]; }
    fwrite(h, 1, sizeof h, f);
    for(int y = SCR_H - 1; y >= 0; y--) fwrite(eng_screen + y * SCR_W, 1, SCR_W, f);
    fclose(f);
}

/* ---- the sound: Quake's own ring, played round and round ---- */
#include "quakedef.h"
extern int c_surf;
static HWAVEOUT wave;
static WAVEHDR hdr;
static int16_t ring[16384];
qboolean SNDDMA_Init(void) {
    WAVEFORMATEX f = { WAVE_FORMAT_PCM, 2, 11025, 44100, 4, 16, 0 };
    shm = &sn;                                                      /* (S_Init reads its speed even so) */
    shm->speed = 11025;
    if(quiet || waveOutOpen(&wave, WAVE_MAPPER, &f, 0, 0, 0)) return false;
    shm = &sn;
    shm->splitbuffer = 0; shm->samplebits = 16; shm->speed = 11025; shm->channels = 2; shm->samples = 16384; shm->samplepos = 0;
    shm->submission_chunk = 1; shm->buffer = (unsigned char *)ring;
    hdr.lpData = (LPSTR)ring; hdr.dwBufferLength = sizeof ring; hdr.dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP; hdr.dwLoops = 0xFFFFFFFF;
    waveOutPrepareHeader(wave, &hdr, sizeof hdr);
    waveOutWrite(wave, &hdr, sizeof hdr);
    return true;
}
int SNDDMA_GetDMAPos(void) { MMTIME t; t.wType = TIME_BYTES; waveOutGetPosition(wave, &t, sizeof t); return shm->samplepos = (t.u.cb / 2) & 16383; }
void SNDDMA_Submit(void) {}
void SNDDMA_Shutdown(void) {}

/* ---- the window ---- */
static input in;
static uint8_t down[256];
static int open_, captured;
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
    switch(m) {
        case WM_KEYDOWN:
            if(!(b & 1 << 30)) {
                static const struct { int k; unsigned p; } t[] = { { VK_SPACE, I_ACT }, { VK_RETURN, I_ACT }, { 'U', I_UNDO }, { VK_BACK, I_UNDO }, { 'R', I_RESET }, { VK_ESCAPE, I_ESC },
                    { VK_UP, I_UP }, { VK_DOWN, I_DOWN }, { VK_LEFT, I_LEFT }, { VK_RIGHT, I_RIGHT }, { VK_TAB, I_LEVEL } };
                for(int i = 0; i < 11; i++) if(t[i].k == (int)a) in.press |= t[i].p;
            }
            down[a & 255] = 1;
            return 0;
        case WM_KEYUP: down[a & 255] = 0; return 0;
        case WM_LBUTTONDOWN: if(!captured) { captured = 1; ShowCursor(0); SetCapture(w); } else in.press |= I_ACT; return 0;
        case WM_RBUTTONDOWN: in.press |= I_UNDO; return 0;
        case WM_KILLFOCUS: if(captured) { captured = 0; ShowCursor(1); ReleaseCapture(); } memset(down, 0, sizeof down); return 0;
        case WM_DESTROY: open_ = 0; return 0;
    }
    return DefWindowProcA(w, m, a, b);
}

static int window(void) {
    WNDCLASSA c = { 0 };
    RECT r = { 0, 0, 960, 720 };
    HWND w;
    static struct { BITMAPINFOHEADER h; RGBQUAD c[256]; } bi;
    double then = Sys_FloatTime(), now;
    c.lpfnWndProc = proc; c.hInstance = GetModuleHandleA(NULL); c.lpszClassName = "plumb"; c.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    RegisterClassA(&c);
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    w = CreateWindowA("plumb", "Plumb", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 60, r.right - r.left, r.bottom - r.top, NULL, NULL, c.hInstance, NULL);
    open_ = 1;
    while(open_) {
        MSG m;
        RECT k;
        HDC dc;
        while(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        GetClientRect(w, &k);
        if(captured) {
            POINT p, q = { k.right / 2, k.bottom / 2 };
            ClientToScreen(w, &q);
            GetCursorPos(&p);
            in.mx = (float)(p.x - q.x); in.my = (float)(p.y - q.y);
            SetCursorPos(q.x, q.y);
        }
        in.walk = (float)((down[VK_UP] | down['W']) - (down[VK_DOWN] | down['S']));
        in.side = (float)(down['D'] - down['A']);
        in.turn = (float)(down[VK_RIGHT] - down[VK_LEFT]);
        in.look = (float)(down[VK_PRIOR] - down[VK_NEXT]);
        now = Sys_FloatTime();
        if(now - then < 0.012) { Sleep(1); continue; }
        if(!game_frame(now, (float)(now - then), &in, 1)) break;
        then = now;
        memset(&in, 0, sizeof in);
        bi.h.biSize = sizeof bi.h; bi.h.biWidth = SCR_W; bi.h.biHeight = -SCR_H; bi.h.biPlanes = 1; bi.h.biBitCount = 8; bi.h.biClrUsed = 256;
        for(int i = 0; i < 256; i++) { bi.c[i].rgbRed = pal[i * 3]; bi.c[i].rgbGreen = pal[i * 3 + 1]; bi.c[i].rgbBlue = pal[i * 3 + 2]; }
        dc = GetDC(w);
        StretchDIBits(dc, 0, 0, k.right, k.bottom, 0, 0, SCR_W, SCR_H, eng_screen, (BITMAPINFO *)&bi, DIB_RGB_COLORS, SRCCOPY);
        ReleaseDC(w, dc);
    }
    return 0;
}

static LONG WINAPI fault(EXCEPTION_POINTERS *e) {                  /* where it went wrong, by name */
    CONTEXT *c = e->ContextRecord;
    STACKFRAME64 f = { 0 };
    char b[sizeof(SYMBOL_INFO) + 256];
    SYMBOL_INFO *y = (SYMBOL_INFO *)b;
    HANDLE p = GetCurrentProcess();
    SymInitialize(p, NULL, TRUE);
    fprintf(stderr, "fault %08lx:", e->ExceptionRecord->ExceptionCode);
    f.AddrPC.Offset = c->Eip; f.AddrFrame.Offset = c->Ebp; f.AddrStack.Offset = c->Esp;
    f.AddrPC.Mode = f.AddrFrame.Mode = f.AddrStack.Mode = AddrModeFlat;
    for(int i = 0; i < 8 && StackWalk64(IMAGE_FILE_MACHINE_I386, p, GetCurrentThread(), &f, c, NULL, SymFunctionTableAccess64, SymGetModuleBase64, NULL); i++) {
        DWORD64 d = 0;
        y->SizeOfStruct = sizeof(SYMBOL_INFO); y->MaxNameLen = 255;
        if(SymFromAddr(p, f.AddrPC.Offset, &d, y)) fprintf(stderr, " %s+%d", y->Name, (int)d);
    }
    fprintf(stderr, "\n");
    _exit(3);
}

int main(int argc, char **argv) {
    const char *shots = NULL, *look = NULL, *keys = "";
    int mb = 16, rate = 60, monkey = 0, every = 30, from = -1, to = 0, room = 0, n = 0, rooms;
    double now = 1;
    SetUnhandledExceptionFilter(fault);
    for(int i = 1; i < argc; i++) {
        if(!strcmp(argv[i], "-auto")) { from = 0; to = 999; if(i + 2 < argc && argv[i + 1][0] != '-') { from = atoi(argv[i + 1]) - 1; to = atoi(argv[i + 2]) - 1; } }
        if(!strcmp(argv[i], "-rate") && i + 1 < argc) rate = atoi(argv[i + 1]);
        if(!strcmp(argv[i], "-monkey") && i + 2 < argc) { room = atoi(argv[i + 1]) - 1; monkey = atoi(argv[i + 2]); }
        if(!strcmp(argv[i], "-mem") && i + 1 < argc) mb = atoi(argv[i + 1]);
        if(!strcmp(argv[i], "-shots") && i + 2 < argc) { shots = argv[i + 1]; every = atoi(argv[i + 2]); }
        if(!strcmp(argv[i], "-keys") && i + 1 < argc) keys = argv[i + 1];
        if(!strcmp(argv[i], "-look") && i + 2 < argc) { room = atoi(argv[i + 1]) - 1; look = argv[i + 2]; }
    }
    quiet = from >= 0 || look || monkey;
    eng_init(argc, argv, malloc(mb << 20), mb << 20);
    if((rooms = game_init()) == 0) { fprintf(stderr, "pak0.pak has no rooms\n"); return 1; }
    if(from < 0 && !look && !monkey) return window();
    if(look) {
        input none = { 0 };
        if(room >= 0) game_start(room);
        for(int i = 0; i < 40 + 40 * (int)strlen(keys); i++, now += 1 / 60.0) {      /* -keys: a press every 40 frames */
            static const char k[] = "auerUDLR";
            const char *p = i % 40 == 39 && i / 40 < (int)strlen(keys) ? strchr(k, keys[i / 40]) : NULL;
            static const unsigned b[] = { I_ACT, I_UNDO, I_ESC, I_RESET, I_UP, I_DOWN, I_LEFT, I_RIGHT };
            none.press = p ? b[p - k] : 0;
            if(!game_frame(now, 1 / 60.0f, &none, 1)) break;
        }
        bmp(look);
        return 0;
    }
    if(monkey) {                                                    /* so many seconds of play in the room, a second at a time in a blink */
        game_start(room);
        game_monkey(room * 100 + rate);
        for(n = 0; n < monkey * rate; n++, now += 1.0 / rate) if(!game_frame(now, 1.0f / rate, &in, n % 977 == 0)) break;
        int f, places;
        game_seen(&f, &places);
        printf("room %2d at %d frames a second: %d wrong, %d of %d frames in play, %d places stood in\n", room + 1, rate, game_wrongs(), f, n, places);
        return game_wrongs() != 0;
    }
    game_auto(from, to);
    c_surf = 0;
    for(;; n++, now += 1.0 / rate) {
        char name[260];
        int draw = shots && n % every == 0;
        if(!game_frame(now, 1.0f / rate, &in, draw)) break;
        if(draw) { snprintf(name, sizeof name, "%s/f%05d.bmp", shots, n); bmp(name); }
        if(n > 60 * 60 * 120) { printf("no end to it\n"); return 1; }
    }
    if(shots) printf("%.2f walls drawn afresh a frame, hunk %d KB\n", (double)c_surf / (n / every + 1), Hunk_LowMark() / 1024);
    printf("%d rooms, %d failed\n", rooms, game_failed());
    return game_failed() != 0;
}
