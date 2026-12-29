/***********************************************************************************************************************
Loadable programs (2 Nov 2026: Peter; a G1 too since 3 Nov). docs/Loader_Plan.md has the design, Inc/cmm2img.h the
file format and the services, tools/sdk the tools that build a program.

  RUN "name.app" [, words]   loads the program into its area, runs it, and goes on with the next statement when it ends
                             (typed at the prompt: back to the prompt). The words after the comma are its argv[1] on.
  RUN "prog.bc" [, words]    a compiled C program: bcrun, the C compiler's runtime, runs it (argv[0] prog.bc)
  RUN "prog.c" [, words]     compiled first by cc.app, to prog.bc beside it, if that is missing or not newer; then run
  CC file$ [, options$]      compiles file$ (prog.c to prog.bc beside it); an error if it does not compile
The C compiler is Peter's Fuzix compiler (4 Nov 2026, apps/cc and docs/C_Compiler_Plan.md): cc.app is a loadable
program in LD_CC_DIR, with the headers in its include/ folder. The runtime, mmbrun (the compiler's bcrun with the BASIC
runtime, so that C and translated BASIC programs alike need nothing on the card), is in the firmware (Peter, 4 Nov 2026:
in bank 2's sector 2 after the options, right after the firmware, in the one .bin) as MmbrunImage (MmbrunImage.c, made
by apps/cc/make.py), and runs where it is (from the SDRAM, instruction cache refills took much of its time): linked for
the flash's .xip and the D2 RAM at CMM2XIP_RAM (cmm2img.h), its .data copied and .bss zeroed, its stack and heap in the
area as a program's. SaveOptions keeps it when it erases the sector (flash.c).

Its area: on a G2, the 8 MB at LOADER_BASE (Memory.h; MPU region 8 makes it executable and write-back cached). A G1 has
no SDRAM to keep for it, so it borrows the heap's largest free run (all but LD_G1_RESERVE of it, from a 64 KB boundary)
while the program runs: the image is moved there by its relocations, and LoaderExec makes the heap executable meanwhile.
From the prompt that is about 4 MB; from a BASIC program, what the program leaves. An image flagged G2 is refused there.

Only a name ending in .APP, .BC or .C is looked at, so RUN of a BASIC program is as it was, and nothing of the BASIC
program in memory is touched.

The program runs on its own stack (the process stack, at the top of its area), so the interrupts keep the main stack in
DTCM, with its heap between its .bss and that stack. LoaderCall switches to it and calls the entry with the start block;
the program comes back by returning, or from any depth through leave(), which goes to LoaderReturn: that puts back the
main stack and the registers LoaderCall saved. The services never raise an MMBasic error (its longjmp would leave the
program's stack in use and its files open): each returns a status. If one is raised all the same, the program ends
first, as if it had left, and the error goes on from there (LoaderError). The files, directories and heap blocks a
program leaves open are closed and freed when it ends. A fault in it restarts the board, as any fault does.

The loader is in bank 2 (the linker script's .bank2): it runs in the foreground only.
***********************************************************************************************************************/
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "Stream.h"
#include "cmm2img.h"
#include "OPLChip.h"
#include "Loader.h"
#include "TTF.h"
#include "PicoMode.h"
#include "USBGamepad.h"
#include "LoaderNet.h"

extern TIM_HandleTypeDef htim16;
extern volatile uint64_t uSecTimer;
extern volatile int MMAbort;
extern volatile int second, minute, hour, day, month, year;
extern char filepath[];
extern char runcmd[];                                               // RUN's text, to a comment (Commands.c)
extern volatile char ConsoleRxBuf[];
extern volatile int ConsoleRxBufHead, ConsoleRxBufTail;
extern UART_HandleTypeDef huart1, huart2, huart4;
extern void CheckKeyboard(void);
extern void SerialConsolePutC(int c);                               // the serial console alone (main.c)
extern volatile uint8_t pagesetdone;                               // set by the LTDC's interrupt at each frame (ltdc.c)
extern const int xres[], yres[];                                    // each mode's size (ltdc.c)
extern int KeyDown[7];                                              // the keys held (KeyboardMap.c)

#define LD_FILES  8
#define LD_DIRS   4
#define LD_BLOCKS 64
#define LD_PRI_FILL (15 << (8 - __NVIC_PRIO_BITS))                  // PendSV's priority (the sound's refill), as BASEPRI masks it
static FIL *ldfile[LD_FILES];                                       // the program's open files, NULL when free
static uint8_t ldmodfile[LD_FILES];                                 // a module's (opened with no program running): its slot + 1
typedef struct {                                                    // a module (see the modules below), one in each slot
    char *block, *heap;                                             // its blocks of MMBasic's heap: its image's, its C library's
    int area;                                                       // 1: in a G2's applications' 8 MB, not the heap
    uint32_t sp, size;                                              // its stack's top; its image's bytes, at start.base
    const cmm2mod_head *head;                                       // its table, while it is there
    cmm2img_start start;
    char name[FF_MAX_LFN + 4];
} ldmod_t;
static ldmod_t ldmod[LOADER_MODS];                                  // LOADER_MOD_SQL's, _USER's, _NN's, _GIT's, _TTS's and _TTF's (Loader.h)
static DIR *lddir[LD_DIRS];
static void *ldblock[LD_BLOCKS];                                    // its blocks of the MMBasic heap (alloc, opl_new)
static uint32_t ldmsp __attribute__((used));                        // the main stack inside LoaderCall, for LoaderReturn
static cmm2img_start ldstart;
#define LD_CC_DIR "A:/cc/"                                          // the C compiler's folder (the release's cc folder)
#define LD_G1_RESERVE 0x40000                                       // a G1's heap left beside the program: the services'
static void *ldarea;                                                // blocks and malloc's arena; ldarea the run it borrows
int LoaderExec;                                                     // 1 while that run is executable (MPU_Config_nCacheable)
volatile int LoaderActive;                                          // 1 while a program runs: CheckAbort leaves a Ctrl-C to it
int LoaderVram;                                                     // 1 while the display memory holds the program's code (the
static int ldlent;                                                  // same); ldlent: a G1's display memory lent (CMM2IMG_FLAG_VRAM)
// A G2's or G3's display memory not shown, lent to a program built --pages (CMM2IMG_FLAG_PAGES: not --vram, whose
// programs set their own modes on a G2) as its heap2 (28 Nov 2026, Peter: the web
// browser, which draws in the mode it is given and has only the page shown, can use the rest): from the end of the page
// shown (ShareNeeded, which the LTDC's pages end at; the start of the SDRAM if none is there) to the compiler's stream
// at 0xD0700000. 5.5 MB in MODE 9,16. Meanwhile no mode can be set (the pages would be laid over it); cleared after,
// as MMBasic's pages are after a MODE. Not lent if the mode is merged (its display made from the pages) or the page
// drawn to is in it. The SDRAM there is normal, cached memory (main.c's MPU regions above ShareNeeded)
static int ldlent2;
static char *ldlent2_at;
static uint32_t ldlent2_size;

// the time in microseconds since start-up: TIM16 counts 0-49999 at 1 MHz and uSecTimer its wraps (CFunctions.c's
// timer()), both read until they agree, so a wrap between the two reads is not lost
uint64_t MicrosNow(void) {
    uint64_t hi;
    uint32_t lo;
    do {
        hi = uSecTimer;
        lo = __HAL_TIM_GET_COUNTER(&htim16);
    } while(hi != uSecTimer);
    return lo + hi * 50000;
}

/*******************************************************************************************
 the services
*******************************************************************************************/
static int ldscreen;                                                // the console's output drawn on the screen too (con_screen)
static void ld_putc(int c) { if(ldscreen) putConsole(c); else SerialConsolePutC(c); }
static void ld_puts(const char *s) { if(ldscreen) MMPrintString((char *)s); else while(*s) SerialConsolePutC(*s++); }
/* A program's con_screen(0) keeps the firmware's own messages (a USB device plugged in, a TFTP transfer) off the screen too,
   as OPTION CONSOLE SERIAL does: they would be drawn over its picture. ldconbit is OptionConsole's screen bit, held here
   meanwhile. BASIC has its console back when the program ends, and while basic_cmd and the like run (what those print or
   set is the program's own doing). SetFont leaves the console's rows and columns alone with it off the screen */
static int ldconbit;
static int ld_conback(void) {                                       // 1 if it was off the screen
    if(!ldconbit) return 0;
    OptionConsole |= ldconbit;
    ldconbit = 0;
    FontMetrics(gui_font);
    return 1;
}
static void ld_conoff(void) { ldconbit |= OptionConsole & 2; OptionConsole &= ~2; }
static void ld_conscreen(int on) {
    ldscreen = on != 0;
    if(!LoaderActive) return;                                       // (a module, inside a statement: BASIC's console)
    if(on) ld_conback(); else ld_conoff();
}
// Ctrl-C (version 5): taken by the program, which handles it, so MMAbort is cleared and the BASIC program goes on
static int ld_breaktake(void) {
    int b = MMAbort != 0;
    MMAbort = 0;
    return b;
}
// getConsole's queue without its CheckAbort (main.c): Ctrl-C is poll()'s to report
static int ld_getc(void) {
    int c = -1;
    USART_TypeDef *u = Option.ConsolePort == 3 ? huart1.Instance : Option.ConsolePort == 1 ? huart2.Instance :
                       Option.ConsolePort == 2 ? huart4.Instance : NULL;
    if(u == NULL) return -1;
    u->CR1 &= ~USART_CR1_RXNEIE;
    if(ConsoleRxBufHead != ConsoleRxBufTail) {
        c = ConsoleRxBuf[ConsoleRxBufTail];
        ConsoleRxBufTail = (ConsoleRxBufTail + 1) % CONSOLE_RX_BUF_SIZE;
    }
    u->CR1 |= USART_CR1_RXNEIE;
    return c;
}
static void ld_delay(uint32_t us) {                                 // (not uSec: its 16-bit count ends early across
    uint64_t end = MicrosNow() + us;                                // TIM16's wrap at 50000)
    while(MicrosNow() < end) {}
}
// the date and time as DATE$ and TIME$ give them: local time (Clock.c). Read from the clock now: the counters are
// what the last TIME$, file or status line left there, which in a program can be long ago
static void ld_datetime(int t[6]) {
    RtcGetTime();
    t[0] = year; t[1] = month; t[2] = day; t[3] = hour; t[4] = minute; t[5] = second;
}
// version 26: the clock itself, UTC, and the zone that makes datetime's local time from it
static long long ld_clockutc(void) { return ClockUTC(); }
static int ld_clockzone(char *tz, int size) { return ZoneTZ(tz, size); }
static long long ld_clocktoutc(long long local) { return ZoneToUTC(local); }

// a name as FatFs takes it: one with a drive kept, "/x" on the current drive, anything else after the current directory.
// 0, or -FR_INVALID_NAME if it would be longer than the 127 characters a path may have (BASIC's "Pathname > 127
// characters"), which the services return: it was cut short there, so a program made, removed or renamed a file under
// a shorter name (tar's long names, 3 Dec 2026)
static int ld_path(const char *name, char *out) {
    int n;
    if(name[0] && name[1] == ':') {
        out[0] = name[0]; out[1] = ':'; out[2] = 0;
        name += 2;
        if(*name != '/' && *name != '\\') strcat(out, "/");
    } else if(*name == '/' || *name == '\\') {
        out[0] = filepath[0]; out[1] = ':'; out[2] = 0;
    } else {
        strcpy(out, filepath);
        if(out[strlen(out) - 1] != '/') strcat(out, "/");
    }
    n = strlen(out);
    while(*name && n < FF_MAX_LFN) { out[n++] = (*name == '\\' ? '/' : *name); name++; }
    out[n] = 0;
    return (*name || n >= FF_MAX_LFN) ? -FR_INVALID_NAME : 0;
}
static int ld_fail(FRESULT r) { return r == FR_OK ? 0 : -(int)r; }
static FIL *ld_fil(int h) { return (h >= 0 && h < LD_FILES) ? ldfile[h] : NULL; }
// a file opened as it is (read, or read and written in place) is given a map of its clusters (FatFs's fast seek): a
// seek, or the next cluster, is then found in the table, not by following the FAT from the file's start over the card's
// SPI each time (Doom seeks to each lump of a 28 MB WAD; the 386 PC to each sector of its disk images, 3 Nov 2026). A
// write or seek past the end drops it (ld_unmap: with it a file cannot grow). 64 entries first, then as many as FatFs
// says it needs; without room it is read as before
static void ld_map(FIL *f) {
    DWORD n = 64, *t;
    FRESULT r;
    while((t = GetInternalMemoryNull(n * sizeof(DWORD))) != NULL) {
        t[0] = n;
        f->cltbl = t;
        if((r = f_lseek(f, CREATE_LINKMAP)) == FR_OK) return;
        f->cltbl = NULL;
        n = t[0];
        FreeMemory(t);
        if(r != FR_NOT_ENOUGH_CORE) return;
    }
}
static void ld_unmap(FIL *f) {
    if(f->cltbl) { FreeMemory(f->cltbl); f->cltbl = NULL; }
}
static void ld_free(FIL *f) {
    if(f->cltbl) FreeMemory(f->cltbl);
    FreeMemory(f);
}

// the slot, plus one, of the module whose code is at ra (the return address of a service it called): a file it opens is
// closed when it goes (SQL's if the call came from neither)
static uint8_t ld_modowner(void *ra) {
    for(int s = 0; s < LOADER_MODS; s++)
        if(ldmod[s].size && (uint32_t)ra - ldmod[s].start.base < ldmod[s].size) return s + 1;
    return LOADER_MOD_SQL + 1;
}

static int ld_open(const char *name, int mode) {
    char p[FF_MAX_LFN + 4];
    BYTE m = 0;
    FRESULT r;
    int h;
    for(h = 0; h < LD_FILES && ldfile[h]; h++) {}
    if(h == LD_FILES) return -FR_TOO_MANY_OPEN_FILES;
    FIL *f = GetInternalMemoryNull(sizeof(FIL));                    // (where BasicFileOpen keeps its own)
    if(f == NULL) return -FR_NOT_ENOUGH_CORE;
    if(mode & CMM2_O_READ) m |= FA_READ;
    if(mode & CMM2_O_WRITE) m |= FA_WRITE | ((mode & CMM2_O_APPEND) ? FA_OPEN_APPEND : (mode & CMM2_O_CREATE) ? FA_CREATE_ALWAYS : FA_OPEN_EXISTING);
    if((r = -ld_path(name, p)) != FR_OK || (r = f_open(f, p, m)) != FR_OK) {
        FreeMemory(f);
        return -(int)r;
    }
    if(!(m & (FA_CREATE_ALWAYS | FA_OPEN_APPEND))) ld_map(f);
    ldfile[h] = f;
    ldmodfile[h] = LoaderActive ? 0 : ld_modowner(__builtin_return_address(0));   // (opened by a module: an application's
                                                                    // end leaves it, the module's own end closes it)
    return h;
}
static int ld_close(int h) {
    FIL *f = ld_fil(h);
    if(f == NULL) return -FR_INVALID_OBJECT;
    FRESULT r = f_close(f);
    ld_free(f);
    ldfile[h] = NULL;
    ldmodfile[h] = 0;
    return ld_fail(r);
}
// A long read or write goes in pieces of LD_PIECE, the network pumped between them if a program using it is due
// (LoaderNet.c's pump: a 700 KB font is about 0.3 s of the card's time, which the radio cannot wait)
#define LD_PIECE 0x4000u
extern void LoaderNetPumpDue(void);
static int32_t ld_read(int h, void *buf, uint32_t n) {
    UINT got = 0, part;
    FIL *f = ld_fil(h);
    if(f == NULL) return -FR_INVALID_OBJECT;
    FRESULT r = FR_OK;
    LoaderNetPumpDue();                                             // (stdio reads a buffer at a time)
    while(got < n) {
        uint32_t k = n - got > LD_PIECE ? LD_PIECE : n - got;
        if((r = f_read(f, (uint8_t *)buf + got, k, &part)) != FR_OK) break;
        got += part;
        if(part < k) break;                                         // (the end of the file)
        if(got < n) LoaderNetPumpDue();
    }
    return r ? -(int)r : (int32_t)got;
}
static int32_t ld_write(int h, const void *buf, uint32_t n) {
    UINT put = 0, part;
    FIL *f = ld_fil(h);
    if(f == NULL) return -FR_INVALID_OBJECT;
    if(f_tell(f) + n > f_size(f)) ld_unmap(f);                     // (the file grows: the FAT is followed again)
    FRESULT r = FR_OK;
    LoaderNetPumpDue();
    while(put < n) {
        uint32_t k = n - put > LD_PIECE ? LD_PIECE : n - put;
        if((r = f_write(f, (const uint8_t *)buf + put, k, &part)) != FR_OK) break;
        put += part;
        if(part < k) break;                                         // (the card full)
        if(put < n) LoaderNetPumpDue();
    }
    return r ? -(int)r : (int32_t)put;
}
static int ld_seek(int h, uint32_t pos) {
    FIL *f = ld_fil(h);
    if(f == NULL) return -FR_INVALID_OBJECT;
    if(pos > f_size(f)) ld_unmap(f);                                // (past the end: as without the map)
    return ld_fail(f_lseek(f, pos));
}
static int32_t ld_tell(int h) { FIL *f = ld_fil(h); return f ? (int32_t)f_tell(f) : -FR_INVALID_OBJECT; }
static int32_t ld_size(int h) { FIL *f = ld_fil(h); return f ? (int32_t)f_size(f) : -FR_INVALID_OBJECT; }
static int ld_sync(int h) { FIL *f = ld_fil(h); return f ? ld_fail(f_sync(f)) : -FR_INVALID_OBJECT; }
// version 19: the file ends at its position. A map of its clusters stays right for what is left of it
static int ld_truncate(int h) { FIL *f = ld_fil(h); return f ? ld_fail(f_truncate(f)) : -FR_INVALID_OBJECT; }
/* the clock's daily alarm (version 21), for MicroPython's ds3231 module: the DS3231's alarm 1 (OPTION DS3231 ON), as
   a PC3's ds3231.py sets it, else the H743 RTC's alarm A (MMBasic uses neither). Polled through its flag. The time is
   local, as datetime's, and both clocks hold UTC (Clock.c), so it is set at that time less the zone's offset as it is
   now: an alarm set before daylight saving changes comes an hour out after it, until it is set again. */
extern RTC_HandleTypeDef hrtc;
static uint8_t ld_bcd(int d) { return (uint8_t)(((d / 10) << 4) | (d % 10)); }
static int ld_rtcalarm(int op, int h, int m, int s) {
    if(op < 0 || op > 3 || (op == 1 && (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59))) return -3;
    if(op == 1 && ZoneInUse()) {
        int at = ((h * 3600 + m * 60 + s - ZoneOffset(ClockUTC())) % 86400 + 86400) % 86400;
        h = at / 3600; m = at % 3600 / 60; s = at % 60;
    }
    if(Option.RTCinstalled) {
        uint8_t c[4];
        if(op == 1) {
            c[0] = ld_bcd(s); c[1] = ld_bcd(m); c[2] = ld_bcd(h); c[3] = 0x80;   // A1M4: any day
            if(DS3231_WR_Reg(0x07, c, 4)) return -1;
        }
        DS3231_RD_Reg(0x0F, c, 1);                                  // status: A1F is bit 0
        if(op == 2) return c[0] & 1;
        if(c[0] & 1) {
            c[0] &= ~1;
            if(DS3231_WR_Reg(0x0F, c, 1)) return -1;
        }
        if(op == 3) return 0;
        DS3231_RD_Reg(0x0E, c, 1);                                  // control: INTCN (bit 2) and A1IE (bit 0)
        c[0] = op == 1 ? (c[0] | 0x05) : (c[0] & ~1);
        return DS3231_WR_Reg(0x0E, c, 1) ? -1 : 0;
    }
    if(op == 2) return __HAL_RTC_ALARM_GET_FLAG(&hrtc, RTC_FLAG_ALRAF) ? 1 : 0;
    __HAL_RTC_ALARM_CLEAR_FLAG(&hrtc, RTC_FLAG_ALRAF);
    if(op == 3) return 0;
    if(op == 0) {
        HAL_RTC_DeactivateAlarm(&hrtc, RTC_ALARM_A);
        return 0;
    }
    RTC_AlarmTypeDef a;
    memset(&a, 0, sizeof(a));
    a.AlarmTime.Hours = h; a.AlarmTime.Minutes = m; a.AlarmTime.Seconds = s;
    a.AlarmMask = RTC_ALARMMASK_DATEWEEKDAY;                        // every day
    a.AlarmSubSecondMask = RTC_ALARMSUBSECONDMASK_ALL;
    a.AlarmDateWeekDaySel = RTC_ALARMDATEWEEKDAYSEL_DATE;
    a.AlarmDateWeekDay = 1;
    a.Alarm = RTC_ALARM_A;
    return HAL_RTC_SetAlarm(&hrtc, &a, RTC_FORMAT_BIN) == HAL_OK ? 0 : -1;
}
static int ld_remove(const char *name) { char p[FF_MAX_LFN + 4]; int r = ld_path(name, p); return r ? r : ld_fail(f_unlink(p)); }
static int ld_rename(const char *from, const char *to) {
    char a[FF_MAX_LFN + 4], b[FF_MAX_LFN + 4];
    int r = ld_path(from, a);
    if(r || (r = ld_path(to, b))) return r;
    return ld_fail(f_rename(a, b));
}
// a file's or directory's details (version 5): FatFs's f_stat, which has no entry for a drive's root ("A:/")
static int ld_stat(const char *name, cmm2_stat *st) {
    char p[FF_MAX_LFN + 4];
    FILINFO fno;
    FRESULT r;
    memset(st, 0, sizeof(*st));
    if((r = -ld_path(name, p)) != FR_OK) return -(int)r;
    if(p[0] && p[1] == ':' && (p[2] == 0 || (p[2] == '/' && p[3] == 0))) {
        DIR d;
        if((r = f_opendir(&d, p)) != FR_OK) return -(int)r;
        f_closedir(&d);
        st->is_dir = 1;
        return 0;
    }
    if((r = f_stat(p, &fno)) != FR_OK) return -(int)r;
    st->is_dir = (fno.fattrib & AM_DIR) != 0;
    st->size = st->is_dir ? 0 : (uint32_t)fno.fsize;
    st->year = (fno.fdate >> 9) + 1980;
    st->month = (fno.fdate >> 5) & 15;
    st->day = fno.fdate & 31;
    st->hour = fno.ftime >> 11;
    st->minute = (fno.ftime >> 5) & 63;
    st->second = (fno.ftime & 31) * 2;
    return 0;
}
static int ld_mkdir(const char *name) { char p[FF_MAX_LFN + 4]; int r = ld_path(name, p); return r ? r : ld_fail(f_mkdir(p)); }
static int ld_opendir(const char *path) {
    char p[FF_MAX_LFN + 4];
    FRESULT r;
    int h;
    for(h = 0; h < LD_DIRS && lddir[h]; h++) {}
    if(h == LD_DIRS) return -FR_TOO_MANY_OPEN_FILES;
    DIR *d = GetInternalMemoryNull(sizeof(DIR));
    if(d == NULL) return -FR_NOT_ENOUGH_CORE;
    if((r = -ld_path(path, p)) != FR_OK || (r = f_opendir(d, p)) != FR_OK) {
        FreeMemory(d);
        return -(int)r;
    }
    lddir[h] = d;
    return h;
}
static int ld_readdir(int h, cmm2_dirent *e) {
    FILINFO fno;
    if(h < 0 || h >= LD_DIRS || lddir[h] == NULL) return -FR_INVALID_OBJECT;
    FRESULT r = f_readdir(lddir[h], &fno);
    if(r != FR_OK) return -(int)r;
    if(fno.fname[0] == 0) return 0;
    strncpy(e->name, fno.fname, sizeof(e->name) - 1);
    e->name[sizeof(e->name) - 1] = 0;
    e->size = (uint32_t)fno.fsize;
    e->is_dir = (fno.fattrib & AM_DIR) != 0;
    return 1;
}
static int ld_closedir(int h) {
    if(h < 0 || h >= LD_DIRS || lddir[h] == NULL) return -FR_INVALID_OBJECT;
    FRESULT r = f_closedir(lddir[h]);
    FreeMemory(lddir[h]);
    lddir[h] = NULL;
    return ld_fail(r);
}

// the USB devices and keyboards seen to as routinechecks() does, without its SD card and GUI checks (either can raise
// an error); 1 once Ctrl-C has been pressed. MMAbort is left set, so when the program ends the BASIC program that ran
// it stops as well, as at any Ctrl-C (clearing it here let a RUN in a loop go on to the next program, 2 Nov)
static int ld_poll(void) {
    routinechecks(1);                                               // what the interpreter does between statements: the USB
    return MMAbort != 0;                                            // keyboard, and the card check that refills a player (PLAY
}                                                                   // MODFILE through basic_cmd: the music was slow, 4 Nov 2026)
static uint32_t ld_cpuhz(void) { return SystemCoreClock; }
void *LoaderAlloc(uint32_t size) {
    int i;
    for(i = 0; i < LD_BLOCKS && ldblock[i]; i++) {}
    if(i == LD_BLOCKS) return NULL;
    return ldblock[i] = GetMemoryNull(size);
}
void LoaderRelease(void *p) {
    int i;
    for(i = 0; i < LD_BLOCKS; i++)
        if(p != NULL && ldblock[i] == p) {
            FreeMemory(p);
            ldblock[i] = NULL;
        }
}
// the firmware's OPL3 synth for a program (ymfm: OPLChip.cpp): its own chips, on the heap (PLAY OPL's is OPL.c's)
static void *ld_oplnew(uint32_t rate) {
    void *c = LoaderAlloc(OPLChipSize());
    if(c) OPLChipInit(c, rate);
    return c;
}
static void ld_oplwrite(void *chip, uint32_t reg, uint32_t value) { OPLChipWrite(chip, reg & 0x1FF, value); }
static void ld_oplgen(void *chip, int16_t *buf, uint32_t frames) { OPLChipGenerate(chip, buf, frames); }
static void ld_oplfree(void *chip) { if(chip) { OPLChipDone(chip); LoaderRelease(chip); } }

// the screen (version 2): MODE's checks made here, so setmode raises no error; the mode and palette BASIC had are put
// back by LoaderRun when the program ends
static int ldpalette;                                               // the program changed the palette
static int ldvmode;                                                 // the program set a mode: the screen was its
static void ld_frame(void) {                                       // the next frame's start, or 50 ms
    uint64_t end = MicrosNow() + 50000;
    pagesetdone = 0;
    while(!pagesetdone && MicrosNow() < end) {}
}
static int ld_dma2dbusy(void);
/* Depth 12 (version 17, Peter 9 Nov 2026, for an Amiga's 12-bit colours): the mode laid out as 16-bit, two bytes a
   pixel, and the LTDC's layer shown as ARGB4444 with its constant alpha (255) in place of each pixel's, so 0x0RGB is a
   pixel as it stands. One layer, so the same traffic as 16-bit, where MMBasic's 12-bit mode reads two (its pages 0 and
   1, and its second page would be laid in a G1's display memory lent to the program). MMBasic's state stays 16-bit:
   its drawing services and the console on the screen colour in RGB565, which shows wrongly but for black and white.
   The next setmode (another video_mode, or MMBasic's mode put back when the program ends) sets the layer again. */
static int ld_vscaled(int mode, int depth, int scale, cmm2_video *v) {
    if(mode < 1 || mode > MAX_MODES || (depth != 8 && depth != 12 && depth != 16) || (scale != 1 && scale != 2)) return -1;
    const int lay = depth == 12 ? 16 : depth;                       // (the depth the mode is laid out in)
    if(mode == 16 && !(G1Hardware == 0 && HAL_GetREVID() != 0x1003)) return -1;
    if(lay == 16 && (mode == 15 || mode == 16)) return -1;          // (MODE's rule: 8 and 1-bit only)
    if(scale == 2 && (mode == 3 || mode == 5 || mode == 6 || mode == 7 || mode == 12 || mode == 13 || mode == 17))
        return -1;                                                  // (their lines shown twice already: ltdc.c's ModeRowScale)
    if(VideoColour != lay && PageTable[WPN].address != NULL) return -2;     // (a FRAMEBUFFER of another depth)
    if(ldlent2) return -1;                                          // (a G2's display memory lent: no new pages over it)
    if(ldlent) {                                                    // the display memory lent: page 0 must be in the internal
        uint32_t bytes = (uint32_t)(xres[mode] / scale) * (yres[mode] / scale) * (lay / 8);     // RAM (pagegen puts it there
        if(scale == 2 || ModeRowScale(mode) == 2) bytes *= 2;       // while it fits), not in the 3 MB the program has
        if(bytes > 0x80000) return -1;
    }
    uint32_t old = __get_BASEPRI();
    __set_BASEPRI(LD_PRI_FILL);                                     // (no refill or frame hook: setmode turns the MPU off for
    while(ld_dma2dbusy()) {}                                        // a moment, when the program's code in SDRAM can't be
    if(scale > 1) {                                                 // fetched; and no copy into the pages as they are laid
        ModeReqW = xres[mode] / scale;                              // out again). The smaller display is made as OPTION
        ModeReqH = yres[mode] / scale;                              // PICOMITE makes its modes (PicoMode.c): the pixel clock
        ModeReqHs = ModeReqVs = scale;                              // divided, each row shown twice, the pages holding it twice
    }
    setmode(mode, lay, 0, 0);
    if(depth == 12) {                                               // the layer as ARGB4444, its constant alpha the pixels':
        extern LTDC_HandleTypeDef hltdc;                            // through the HAL's own copy of the layer, so that a
        LTDC_LayerCfgTypeDef c = hltdc.LayerCfg[0];                 // later HAL_LTDC_SetAddress keeps it
        c.PixelFormat = LTDC_PIXEL_FORMAT_ARGB4444;
        c.Alpha = 255;
        c.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
        c.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
        HAL_LTDC_ConfigLayer(&hltdc, &c, 0);
    }
    __set_BASEPRI(old);
    v->fb = PageTable[0].address;
    v->width = PageTable[0].xmax;
    v->height = PageTable[0].ymax;
    v->copies = PageTable[0].expand ? 2 : 1;                        // (a doubled mode's page holds each line twice: Draw.c)
    v->bpp = depth;
    v->pitch = v->width * (lay / 8) * v->copies;
    memset(v->fb, 0, v->pitch * v->height);                         // (the same mode again is not cleared by setmode)
    ldvmode = 1;
    return 0;
}
static int ld_vmode(int mode, int depth, cmm2_video *v) { return ld_vscaled(mode, depth, 1, v); }
static int ld_palette(int start, int count, const uint8_t *rgb) {
    int i;
    if(VideoColour != 8 || start < 0 || count < 0 || start + count > 256) return -1;
    for(i = 0; i < count; i++, rgb += 3) CLUT[start + i] = (uint32_t)rgb[0] << 16 | rgb[1] << 8 | rgb[2];
    ld_frame();
    HAL_LTDC_ConfigCLUT(&hltdc, CLUT, 256, 0);
    ldpalette = 1;
    return 0;
}
/* the sound stream (version 3): each buffer made by the program's fill in PendSV, at the lowest priority, which the
   sample interrupt pends as it changes buffer (stm32h7xx_it.c, MOD's branch); the program's music added (OPL.c), then
   PLAY VOLUME's level and the DACs' scale, as MOD's buffers are made. The refill is held off (BASEPRI at PendSV's
   level) while the program or a service changes what it uses */
#define LD_FRAMES   1024                                            // a buffer: 23 ms
extern TIM_HandleTypeDef htim4;
extern volatile int swingbuf, nextbuf, ppos, wav_filesize;
extern uint16_t *ibuff1, *ibuff2;
extern int nchannels;
extern void i2convert(int16_t *ibuff, int16_t *sbuff, int count);
static void (*ldfill)(int16_t *buf, uint32_t frames);

/* V8: by DMA (Audio.c's DACDMAStart), not TIM4's interrupt: dacdma's two halves of LD_FRAMES words, each DAC1's two
   channels as the interrupt wrote them (2000 + 1900 a full sample, stm32h7xx_it.c's MOD branch), the half the DMA has
   just played made again in PendSV (ld_dmahalf, from its interrupt). The interrupt's buffers, sbuff1 and sbuff2, are kept
   for the frames as the program, the music and PLAY VOLUME make them */
extern uint32_t *dacdma, *hdmistream;
extern void DACDMAStart(uint32_t *buf, int frames, void (*half)(int));
static volatile uint8_t ld_dmafree[2];

/* a G3 (HdmiAudio.c): i2convert's samples are at full level, not half, and are kept in hdmistream as well, laid out as
   dacdma, which HDMI's interrupt takes at the DACs' DMA's position (HdmiStream: the two run at one rate) */
static void ld_make_dma(int h) {
    int16_t *s = (int16_t *)sbuff1;
    uint32_t *d = dacdma + h * LD_FRAMES;
    ldfill(s, LD_FRAMES);
    OPLStreamMix(s, LD_FRAMES);
    i2convert(s, s, LD_FRAMES * 2);
    if(BtRing) {                                                    // OPTION AUDIO BLUETOOTH: to the speaker as well
        const int up = HdmiRate ? 1 : 2;                            // (i2convert's are at half level, but for a G3's)
        for(int i = 0; i < LD_FRAMES; i++) BtPut(s[2 * i] * up, s[2 * i + 1] * up);
    }
    if(HdmiRate) {
        uint32_t *hd = hdmistream ? hdmistream + h * LD_FRAMES : NULL;
        for(int i = 0; i < LD_FRAMES; i++) {
            const int32_t l = s[2 * i], r = s[2 * i + 1];
            d[i] = (uint32_t)DAC_CH1(HDMI_DAC2(l), HDMI_DAC2(r)) | (uint32_t)DAC_CH2(HDMI_DAC2(l), HDMI_DAC2(r)) << 16;
            if(hd) hd[i] = (uint16_t)l | (uint32_t)r << 16;
        }
    } else for(int i = 0; i < LD_FRAMES; i++) {
        const int32_t l = s[2 * i], r = s[2 * i + 1];
        d[i] = (uint32_t)DAC_CH1(2000 + (l * 1900) / 32768, 2000 + (r * 1900) / 32768)
             | (uint32_t)DAC_CH2(2000 + (l * 1900) / 32768, 2000 + (r * 1900) / 32768) << 16;
    }
    SCB_CleanDCache_by_Addr((uint32_t *)d, LD_FRAMES * 4);         // (the DMA reads the SRAM, not the cache)
}
static void ld_dmahalf(int h) {                                     // (DMA1 stream 0's interrupt: half h played)
    ld_dmafree[h] = 1;
    SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
}
void LoaderPendSV(void) {                                           // the half the DMA has just played made again
    if(CurrentlyPlaying >= P_STREAM && ldfill && dacdma)   // (PLAY TTS's too: TTS.c)
        for(int h = 0; h < 2; h++) if(ld_dmafree[h]) { ld_dmafree[h] = 0; ld_make_dma(h); }
    if(LoaderFramePend) {                                           // and a frame's start: the program's hook (version 6)
        void (*fn)(void) = LoaderFrameFn;
        LoaderFramePend = 0;
        if(fn) fn();
    }
}
static void ld_alock(void) { __set_BASEPRI(LD_PRI_FILL); __ISB(); }
static void ld_aunlock(void) { __set_BASEPRI(0); }
static void ld_astop(void) {
    uint32_t old = __get_BASEPRI();
    __set_BASEPRI(LD_PRI_FILL);
    if(CurrentlyPlaying >= P_STREAM) CloseAudio(1);                 // the timer stopped, the buffers and the synth freed
    ldfill = NULL;
    __set_BASEPRI(old);
}
int LoaderSound(void (*fill)(int16_t *buf, uint32_t frames), int as) {
    if(fill == NULL) return -1;
    if(CurrentlyPlaying != P_NOTHING) return -2;
    sbuff1 = GetInternalMemoryNull(LD_FRAMES * 4);
    sbuff2 = GetInternalMemoryNull(LD_FRAMES * 4);
    dacdma = GetInternalMemoryNull(LD_FRAMES * 8);                 // (the D2 SRAM: DMA1 reaches it)
    if(!sbuff1 || !sbuff2 || !dacdma) {
        FreeMemorySafe((void **)&sbuff1); FreeMemorySafe((void **)&sbuff2); FreeMemorySafe((void **)&dacdma); return -3;
    }
    ibuff1 = (uint16_t *)sbuff1;
    ibuff2 = (uint16_t *)sbuff2;
    htim4.Init.Prescaler = HdmiPsc(44100, (PeripheralBusSpeed / 2) / 44100 - 1);   // (as PLAY OPL sets it: OPLRate is
                                                                    // what it gives; a G3's is the SAI's rate: HdmiAudio.c)
    htim4.Instance->PSC = htim4.Init.Prescaler;
    HAL_NVIC_SetPriority(PendSV_IRQn, 15, 0);                       // (CubeMX left it at 0, the highest: it was unused)
    ldfill = fill;
    playreadcomplete = 0;
    nchannels = 2;
    wav_filesize = LD_FRAMES * 2;
    ppos = 0;
    bcount[1] = bcount[2] = 0;
    swingbuf = 1;
    nextbuf = 2;
    ld_dmafree[0] = ld_dmafree[1] = 0;
    if(HdmiRate) hdmistream = GetInternalMemoryNull(LD_FRAMES * 8);   // (a G3: without it, no HDMI for the stream)
    ld_make_dma(0);
    ld_make_dma(1);
    CurrentlyPlaying = as;
    DACDMAStart(dacdma, LD_FRAMES, ld_dmahalf);
    HdmiStreamFrames = 2 * LD_FRAMES;
    HdmiStream = hdmistream;
    if(HAL_TIM_Base_Start(&htim4) != HAL_OK) { ld_astop(); return -4; }   // (no interrupt: the DMA's)
    return (int)OPLRate();
}
static int ld_astart(void (*fill)(int16_t *buf, uint32_t frames)) { return LoaderSound(fill, P_STREAM); }
static int ld_mplay(const void *midi, uint32_t size, int loop, const uint8_t *bank) {
    uint32_t old = __get_BASEPRI();
    int r;
    __set_BASEPRI(LD_PRI_FILL);
    r = OPLStreamPlay(midi, size, loop, bank, LD_FRAMES);
    __set_BASEPRI(old);
    return r;
}

static void ld_mrate(int n) {
    uint32_t old = __get_BASEPRI();
    __set_BASEPRI(LD_PRI_FILL);                                     // (not while the refill is making the music)
    OPLStreamDivide(n);
    __set_BASEPRI(old);
}

// the mouse (version 4): MM.MOUSE's, its state the driver's (USBMouse.c, mouse.c), in the screen's pixels. OPTION MOUSE
// 0's PS/2 mouse, if it did not answer at boot, is started as MM.MOUSE and GUI CURSOR LINK MOUSE start it: once in a run
// (a try with no mouse takes half a second), at the program's first look (a program's PS/2 mouse worked only after BASIC
// had started it: 3 Nov 2026)
extern volatile struct s_nunstruct mousestruct[4];
static int ldmousetried;
static int ld_mousechan(void) {
    int c = MouseOpenChannel();
    if(c < 0 && !ldmousetried) {
        ldmousetried = 1;
        if(MouseOptionStart()) c = 0;
    }
    return c;
}
static int ld_mouse(int m[4]) {
    int c = ld_mousechan();
    if(c < 0) { m[0] = m[1] = m[2] = m[3] = 0; return 0; }
    m[0] = mousestruct[c].ax;
    m[1] = mousestruct[c].ay;
    m[2] = mousestruct[c].x0;
    m[3] = mousestruct[c].az;
    return 1;
}
static void ld_mouseset(int x, int y) {
    int c = ld_mousechan();
    if(c < 0) return;
    mousestruct[c].ax = x < 0 ? 0 : x >= HRes ? HRes - 1 : x;
    mousestruct[c].ay = y < 0 ? 0 : y >= VRes ? VRes - 1 : y;
}

extern uint8_t KeyRaw[8];                                           // the keyboard's last report (USBKeyboard.c)
static int ld_keysraw(uint8_t r[8]) {                              // (version 9)
    int i, n = 0;
    memcpy(r, KeyRaw, 8);
    for(i = 2; i < 8; i++) if(r[i] >= 4) n++;                     // (1-3 are a keyboard's errors, not keys)
    return n;
}
static int ld_keys(int keys[7]) {
    int i, n = 0;
    for(i = 0; i < 7; i++) keys[i] = KeyDown[i];
    for(i = 0; i < 6; i++) if(keys[i]) n++;
    return n;
}

/* a display in the program's memory (version 6): its frame hook called in PendSV after the LTDC's interrupt at the start
   of each frame's blanking (ltdc.c sees LoaderFrameFn and pends it: this bank may not be fetched from there), and the
   DMA2D's copies, which it may queue there. Up to 3 wait; the DMA2D's interrupt starts each after the one before. The
   firmware leaves the DMA2D alone (CubeMX's init is not called), so it is the program's */
void (*volatile LoaderFrameFn)(void);
volatile int LoaderFramePend;
static void ld_framehook(void (*fn)(void)) {
    HAL_NVIC_SetPriority(PendSV_IRQn, 15, 0);                       // (below every other, as for the sound)
    LoaderFramePend = 0;
    LoaderFrameFn = fn;
}

#define LD_JOBS 4
static struct { uint32_t src, dst, fgor, oor, nlr, cm; } ldjob[LD_JOBS];
static volatile int ldjobin, ldjobout;                              // the queue: the next free, and the one running
static void ld_dma2dgo(int j) {
    DMA2D->FGMAR = ldjob[j].src;
    DMA2D->OMAR = ldjob[j].dst;
    DMA2D->FGOR = ldjob[j].fgor;
    DMA2D->OOR = ldjob[j].oor;
    DMA2D->NLR = ldjob[j].nlr;
    DMA2D->FGPFCCR = ldjob[j].cm;
    DMA2D->OPFCCR = ldjob[j].cm;
    DMA2D->CR = DMA2D_CR_TCIE | DMA2D_CR_TEIE | DMA2D_CR_CEIE | DMA2D_CR_START;   // (memory to memory: MODE 0)
}
void LoaderDMA2D(void) {                                            // the DMA2D's interrupt: a copy done, the next started
    DMA2D->IFCR = DMA2D_IFCR_CTCIF | DMA2D_IFCR_CTEIF | DMA2D_IFCR_CCEIF;
    if(ldjobout == ldjobin) return;
    ldjobout = (ldjobout + 1) % LD_JOBS;
    if(ldjobout != ldjobin) ld_dma2dgo(ldjobout);
}
static int ld_dma2dbusy(void) { return (ldjobin - ldjobout + LD_JOBS) % LD_JOBS; }
static int ld_dma2dput(const void *src, uint32_t sp, void *dst, uint32_t dp, uint32_t w, uint32_t h, int clean) {
    uint32_t s = (uint32_t)src, d = (uint32_t)dst, px = ((s | d | sp | dp | w) & 3) ? 2 : 4, a, next;
    if(((s | d | sp | dp | w) & 1) || sp < w || dp < w || w / px > 0x3FFF || (sp - w) / px > 0x3FFF ||
       (dp - w) / px > 0x3FFF || h > 0xFFFF) return -1;
    if(w == 0 || h == 0) return 0;
    a = s & ~31u;                                                   // the source from the cache to the SDRAM, which the DMA2D reads
    if(clean) SCB_CleanDCache_by_Addr((uint32_t *)a, (int32_t)((s - a + sp * (h - 1) + w + 31) & ~31u));
    if(!(RCC->AHB3ENR & RCC_AHB3ENR_DMA2DEN)) {
        __HAL_RCC_DMA2D_CLK_ENABLE();
        HAL_NVIC_SetPriority(DMA2D_IRQn, 14, 0);                    // (above the frame hook's PendSV, which may wait for it)
        HAL_NVIC_EnableIRQ(DMA2D_IRQn);
    }
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    next = (ldjobin + 1) % LD_JOBS;
    if(next == ldjobout) { __set_PRIMASK(primask); return -1; }     // (3 waiting)
    ldjob[ldjobin].src = s;
    ldjob[ldjobin].dst = d;
    ldjob[ldjobin].fgor = (sp - w) / px;
    ldjob[ldjobin].oor = (dp - w) / px;
    ldjob[ldjobin].nlr = (w / px) << DMA2D_NLR_PL_Pos | h;
    ldjob[ldjobin].cm = px == 4 ? 0 : 2;                            // ARGB8888 or RGB565: only its size matters, unconverted
    int idle = ldjobin == ldjobout;
    ldjobin = next;
    if(idle) ld_dma2dgo(ldjobout);
    __set_PRIMASK(primask);
    return 0;
}
static int ld_dma2dcopy(const void *src, uint32_t sp, void *dst, uint32_t dp, uint32_t w, uint32_t h) {
    return ld_dma2dput(src, sp, dst, dp, w, h, 1);
}
static int ld_dma2dcopync(const void *src, uint32_t sp, void *dst, uint32_t dp, uint32_t w, uint32_t h) {   // (version 18)
    return ld_dma2dput(src, sp, dst, dp, w, h, 0);
}
static void ld_dma2dstop(void) {                                    // (the program's end: its copies dropped)
    if(!(RCC->AHB3ENR & RCC_AHB3ENR_DMA2DEN)) return;
    HAL_NVIC_DisableIRQ(DMA2D_IRQn);
    if(DMA2D->CR & DMA2D_CR_START) {
        DMA2D->CR |= DMA2D_CR_ABORT;
        uint64_t end = MicrosNow() + 10000;
        while((DMA2D->CR & DMA2D_CR_START) && MicrosNow() < end) {}
    }
    DMA2D->IFCR = DMA2D_IFCR_CTCIF | DMA2D_IFCR_CTEIF | DMA2D_IFCR_CCEIF;
    ldjobin = ldjobout = 0;
    __HAL_RCC_DMA2D_CLK_DISABLE();
}

/* I/O (version 7), by the PicoMite's GP numbers (External.c's map). The firmware's own routines do the work: ExtCfg,
   PinAnalogRaw, cmd_pwm, i2cEnable, I2CTransfer, cmd_spi1, SerialOpen... An MMBasic error one of them raises is caught
   by ld_try as ON ERROR SKIP catches it, so nothing is printed and MM.ERRNO and a SUB the BASIC program is in are left
   alone; its message is kept for io_error(). What the program set up is undone when it ends (ld_iotidy). */
extern jmp_buf ErrNext;
extern uint32_t DefinedSubFunMem;
extern const MMFLOAT ADCdiv[];
extern SPI_HandleTypeDef hspi1, hspi2;
extern unsigned int I2C1_enabled, I2C2_enabled;
extern void cmd_spi1(char *spi), cmd_spi2(char *spi);
extern void i2cEnable(char *p), i2c2Enable(char *p), i2cDisable(char *p), i2c2Disable(char *p);
static char lderrmsg[128];
static uint64_t ldpins;                                             // the GPs the program set up
static uint8_t ldpwm, ldi2c, ldspi, ldcom;                          // its PWM outputs (bit n: GP2+n), buses and COM ports
static uint32_t ldpwmfreq[2];                                       // its PWM channels' frequencies

static int ld_try(void (*fn)(void *), void *arg) {
    jmp_buf save;
    int skip = OptionErrorSkip, en = MMerrno;
    uint32_t sub = DefinedSubFunMem;
    char *msg = MMErrMsg;
    volatile int failed = 0;
    memcpy(save, ErrNext, sizeof(jmp_buf));
    OptionErrorSkip = 1;                                            // (error() then goes to ErrNext, printing nothing,
    DefinedSubFunMem = 0;                                           // and leaves a SUB call's arguments alone)
    if(setjmp(ErrNext) == 0) fn(arg);
    else {
        failed = 1;
        strncpy(lderrmsg, MMErrMsg ? MMErrMsg : "", sizeof(lderrmsg) - 1);
    }
    memcpy(ErrNext, save, sizeof(jmp_buf));
    OptionErrorSkip = skip;
    MMerrno = en;
    DefinedSubFunMem = sub;
    MMErrMsg = msg;
    return failed ? -4 : 0;
}
static const char *ld_ioerror(void) { return lderrmsg; }

// a command's routine run with its arguments as text (numbers and words only), as the interpreter runs it
typedef struct { void (*cmd)(void); void (*cmdp)(char *); int token; char *args; } ldcmd;
static void ld_cmdbody(void *a) {
    ldcmd *c = a;
    if(c->cmdp) { c->cmdp(c->args); return; }
    cmdline = c->args;
    cmdtoken = c->token;
    c->cmd();
}
static int ld_cmd(void (*cmd)(void), void (*cmdp)(char *), const char *name, char *args) {
    char *line = cmdline;
    int tok = cmdtoken, r;
    ldcmd c = {cmd, cmdp, name ? GetCommandValue((char *)name) : 0, args};
    r = ld_try(ld_cmdbody, &c);
    cmdline = line;
    cmdtoken = tok;
    return r;
}

typedef struct { int pin, cfg, opt; } ldcfg;
static void ld_cfgbody(void *a) { ldcfg *c = a; ExtCfg(c->pin, c->cfg, c->opt); }
static int ld_pinsetup(int gp, int mode, int pull) {
    static const int cfgs[] = {EXT_NOT_CONFIG, EXT_DIG_IN, EXT_DIG_OUT, EXT_OC_OUT, EXT_ANA_IN};
    static const int need[] = {0, DIGITAL_IN, DIGITAL_OUT, DIGITAL_OUT, ANALOG_IN};
    int pin = GPPinNone(gp), r;
    ldcfg c;
    if(!pin) return -1;
    if(mode < CMM2_PIN_OFF || mode > CMM2_PIN_ANALOG) return -3;
    if(ExtCurrentConfig[pin] >= EXT_COM_RESERVED) return -2;
    if(need[mode] && !(PinDef[pin].mode & need[mode])) return -3;
    c.pin = pin;
    c.cfg = cfgs[mode];
    c.opt = mode == CMM2_PIN_IN ? (pull == CMM2_PULL_UP ? CNPUSET : pull == CMM2_PULL_DOWN ? CNPDSET : 0) :
            mode == CMM2_PIN_ANALOG ? 16 : 0;                       // (16 bits: SETPIN AIN's)
    r = ld_try(ld_cfgbody, &c);
    if(r == 0) {
        if(mode == CMM2_PIN_OFF) ldpins &= ~(1ULL << gp);
        else ldpins |= 1ULL << gp;
        if(mode == CMM2_PIN_OD && pull != CMM2_PULL_NONE) {        // (version 22: an open-drain line's pull, which SETPIN
            GPIO_TypeDef *g = PinDef[pin].sfr;                      // has not: a software I2C's lines, as the PC3's bus has
            int b = __builtin_ctz(PinDef[pin].bitnbr);              // its pull-ups)
            g->PUPDR = (g->PUPDR & ~(3u << (b * 2))) | ((pull == CMM2_PULL_UP ? 1u : 2u) << (b * 2));
        }
    }
    return r;
}

// version 22: the SD card's activity LED as the program's LED (card access also lights it, and puts it out after), and
// a GP's pin (GP40-46 are second names for pins: External.c)
static int ld_led(int v) {
    if(v >= 0) SD_LED_GPIO_Port->BSRR = v ? SD_LED_Pin : (uint32_t)SD_LED_Pin << 16;
    return (SD_LED_GPIO_Port->ODR & SD_LED_Pin) != 0;
}
static int ld_gppin(int gp) {
    return GPPinNone(gp);
}
static int ld_pinread(int gp) {
    int pin = GPPinNone(gp);
    if(!pin) return -1;
    return (PinDef[pin].sfr->IDR & PinDef[pin].bitnbr) != 0;
}
static void ld_pinwrite(int gp, int v) {
    int pin = GPPinNone(gp), c;
    if(!pin) return;
    c = ExtCurrentConfig[pin];
    if(c == EXT_DIG_OUT || c == EXT_OC_OUT) PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr << (v ? 0 : 16);
}

typedef struct { int pin; uint32_t v; } ldadc;
static void ld_adcbody(void *a) { ldadc *c = a; c->v = PinAnalogRaw(c->pin); }
static int ld_adcread(int gp, uint32_t *uv) {
    int pin = GPPinNone(gp), r;
    ldadc c = {pin, 0};
    double f;
    if(!pin) return -1;
    if(ExtCurrentConfig[pin] != EXT_ANA_IN) return -3;
    if((r = ld_try(ld_adcbody, &c)) < 0) return r;
    f = (double)c.v / ADCdiv[ADCbits[pin]];
    if(f > 1.0) f = 1.0;
    if(uv) *uv = (uint32_t)(f * VCC * 1e6 + 0.5);
    return (int)(f * 65535.0 + 0.5);
}

/* PWM: GP2-5 are PWM 1A, 1B, 2A, 2B (PWM channel, f, dutyA [, dutyB]: an empty duty leaves that output as it is).
   The channel's other output, if it runs, is given its duty again, as its count would otherwise stay as it was for
   the old frequency (PWM's own way with an output it is not given) */
static uint32_t ldpwmduty[4];                                       // each output's duty, in hundredths of a percent
static void ld_pct(char *s, uint32_t pct) { sprintf(s, "%u.%02u", (unsigned)(pct / 100), (unsigned)(pct % 100)); }
static int ld_pwmset(int gp, uint32_t freq, uint32_t duty) {
    char a[64], da[16] = "", db[16] = "";
    int ch = (gp - 2) / 2, out = gp - 2, r;
    if(gp < 2 || gp > 5) return -1;
    if(freq < 1 || freq > 20000000) return -3;
    ldpwmduty[out] = (uint32_t)(((uint64_t)(duty > 65535 ? 65535 : duty) * 10000 + 32767) / 65535);
    ld_pct((out & 1) ? db : da, ldpwmduty[out]);
    if(ldpwm & (1 << (out ^ 1))) ld_pct((out & 1) ? da : db, ldpwmduty[out ^ 1]);   // (the other output, running)
    if(*db) sprintf(a, "%d,%u,%s,%s", ch + 1, (unsigned)freq, da, db);   // (A may be empty: B alone, as PWM 1, f, , dB)
    else sprintf(a, "%d,%u,%s", ch + 1, (unsigned)freq, da);
    r = ld_cmd(cmd_pwm, NULL, "PWM", a);
    if(r == 0) {
        ldpwm |= 1 << out;
        ldpwmfreq[ch] = freq;
    }
    return r;
}
static void ld_pwmclosebody(void *a) { PWMClose(*(int *)a); }
static int ld_pwmstop(int gp) {
    char a[32];
    int ch = (gp - 2) / 2;
    if(gp < 2 || gp > 5) return -1;
    if(!(ldpwm & (1 << (gp - 2)))) return 0;
    ldpwm &= ~(1 << (gp - 2));
    if(ldpwm & (3 << (ch * 2))) {                                   // the channel's other output runs: this one at 0%
        sprintf(a, (gp - 2) & 1 ? "%d,%u,,0" : "%d,%u,0", ch + 1, (unsigned)ldpwmfreq[ch]);
        return ld_cmd(cmd_pwm, NULL, "PWM", a);
    }
    return ld_try(ld_pwmclosebody, &ch);
}

// I2C: bus 0 is I2C (GP16/17), 1 is I2C2 (GP14/15)
static int ld_i2cclose(int bus) {
    if(bus < 0 || bus > 1) return -1;
    if(!(ldi2c & (1 << bus))) return 0;
    ldi2c &= ~(1 << bus);
    return ld_cmd(NULL, bus ? i2c2Disable : i2cDisable, NULL, "");
}
static int ld_i2copen(int bus, int khz, int timeout) {
    char a[32];
    int r;
    if(bus < 0 || bus > 1) return -1;
    ld_i2cclose(bus);
    sprintf(a, "%d,%d", khz, timeout);
    r = ld_cmd(NULL, bus ? i2c2Enable : i2cEnable, NULL, a);
    if(r == 0) ldi2c |= 1 << bus;
    return r;
}
static int ld_i2cxfer(int bus, int addr, const uint8_t *w, uint32_t wn, uint8_t *r, uint32_t rn, int stop) {
    if(bus < 0 || bus > 1) return -1;
    if(!(bus ? I2C2_enabled : I2C1_enabled)) return -3;
    if(addr < 0 || addr > 127 || wn > 65535 || rn > 65535) return -3;
    return I2CTransfer(bus + 1, addr, w, wn, r, rn, !stop);
}

// SPI: bus 0 is SPI (GP18-20), 1 is SPI2 (GP10-12), 8 bits
static int ld_spiclose(int bus) {
    if(bus < 0 || bus > 1) return -1;
    if(!(ldspi & (1 << bus))) return 0;
    ldspi &= ~(1 << bus);
    return ld_cmd(NULL, bus ? cmd_spi2 : cmd_spi1, NULL, "CLOSE");
}
static int ld_spiopen(int bus, uint32_t hz, int mode) {
    char a[48];
    int r;
    if(bus < 0 || bus > 1) return -1;
    ld_spiclose(bus);
    sprintf(a, "OPEN %u,%d,8", (unsigned)hz, mode & 3);
    r = ld_cmd(NULL, bus ? cmd_spi2 : cmd_spi1, NULL, a);
    if(r == 0) ldspi |= 1 << bus;
    return r;
}
static int ld_spixfer(int bus, const uint8_t *tx, uint8_t *rx, uint32_t n) {
    static uint8_t zero[64], junk[64];
    SPI_HandleTypeDef *h = bus ? &hspi2 : &hspi1;
    if(bus < 0 || bus > 1) return -1;
    if(!(ldspi & (1 << bus)) || ExtCurrentConfig[bus ? SPI2_OUT_PIN : SPI_OUT_PIN] != EXT_COM_RESERVED) return -3;
    while(n) {
        uint32_t k = n > 32768 ? 32768 : n;
        if(!tx || !rx) k = k > sizeof(zero) ? sizeof(zero) : k;
        if(HAL_SPI_TransmitReceive(h, (uint8_t *)(tx ? tx : zero), rx ? rx : junk, k, 5000) != HAL_OK) return -3;
        if(tx) tx += k;
        if(rx) rx += k;
        n -= k;
    }
    return 0;
}

// COM1 (GP0/1), COM2 (GP36/37) and the USB serial devices COM4-COM7 (version 14), opened as OPEN "COMn:baud,buffer[,EVEN|ODD][,S2][,7BIT]" opens them. Not COM3, the console's
#define LD_COM_OK(com) (((com) >= 1 && (com) <= 2) || ((com) >= CDC_FIRST_COM && (com) < CDC_FIRST_COM + CDC_PORTS))
static int ld_comclose(int com) {
    if(!LD_COM_OK(com)) return -1;
    if(!(ldcom & (1 << com))) return 0;
    ldcom &= ~(1 << com);
    SerialClose(com);
    return 0;
}
static int ld_comopen(int com, uint32_t baud, int bits, int parity, int stop, uint32_t rxbuf) {
    char a[64];
    int r;
    if(!LD_COM_OK(com)) return -1;
    ld_comclose(com);
    sprintf(a, "COM%d:%u,%u%s%s%s", com, (unsigned)baud, (unsigned)(rxbuf ? rxbuf : COM_DEFAULT_BUF_SIZE),
            parity == 1 ? ",EVEN" : parity == 2 ? ",ODD" : "", stop == 2 ? ",S2" : "", bits == 7 ? ",7BIT" : "");
    r = ld_cmd(NULL, SerialOpen, NULL, a);
    if(r == 0) ldcom |= 1 << com;
    return r;
}
static int ld_comwrite(int com, const uint8_t *buf, uint32_t n) {
    uint32_t i;
    if(!LD_COM_OK(com)) return -1;
    if(!(ldcom & (1 << com))) return -3;
    if(com >= CDC_FIRST_COM) return SerialCdcWrite(com, buf, (int)n);
    for(i = 0; i < n; i++) SerialPutchar(com, buf[i]);
    return (int)n;
}
static int ld_comread(int com, uint8_t *buf, uint32_t n) {
    uint32_t i = 0;
    int c;
    if(!LD_COM_OK(com)) return -1;
    if(!(ldcom & (1 << com))) return -3;
    while(i < n && (c = SerialGetchar(com)) >= 0) buf[i++] = c;
    return (int)i;
}
static int ld_comavail(int com) {
    if(!LD_COM_OK(com)) return -1;
    if(!(ldcom & (1 << com))) return -3;
    return SerialRxStatus(com);
}
static int ld_comconnected(int com) {
    if(!LD_COM_OK(com)) return -1;
    return com >= CDC_FIRST_COM ? SerialCdcConnected(com) : 1;
}

// what the program set up, undone (its end)
static void ld_iotidy(void) {
    int gp, ch;
    for(ch = 0; ch < 2; ch++) if(ldpwm & (3 << (ch * 2))) ld_try(ld_pwmclosebody, &ch);
    ldpwm = 0;
    ld_i2cclose(0);
    ld_i2cclose(1);
    ld_spiclose(0);
    ld_spiclose(1);
    ld_comclose(1);
    ld_comclose(2);
    for(ch = 0; ch < CDC_PORTS; ch++) ld_comclose(CDC_FIRST_COM + ch);
    for(gp = 0; gp < 64; gp++)
        if(ldpins & (1ULL << gp)) {
            int pin = GPPinNone(gp);
            if(pin && ExtCurrentConfig[pin] < EXT_COM_RESERVED) {
                ldcfg c = {pin, EXT_NOT_CONFIG, 0};
                ld_try(ld_cfgbody, &c);
            }
        }
    ldpins = 0;
    LoaderNetClose();                                               // its sockets (version 21: Src/net/LoaderNet.c)
    SD_LED_GPIO_Port->BSRR = (uint32_t)SD_LED_Pin << 16;            // its LED out (version 22: ld_led)
}

/*******************************************************************************************
 calling the program on its own stack
*******************************************************************************************/
// LoaderCall(entry, start, psp): the registers a call must keep and d8-d15 saved on the main stack, which is noted in
// ldmsp; then the process stack set to psp and taken (CONTROL.SPSEL), and entry(start) called. Its return, or a jump
// to LoaderReturn from leave(), comes back with r0 the code: the main stack again, the registers restored.
__attribute__((naked)) static int LoaderCall(void *entry, cmm2img_start *start, uint32_t psp) {
    __asm volatile(
        "push   {r4-r11, lr}        \n"
        "vpush  {d8-d15}            \n"
        "sub    sp, sp, #4          \n"     /* (36 + 64 + 4 bytes: the main stack stays 8-byte aligned) */
        "ldr    r3, =ldmsp          \n"
        "str    sp, [r3]            \n"
        "msr    psp, r2             \n"
        "mrs    r3, control         \n"
        "orr    r3, r3, #2          \n"
        "msr    control, r3         \n"
        "isb                        \n"
        "mov    r3, r0              \n"
        "mov    r0, r1              \n"
        "blx    r3                  \n"
        ".global LoaderReturn       \n"
        "LoaderReturn:              \n"
        "mrs    r3, control         \n"
        "bic    r3, r3, #2          \n"
        "msr    control, r3         \n"
        "isb                        \n"
        "ldr    r3, =ldmsp          \n"
        "ldr    sp, [r3]            \n"
        "add    sp, sp, #4          \n"
        "vpop   {d8-d15}            \n"
        "pop    {r4-r11, pc}        \n"
        ".ltorg                     \n"
    );
}
__attribute__((naked, noreturn)) static void ld_leave(int code) {
    __asm volatile("b LoaderReturn");                               // (r0 is already the code)
}
/* error() (MMBasic.c) with a longjmp to make, to the prompt's jmp_buf or ON ERROR SKIP's. Raised inside a program (in the
   firmware it called, or the network's pump), the longjmp left the program's stack in use, its pointer now inside the
   main stack, with LoaderActive on, so that the network and Ctrl-C did nothing more, and all the program had still open
   ("No response to request from connection no. 1", December 2026). So the program is ended first, as by leave(), and
   ld_app makes the longjmp when it has cleared up. Not for an error caught inside the program (ld_try, FileTry): then
   the jmp_buf's stack pointer, its ninth word, is in the program's own stack, above this call's */
// the service: not from a USER module, which it would leave by the last program's way out (a crash: USER LEAVE in the
// PicoMite's modtest.c, from the conformance tests), so an error, the PicoMite's
static void ld_leaveprog(int code) {
    if(!LoaderActive) error("A USER module cannot leave()");
    ld_leave(code);
}
static uint32_t ldstacktop;                                         // the top of the program's stack
static void *lderrorto;                                             // the jmp_buf an error in the program was going to
void LoaderError(void *to) {
    uint32_t sp = ((uint32_t *)to)[8];
    if(!LoaderActive || !(__get_CONTROL() & CONTROL_SPSEL_Msk)) return;
    if(sp >= __get_PSP() && sp <= ldstacktop) return;
    lderrorto = to;
    ld_leave(0);
}

/* version 10: drawing by MMBasic's routines (Draw.c), on page 0 of the mode video_mode set (setmode's) or BASIC's.
   Each is run under ld_try: what MMBasic's commands find wrong (a font that is not there, a justification it does not
   know) is an error there, and comes back as -4 with its message */
enum { LG_CLS, LG_PIXEL, LG_LINE, LG_BOX, LG_RBOX, LG_CIRCLE, LG_TRIANGLE, LG_TEXT, LG_FONT, LG_COLOUR, LG_READ, LG_WRITE };
typedef struct { int op, a[8]; float f; const char *s, *j; uint8_t *buf; int *w, *h; } ldgfx;
static int ld_fontno(int font, int scale) {                         // FONT's number for font 1-16 at scale 1-15
    if(font < 1 || font > FONT_TABLE_SIZE || FontTable[font - 1] == NULL) error("Invalid font #%", font);
    if(scale < 1 || scale > 15) error("Invalid scale");
    return ((font - 1) << 4) | scale;
}
static void ld_gfxbody(void *v) {
    ldgfx *g = v;
    int *a = g->a, jh = 0, jv = 0, jo = 0;
    switch(g->op) {
    case LG_CLS: ClearScreen(a[0]); CurrentX = CurrentY = 0; break;
    case LG_PIXEL: DrawPixel(a[0], a[1], a[2]); break;
    case LG_LINE: DrawLine(a[0], a[1], a[2], a[3], a[4], a[5]); break;
    case LG_BOX:
    case LG_RBOX:                                                   // (BOX's and RBOX's corners from the size)
        if(a[2] == 0 || a[3] == 0) break;
        a[2] = a[0] + a[2] + (a[2] > 0 ? -1 : 1);
        a[3] = a[1] + a[3] + (a[3] > 0 ? -1 : 1);
        if(g->op == LG_BOX) DrawBox(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
        else DrawRBox(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
        break;
    case LG_CIRCLE: DrawCircle(a[0], a[1], a[2], a[3], a[4], a[5], g->f); break;
    case LG_TRIANGLE: DrawTriangle(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); break;
    case LG_TEXT:
        if(g->j && *g->j && !GetJustification((char *)g->j, &jh, &jv, &jo)) error("Justification");
        GUIPrintString(a[0], a[1], ld_fontno(a[2] ? a[2] : (gui_font >> 4) + 1, a[3] ? a[3] : (gui_font & 15)), jh, jv,
                       jo, a[4], a[5], (char *)g->s);
        break;
    case LG_FONT:
        if(a[0]) SetFont(ld_fontno(a[0], a[1] ? a[1] : 1));
        if(g->w) *g->w = gui_font_width;
        if(g->h) *g->h = gui_font_height;
        break;
    case LG_COLOUR: gui_fcolour = a[0]; gui_bcolour = a[1]; break;
    case LG_READ:
    case LG_WRITE:
        if(a[2] < 1 || a[3] < 1) break;
        ReadPage = WritePage;                                       // (BLIT's: the page drawn on)
        if(g->op == LG_READ) ReadBuffer(a[0], a[1], a[0] + a[2] - 1, a[1] + a[3] - 1, (char *)g->buf);
        else DrawBuffer(a[0], a[1], a[0] + a[2] - 1, a[1] + a[3] - 1, (char *)g->buf, 0);
        break;
    }
}
static int ld_gfx(ldgfx *g) { return ld_try(ld_gfxbody, g); }
static int ld_gcls(int c) { ldgfx g = {LG_CLS, {c}}; return ld_gfx(&g); }
static int ld_gpixel(int x, int y, int c) { ldgfx g = {LG_PIXEL, {x, y, c}}; return ld_gfx(&g); }
static int ld_gline(int x1, int y1, int x2, int y2, int w, int c) {
    ldgfx g = {LG_LINE, {x1, y1, x2, y2, w, c}};
    return ld_gfx(&g);
}
static int ld_gbox(int x, int y, int w, int h, int lw, int c, int f) {
    ldgfx g = {LG_BOX, {x, y, w, h, lw, c, f}};
    return ld_gfx(&g);
}
static int ld_grbox(int x, int y, int w, int h, int r, int c, int f) {
    ldgfx g = {LG_RBOX, {x, y, w, h, r, c, f}};
    return ld_gfx(&g);
}
static int ld_gcircle(int x, int y, int r, int w, float aspect, int c, int f) {
    ldgfx g = {LG_CIRCLE, {x, y, r, w, c, f}, aspect};
    return ld_gfx(&g);
}
static int ld_gtriangle(int x1, int y1, int x2, int y2, int x3, int y3, int c, int f) {
    ldgfx g = {LG_TRIANGLE, {x1, y1, x2, y2, x3, y3, c, f}};
    return ld_gfx(&g);
}
static int ld_gtext(int x, int y, const char *s, const char *just, int font, int scale, int c, int bg) {
    ldgfx g = {LG_TEXT, {x, y, font, scale, c, bg}, 0, s, just};
    return ld_gfx(&g);
}
static int ld_gfont(int font, int scale, int *w, int *h) {
    ldgfx g = {LG_FONT, {font, scale}};
    g.w = w;
    g.h = h;
    return ld_gfx(&g);
}
static int ld_gcolour(int c, int bg) { ldgfx g = {LG_COLOUR, {c, bg}}; return ld_gfx(&g); }
static int ld_gread(int x, int y, int w, int h, uint8_t *bgr) {
    ldgfx g = {LG_READ, {x, y, w, h}};
    g.buf = bgr;
    return ld_gfx(&g);
}
static int ld_gwrite(int x, int y, int w, int h, const uint8_t *bgr) {
    ldgfx g = {LG_WRITE, {x, y, w, h}};
    g.buf = (uint8_t *)bgr;
    return ld_gfx(&g);
}

static int ld_gsave(const char *name) {
    char cmd[STRINGSIZE + 16];
    int n = strlen(name), mark, rp = ReadPage, r;
    if(n == 0 || n > STRINGSIZE - 1) return -3;
    snprintf(cmd, sizeof(cmd), "%s \"%s\"", n >= 4 && !strcasecmp(name + n - 4, ".BMP") ? "IMAGE" : "PNG", name);
    mark = TempMemoryMark();                                        // (as Print Screen saves it: Console.c, ScreenShot)
    ReadPage = WritePage;
    r = ld_cmd(cmd_save, NULL, NULL, cmd);
    ReadPage = rp;
    ClearTempMemoryTo(mark);
    return r;
}

static int ld_chdir(const char *path) {
    char a[STRINGSIZE + 4];
    int mark, r;
    if(strlen(path) > STRINGSIZE - 4 || strchr(path, '"')) return -3;
    snprintf(a, sizeof(a), "\"%s\"", path);
    mark = TempMemoryMark();                                        // (CHDIR's string is temporary memory)
    r = ld_cmd(cmd_chdir, NULL, NULL, a);
    ClearTempMemoryTo(mark);
    return r;
}
static int ld_getcwd(char *buf, uint32_t size) {
    char b[STRINGSIZE];
    strcpy(b, filepath);                                            // CWD$'s: the names as the card has them (fun_cwd)
    {
        char c[STRINGSIZE];
        if(f_getcwd(c, sizeof(c)) == FR_OK && toupper(c[0]) == toupper(filepath[0]) && c[1] == ':') strcpy(b, c);
    }
    if(strlen(b) + 1 > size) return -3;
    strcpy(buf, b);
    return 0;
}

/* version 11: one MMBasic statement, run as the interpreter runs it (Peter, 4 Nov 2026: a translated BASIC program's
   MODE, FRAMEBUFFER, MAP, LOAD IMAGE and the like are the firmware's own commands, their parsing and all): a command
   and its arguments as text, constants only (the program's variables are not BASIC's), tokenised as EXECUTE's
   (Commands.c TokeniseStatement) and run without ExecuteProgram's loop, which would take the BASIC program's interrupts.
   A SUB of the BASIC program, or anything but a command, is refused. The token buffer (the line RUN was in, which goes
   on after the program) and the interpreter's place are put back, and the temporary memory the command took freed */
extern void TokeniseStatement(void);
static char *ld_tokenised(const char *line) {
    char *p;
    strcpy(inpbuf, line);
    TokeniseStatement();
    p = tknbuf;
    if(*p == 0) p++;
    if(*p == T_NEWLINE) p += T_NEWLINE_HDR;
    if(*p == T_LINENBR) p += 3;
    skipspace(p);
    return p;
}
static void ld_basicbody(void *a) {
    char *p = ld_tokenised((char *)a);
    CommandToken tkn;
    tkn = commandtbl_at(p);
    if(tkn == CMD_NOTOKEN || tkn >= CommandTableSize - 1 || !(commandtbl[tkn].type & T_CMD)) error("Not a command");
    cmdtoken = tkn;
    CmdTokenPtr = p;
    targ = T_CMD;
    nextstmt = cmdline = p + sizeof(CommandToken);
    skipspace(cmdline);
    skipelement(nextstmt);
    if(!SymAwareCommand(tkn)) cmdline = SymExpandStatement(cmdline);
    commandtbl[tkn].fptr();
}
static int ld_interp(void (*body)(void *), void *a) {
    char save[TKNBUFSIZE], *cl = cmdline, *ctp = CmdTokenPtr, *ns = nextstmt;
    int ct = cmdtoken, tg = targ, mark, r, off = ld_conback();
    memcpy(save, tknbuf, TKNBUFSIZE);
    mark = TempMemoryMark();
    r = ld_try(body, a);
    if(off) ld_conoff();
    ClearTempMemoryTo(mark);
    memcpy(tknbuf, save, TKNBUFSIZE);
    cmdline = cl; CmdTokenPtr = ctp; nextstmt = ns; cmdtoken = ct; targ = tg;
    return r;
}
static int ld_basic(const char *line) {
    if(strlen(line) >= STRINGSIZE) return -3;
    return ld_interp(ld_basicbody, (void *)line);
}

// version 12: an expression's value as text (a string as it is, a number as PRINT has it), for what only the firmware
// knows: tokenised as a PRINT's would be, and evaluated. MM.INFO(SOUND) in a translated BASIC program
typedef struct { const char *expr; char *out; } ldeval;
static void ld_evalbody(void *a) {
    ldeval *e = a;
    char line[STRINGSIZE + 8], *p, *s = NULL;
    MMFLOAT f = 0;
    long long int i = 0;
    int t = T_NOTYPE;
    strcpy(line, "PRINT ");
    strcat(line, e->expr);
    p = ld_tokenised(line) + sizeof(CommandToken);
    skipspace(p);
    p = SymExpandStatement(p);
    evaluate(p, &f, &i, &s, &t, false);
    if(t & T_STR) {
        memcpy(e->out, s + 1, (unsigned char)*s);
        e->out[(unsigned char)*s] = 0;
    } else if(t & T_INT) IntToStr(e->out, i, 10);
    else FloatToStr(e->out, f, 0, STR_AUTO_PRECISION, ' ');
}
static int ld_eval(const char *expr, char *out) {
    ldeval e = {expr, out};
    if(strlen(expr) >= STRINGSIZE) return -3;
    return ld_interp(ld_evalbody, &e);
}
extern volatile int audiofinished;

// version 12: a statement tokenised once, as tokenising costs far more than most statements (PAGE WRITE 1 took 85 us by
// basic_cmd against the interpreter's 4). A number goes through the tokeniser as it is (tokenise() copies its digits), so
// each \001 goes in as a number no statement has and comes back out as \001; basic_exec then runs the tokens as
// ld_basicbody runs its, with the values written in. A console line has no symbols, so SymExpandStatement has nothing to do
#define LD_MARK "1357924680"
typedef struct { const char *line; char *tok; int size, len; } ldprep;
static void ld_prepbody(void *a) {
    ldprep *e = a;
    char line[STRINGSIZE], *o = line, *p, *q, *w;
    const char *s;
    CommandToken tkn;
    e->len = -3;
    for(s = e->line; *s; s++) {
        if(o + sizeof(LD_MARK) >= line + sizeof(line)) return;
        if(*s == 1) { memcpy(o, LD_MARK, sizeof(LD_MARK) - 1); o += sizeof(LD_MARK) - 1; }
        else *o++ = *s;
    }
    *o = 0;
    p = ld_tokenised(line);
    tkn = commandtbl_at(p);
    if(tkn == CMD_NOTOKEN || tkn >= CommandTableSize - 1 || !(commandtbl[tkn].type & T_CMD)) error("Not a command");
    w = e->tok;
    for(q = p + sizeof(CommandToken), memcpy(w, p, sizeof(CommandToken)), w += sizeof(CommandToken); *q; ) {
        if(w + 4 >= e->tok + e->size) return;
        if(strncmp(q, LD_MARK, sizeof(LD_MARK) - 1) == 0) { *w++ = 1; q += sizeof(LD_MARK) - 1; }
        else *w++ = *q++;
    }
    *w++ = 0; *w++ = 0; *w++ = 0;
    e->len = w - e->tok;
}
static int ld_prep(const char *line, char *tokens, int size) {
    ldprep e = {line, tokens, size, -3};
    int r = ld_interp(ld_prepbody, &e);
    return r < 0 ? r : e.len;
}
static void ld_execbody(void *a) {
    char *p = a;
    CommandToken tkn = commandtbl_at(p);
    cmdtoken = tkn;
    CmdTokenPtr = p;
    targ = T_CMD;
    nextstmt = cmdline = p + sizeof(CommandToken);
    skipspace(cmdline);
    skipelement(nextstmt);
    commandtbl[tkn].fptr();
}
static int ld_exec(char *tokens) {
    char *cl = cmdline, *ctp = CmdTokenPtr, *ns = nextstmt;
    int ct = cmdtoken, tg = targ, mark = TempMemoryMark(), r, off = ld_conback();
    r = ld_try(ld_execbody, tokens);
    if(off) ld_conoff();
    ClearTempMemoryTo(mark);
    cmdline = cl; CmdTokenPtr = ctp; nextstmt = ns; cmdtoken = ct; targ = tg;
    return r;
}
static void ld_resizebody(void *a) { ImageResizeFast(a); }
static int ld_resize(const long long *a) {
    int mark = TempMemoryMark(), r = ld_try(ld_resizebody, (void *)a);
    ClearTempMemoryTo(mark);
    return r;
}
static int ld_soundstate(void) {
    return (audiofinished ? P_NOTHING : CurrentlyPlaying) | (EFFECTcomplete ? 0x100 : 0);
}

// version 11: the page drawing goes to (MMBasic's WritePage: FRAMEBUFFER WRITE's), for a program that moves a picture's
// bytes itself (a translated BASIC program's BLIT and SPRITE). A 4 or 1-bit page is the PicoMite's (Rgb121.c, Mono.c
// Stride); the others are the CMM2's, a line stored twice where the mode shows it twice
static int ld_gtarget(cmm2_target *t) {
    struct s_pagetable *pg = &PageTable[WritePage];
    if(pg->address == NULL || pg->xmax == 0) return -1;
    t->fb = pg->address;
    t->width = pg->xmax;
    t->height = pg->ymax;
    t->bpp = VideoColour == 12 ? 16 : VideoColour;
    t->pitch = t->bpp == 1 ? pg->xmax >> 3 : t->bpp == 4 ? (pg->xmax + 1) >> 1 : pg->xmax * (t->bpp / 8) * (pg->expand ? 2 : 1);
    return 0;
}

// version 11: a font's character size, and a font of the program's own as 10-16 (MMBasic's DefineFont layout, in its
// memory) until it ends, when the font each one replaced is put back (ld_fontsback)
static unsigned char *ldfontwas[FONT_TABLE_SIZE];
static uint32_t ldfontset;                                          // (a bit for each font the program set)
static int ld_fontsize(int font, int *w, int *h) {
    if(font < 1 || font > FONT_TABLE_SIZE || FontTable[font - 1] == NULL) return -1;
    if(w) *w = FontTable[font - 1][0];
    if(h) *h = FontTable[font - 1][1];
    return 0;
}
static int ld_fontdef(int font, const uint8_t *data) {
    if(font <= FONT_BUILTIN_NBR || font > FONT_TABLE_SIZE) return -1;
    if(!(ldfontset & (1u << font))) {
        ldfontwas[font - 1] = FontTable[font - 1];
        ldfontset |= 1u << font;
    }
    FontTable[font - 1] = data ? (unsigned char *)data : ldfontwas[font - 1];
    return 0;
}
static void ld_fontsback(void) {
    for(int font = 1; font <= FONT_TABLE_SIZE; font++)
        if(ldfontset & (1u << font)) FontTable[font - 1] = ldfontwas[font - 1];
    ldfontset = 0;                                                  // (the console's font, if it was one: ld_screenback)
}

// version 11: the firmware's libm, the PC3 kernel's shared 19 (bcrun's maths table). floor, ceil and fabs are the
// FPU's instructions, as GCC makes them in MMBasic's own code (newlib's floor is 61 cycles)
static double ld_floor(double x) { return floor(x); }
static double ld_ceil(double x) { return ceil(x); }
static double ld_fabs(double x) { return fabs(x); }
static const struct cmm2_libm ldlibm = {
    sin, cos, tan, asin, acos, atan, sinh, cosh, tanh, sqrt, exp, log, log10, ld_floor, ld_ceil, ld_fabs, pow, atan2,
    fmod
};

/*******************************************************************************************
 Pictures (services version 23): a program's JPEG and PNG decoded by LOAD JPG's decoder (picojpeg, progressive too)
 and LOAD PNG's (upng), all their memory the program's (its alloc), the rows handed to it as RGBA. The web browser's,
 in place of a libjpeg and a libpng of its own (28 Nov 2026, Peter: one decoder for MMBasic and the programs).
*******************************************************************************************/
#include "picojpeg.h"
#include "upng.h"

typedef struct {
    const cmm2_picture *p;
    const uint8_t *data;                                            // the picture's bytes (the program's, or its file's
    uint32_t size, pos;                                             // read into memory of the program's)
    void *blocks[12];                                               // what alloc gave, each given back by the end
    int nblocks;
    uint32_t width;                                                 // (a PNG's rows)
    int result;
    cmm2_picture_info *info;                                        // (picture_info's, or NULL: picture_decode)
} ldpic;
static ldpic *ldpicnow;                                             // (for upng's hooks, which have no context)

static int ld_picerr(int r, const char *msg) {
    strncpy(lderrmsg, msg, sizeof(lderrmsg) - 1);
    lderrmsg[sizeof(lderrmsg) - 1] = 0;
    return r;
}
static void *ld_picmem(ldpic *c, uint32_t n) {
    void *m;
    if(c->nblocks >= (int)(sizeof(c->blocks) / sizeof(c->blocks[0])) || (m = c->p->alloc(n ? n : 1, c->p->user)) == NULL)
        return NULL;
    c->blocks[c->nblocks++] = m;
    return m;
}
static void ld_picunmem(ldpic *c, void *m) {
    for(int i = 0; i < c->nblocks; i++)
        if(c->blocks[i] == m) {
            c->p->release(m, c->p->user);
            c->blocks[i] = c->blocks[--c->nblocks];
            return;
        }
}
static void *ld_upngmem(unsigned long n) { return ld_picmem(ldpicnow, n); }
static void ld_upngunmem(void *m) { ld_picunmem(ldpicnow, m); }

// the bytes: the program's, or its file's read whole into memory of its
static int ld_picsource(ldpic *c) {
    const cmm2_picture *p = c->p;
    int32_t n;
    int h;
    uint8_t *m;
    if(p->file == NULL) {
        c->data = p->data;
        c->size = p->size;
        return p->data != NULL && p->size >= 8 ? 0 : ld_picerr(CMM2_PICTURE_EKIND, "Not a JPEG or PNG");
    }
    if((h = ld_open(p->file, CMM2_O_READ)) < 0)                     // (minus a FatFs result: its message, as MMBasic's)
        return ld_picerr(h, -h >= 1 && -h <= 19 ? FErrorMsg[FileErrorNo(-h)] : "The file could not be opened");
    n = ld_size(h);
    if(n < 8) {
        ld_close(h);
        return n < 0 ? n : ld_picerr(CMM2_PICTURE_EKIND, "Not a JPEG or PNG");
    }
    if((m = ld_picmem(c, (uint32_t)n)) == NULL) {
        ld_close(h);
        return ld_picerr(CMM2_PICTURE_EMEM, "Not enough memory");
    }
    if(ld_read(h, m, (uint32_t)n) != n) {
        ld_close(h);
        return ld_picerr(-FR_DISK_ERR, "The file could not be read");
    }
    ld_close(h);
    c->data = m;
    c->size = (uint32_t)n;
    return 0;
}

// a JPEG's size and kind from its frame header (SOFn), without decoding
static int ld_jpginfo(ldpic *c) {
    const uint8_t *d = c->data;
    uint32_t i = 2, n = c->size;
    while(i + 4 <= n) {
        uint8_t m = d[i + 1];
        if(d[i] != 0xFF || m == 0xFF) { i++; continue; }            // (fill bytes)
        if(m == 0xD8 || m == 0x01 || (m >= 0xD0 && m <= 0xD7)) { i += 2; continue; }
        if(m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) {
            if(i + 9 > n) break;
            c->info->height = (uint32_t)(d[i + 5] << 8 | d[i + 6]);
            c->info->width = (uint32_t)(d[i + 7] << 8 | d[i + 8]);
            c->info->kind = CMM2_PICTURE_JPEG;
            c->info->flags = (m == 0xC2 || m == 0xC6 || m == 0xCA || m == 0xCE) ? CMM2_PICTURE_PROGRESSIVE : 0;
            return 0;
        }
        if(m == 0xDA || m == 0xD9) break;                           // (a scan, or the end, before any frame)
        i += 2 + (uint32_t)(d[i + 2] << 8 | d[i + 3]);
    }
    return ld_picerr(CMM2_PICTURE_EDAMAGED, "Invalid or damaged JPEG file");
}

static unsigned char ld_jpgbytes(unsigned char *buf, unsigned char size, unsigned char *got, void *data) {
    ldpic *c = data;
    uint32_t n = c->size - c->pos;
    if(n > size) n = size;
    memcpy(buf, c->data + c->pos, n);
    c->pos += n;
    *got = (unsigned char)n;
    return 0;
}
static void *ld_jpgstore(unsigned long size, void *data) { return ld_picmem(data, (uint32_t)size); }

static int ld_pjpgerr(int status) {
    switch(status) {
        case PJPG_NOTENOUGHMEM: return ld_picerr(CMM2_PICTURE_EMEM, "Not enough memory");
        case PJPG_NO_ARITHMITIC_SUPPORT: return ld_picerr(CMM2_PICTURE_EFORMAT, "Arithmetic-coded JPEG not supported");
        case PJPG_UNSUPPORTED_COLORSPACE: case PJPG_TOO_MANY_COMPONENTS:
            return ld_picerr(CMM2_PICTURE_EFORMAT, "JPEG colour space not supported");
        case PJPG_UNSUPPORTED_SAMP_FACTORS: return ld_picerr(CMM2_PICTURE_EFORMAT, "JPEG sampling not supported");
        case PJPG_BAD_PRECISION: return ld_picerr(CMM2_PICTURE_EFORMAT, "12-bit JPEG not supported");
        case PJPG_UNSUPPORTED_MARKER: case PJPG_UNSUPPORTED_QUANT_TABLE: case PJPG_BAD_DHT_INDEX:
        case PJPG_BAD_DQT_TABLE: case PJPG_UNSUPPORTED_MODE:
            return ld_picerr(CMM2_PICTURE_EFORMAT, "JPEG kind not supported");
        default: return ld_picerr(CMM2_PICTURE_EDAMAGED, "Invalid or damaged JPEG file");
    }
}

// a JPEG's rows: an MCU row at a time, as LOAD JPG's, then each line (or each scale lines, averaged) to the program
static void ld_jpgrows(void *arg) {
    ldpic *c = arg;
    const cmm2_picture *p = c->p;
    pjpeg_image_info_t ii;
    uint32_t scale = p->scale ? p->scale : 1, w, h, ow, mh, mx, my, y, x, k, binlines = 0, oy = 0;
    uint8_t *b, *rows, *out;
    uint32_t *acc = NULL;
    int status;
    if(scale != 1 && scale != 2 && scale != 4 && scale != 8) {
        c->result = ld_picerr(CMM2_PICTURE_EFORMAT, "Scale must be 1, 2, 4 or 8");
        return;
    }
    if((b = ld_picmem(c, 128 + 3 * 256 + 2 * 128 + 2 * 256 + PJPG_MAX_IN_BUF_SIZE)) == NULL) {
        c->result = ld_picerr(CMM2_PICTURE_EMEM, "Not enough memory");
        return;
    }
    gCoeffBuf = (int16_t *)b; b += 128;                             // (picojpeg's buffers, as LOAD JPG gives them)
    gMCUBufR = b; b += 256;
    gMCUBufG = b; b += 256;
    gMCUBufB = b; b += 256;
    gQuant0 = (int16_t *)b; b += 128;
    gQuant1 = (int16_t *)b; b += 128;
    gHuffVal2 = b; b += 256;
    gHuffVal3 = b; b += 256;
    gInBuf = b;
    c->pos = 0;
    pjpeg_alloc = ld_jpgstore;
    status = pjpeg_decode_init(&ii, ld_jpgbytes, c, 0);
    pjpeg_alloc = NULL;
    if(status) {
        c->result = ld_pjpgerr(status);
        return;
    }
    w = ii.m_width;
    h = ii.m_height;
    mh = ii.m_MCUHeight;
    ow = (w + scale - 1) / scale;
    rows = ld_picmem(c, w * 3 * mh);
    out = ld_picmem(c, ow * 4);
    if(scale > 1) acc = ld_picmem(c, ow * 4 * sizeof(uint32_t));
    if(rows == NULL || out == NULL || (scale > 1 && acc == NULL)) {
        c->result = ld_picerr(CMM2_PICTURE_EMEM, "Not enough memory");
        return;
    }
    if(acc) memset(acc, 0, ow * 4 * sizeof(uint32_t));
    c->result = 0;                                                  // (0 too when row stops it)
    for(my = 0; my < (uint32_t)ii.m_MCUSPerCol; my++) {
        uint32_t lines = h - my * mh < mh ? h - my * mh : mh;
        for(mx = 0; mx < (uint32_t)ii.m_MCUSPerRow; mx++) {         // the MCU row into rows, R, G, B (LOAD JPG's copy)
            if((status = pjpeg_decode_mcu()) != 0) {
                c->result = status == PJPG_NO_MORE_BLOCKS ? 0 : ld_pjpgerr(status);
                return;
            }
            for(uint32_t by = 0; by < mh; by += 8)
                for(uint32_t bx = 0; bx < (uint32_t)ii.m_MCUWidth; bx += 8) {
                    uint32_t ofs = bx * 8 + by * 16, ylim, xlim, x0 = mx * ii.m_MCUWidth + bx;
                    const uint8_t *r = ii.m_pMCUBufR + ofs, *g = ii.m_pMCUBufG + ofs, *bl = ii.m_pMCUBufB + ofs;
                    if(by >= lines || x0 >= w) continue;
                    ylim = lines - by < 8 ? lines - by : 8;
                    xlim = w - x0 < 8 ? w - x0 : 8;
                    for(y = 0; y < ylim; y++) {
                        uint8_t *d = rows + ((by + y) * w + x0) * 3;
                        for(x = 0; x < xlim; x++) {
                            *d++ = r[y * 8 + x];
                            *d++ = g[y * 8 + x];
                            *d++ = bl[y * 8 + x];
                        }
                    }
                }
        }
        for(y = 0; y < lines; y++) {                                // its lines, to the program
            const uint8_t *s = rows + y * w * 3;
            uint32_t iy = my * mh + y;
            if(scale == 1) {
                for(x = 0; x < w; x++, s += 3) {
                    out[x * 4] = s[0];
                    out[x * 4 + 1] = s[1];
                    out[x * 4 + 2] = s[2];
                    out[x * 4 + 3] = 255;
                }
                if(!p->row(p->user, iy, out, w)) return;
                continue;
            }
            for(x = 0; x < w; x++, s += 3) {                        // (scale: summed, then averaged over the bin's pixels)
                uint32_t *a = acc + (x / scale) * 4;
                a[0] += s[0];
                a[1] += s[1];
                a[2] += s[2];
                a[3]++;
            }
            if(++binlines == scale || iy == h - 1) {
                for(x = 0; x < ow; x++) {
                    uint32_t *a = acc + x * 4;
                    for(k = 0; k < 3; k++) out[x * 4 + k] = (uint8_t)((a[k] + a[3] / 2) / a[3]);
                    out[x * 4 + 3] = 255;
                }
                memset(acc, 0, ow * 4 * sizeof(uint32_t));
                binlines = 0;
                if(!p->row(p->user, oy++, out, ow)) return;
            }
        }
    }
}

// a PNG's: its header, then (picture_decode) its rows through upng's own callback
static int ld_pngrow(void *ctx, unsigned y, const unsigned char *rgba) {
    ldpic *c = ctx;
    return c->p->row(c->p->user, y, rgba, c->width) != 0;
}
static int ld_upngerr(upng_error e) {
    switch(e) {
        case UPNG_EOK: return 0;
        case UPNG_ENOMEM: return ld_picerr(CMM2_PICTURE_EMEM, "Not enough memory");
        case UPNG_EUNINTERLACED: return ld_picerr(CMM2_PICTURE_EFORMAT, "Interlaced PNG not supported");
        case UPNG_EUNFORMAT: return ld_picerr(CMM2_PICTURE_EFORMAT, "PNG format not supported (8-bit only)");
        case UPNG_EUNSUPPORTED: return ld_picerr(CMM2_PICTURE_EFORMAT, "PNG chunk not supported");
        default: return ld_picerr(CMM2_PICTURE_EDAMAGED, "Invalid or damaged PNG file");
    }
}
static void ld_pngrows(void *arg) {
    ldpic *c = arg;
    upng_t *u;
    upng_alloc = ld_upngmem;
    upng_release = ld_upngunmem;
    u = upng_new_from_bytes(c->data, c->size);
    upng_alloc = NULL;
    upng_release = NULL;
    if(u == NULL) {
        c->result = ld_picerr(CMM2_PICTURE_EMEM, "Not enough memory");
        return;
    }
    if((c->result = ld_upngerr(upng_header(u))) == 0) {
        c->width = upng_get_width(u);
        if(c->info) {
            const uint8_t *d = c->data;
            c->info->width = c->width;
            c->info->height = upng_get_height(u);
            c->info->kind = CMM2_PICTURE_PNG;
            c->info->flags = (d[25] == 4 || d[25] == 6) ? CMM2_PICTURE_ALPHA : 0;
            if(d[25] == 3)                                          // (indexed: alpha if a tRNS chunk comes before the data)
                for(uint32_t i = 8; i + 8 <= c->size; ) {
                    uint32_t len = (uint32_t)d[i] << 24 | (uint32_t)d[i + 1] << 16 | (uint32_t)d[i + 2] << 8 | d[i + 3];
                    if(!memcmp(d + i + 4, "tRNS", 4)) c->info->flags |= CMM2_PICTURE_ALPHA;
                    if(!memcmp(d + i + 4, "IDAT", 4) || len > c->size) break;
                    i += 12 + len;
                }
        } else if(c->p->scale > 1)
            c->result = ld_picerr(CMM2_PICTURE_EFORMAT, "Scale must be 1 for a PNG");
        else
            c->result = ld_upngerr(upng_decode_rows(u, ld_pngrow, c));
    }
    upng_free(u);                                                   // (its blocks given back through the hooks it kept)
}

// picture_info and picture_decode: the bytes, the kind, then the decoder, inside ld_try (upng keeps the sound fed with
// the routine checks, which raise an error for Ctrl-C); whatever alloc gave is given back at the end
static int ld_picture(const cmm2_picture *p, cmm2_picture_info *info) {
    ldpic c;
    int r;
    if(p == NULL || p->alloc == NULL || p->release == NULL || (info == NULL && p->row == NULL))
        return ld_picerr(-3, "Missing argument");
    memset(&c, 0, sizeof(c));
    c.p = p;
    c.info = info;
    c.result = CMM2_PICTURE_EDAMAGED;
    ldpicnow = &c;
    if((r = ld_picsource(&c)) == 0) {
        const uint8_t *d = c.data;
        if(d[0] == 0xFF && d[1] == 0xD8)                           // (an MMBasic error in ld_try: its message is lderrmsg)
            r = info ? ld_jpginfo(&c) : (ld_try(ld_jpgrows, &c) ? CMM2_PICTURE_EDAMAGED : c.result);
        else if(!memcmp(d, "\x89PNG\r\n\x1a\n", 8))
            r = ld_try(ld_pngrows, &c) ? CMM2_PICTURE_EDAMAGED : c.result;
        else
            r = ld_picerr(CMM2_PICTURE_EKIND, "Not a JPEG or PNG");
    }
    upng_alloc = NULL;
    upng_release = NULL;
    pjpeg_alloc = NULL;
    while(c.nblocks) p->release(c.blocks[--c.nblocks], p->user);
    ldpicnow = NULL;
    return r;
}
static int ld_picinfo(const cmm2_picture *p, cmm2_picture_info *info) {
    if(info == NULL) return ld_picerr(-3, "Missing argument");
    memset(info, 0, sizeof(*info));
    return ld_picture(p, info);
}
static int ld_picdecode(const cmm2_picture *p) { return ld_picture(p, NULL); }

// the clock by NTP, as the PicoMite's clock_ntp (services 24; Peter, 8 December 2026: the internet radio only makes
// sense if the clock is right). WEB NTP's query (MMntp.c): the clock set to UTC, the DS3231 too if OPTION DS3231 is ON,
// and datetime then gives it in OPTION TIMEZONE's zone; left alone with OPTION TIMEZONE OFF. Its status lines are not
// printed; its error is io_error()'s
extern void NtpSetClock(int timeout);
extern bool optionsuppressstatus;
static void ld_ntpbody(void *a) { NtpSetClock(*(int *)a); }
static int ld_clockntp(int timeout_ms) {
    if(Option.TimeZone == TIMEZONE_OFF) return 1;
    int net = LoaderNetPoll();
    if(net == 0) return -19;                                        // (-E_NODEV: no Wi-Fi, as the net_ services)
    if(net != 2) {
        strncpy(lderrmsg, "No network joined", sizeof(lderrmsg) - 1);
        return -4;
    }
    if(timeout_ms <= 0 || timeout_ms > 100000) timeout_ms = 5000;   // (WEB NTP's limit; 0: its default)
    bool quiet = optionsuppressstatus;
    optionsuppressstatus = 1;
    int r = ld_try(ld_ntpbody, &timeout_ms);
    optionsuppressstatus = quiet;
    return r;
}

// a USB touch screen (services 25; Peter, 8 December 2026: the internet radio worked without a keyboard, as the
// PicoMite's touch): its first contact, which USBTouch.c has scaled to the mode the screen is in. 1 with t (x, y,
// touched), 0 if there is no touch screen. The CMM2 has no other kind
static int ld_touch(int t[3]) {
    t[0] = t[1] = -1;
    t[2] = 0;
    if(!usb_touch_present) return 0;
    if(usb_touch_active) {
        t[0] = usb_touch_x;
        t[1] = usb_touch_y;
        t[2] = 1;
    }
    return 1;
}

static const struct cmm2_services ldsvc = {
    .version = CMM2IMG_API_VERSION, .size = sizeof(struct cmm2_services),
    .con_putc = ld_putc, .con_puts = ld_puts, .con_getc = ld_getc,
    .micros = MicrosNow, .delay_us = ld_delay, .datetime = ld_datetime,
    .file_open = ld_open, .file_close = ld_close, .file_read = ld_read, .file_write = ld_write, .file_seek = ld_seek,
    .file_tell = ld_tell, .file_size = ld_size, .file_sync = ld_sync, .file_remove = ld_remove,
    .file_rename = ld_rename, .dir_make = ld_mkdir, .dir_open = ld_opendir, .dir_read = ld_readdir,
    .dir_close = ld_closedir,
    .poll = ld_poll, .leave = ld_leaveprog, .cpu_hz = ld_cpuhz, .alloc = LoaderAlloc, .release = LoaderRelease,
    .opl_new = ld_oplnew, .opl_write = ld_oplwrite, .opl_generate = ld_oplgen, .opl_free = ld_oplfree,
    .video_mode = ld_vmode, .video_palette = ld_palette, .video_wait = ld_frame, .keys_held = ld_keys,
    .audio_start = ld_astart, .audio_stop = ld_astop, .audio_lock = ld_alock, .audio_unlock = ld_aunlock,
    .music_play = ld_mplay, .music_stop = OPLStreamStop, .music_volume = OPLStreamVolume, .music_pause = OPLStreamPause,
    .music_playing = OPLStreamPlaying, .music_rate = ld_mrate,
    .mouse = ld_mouse, .mouse_set = ld_mouseset, .con_screen = ld_conscreen,
    .break_take = ld_breaktake, .file_stat = ld_stat,
    .video_scaled = ld_vscaled, .frame_hook = ld_framehook, .dma2d_copy = ld_dma2dcopy, .dma2d_busy = ld_dma2dbusy,
    .pin_setup = ld_pinsetup, .pin_read = ld_pinread, .pin_write = ld_pinwrite, .adc_read = ld_adcread,
    .pwm_set = ld_pwmset, .pwm_stop = ld_pwmstop, .i2c_open = ld_i2copen, .i2c_close = ld_i2cclose,
    .i2c_xfer = ld_i2cxfer, .spi_open = ld_spiopen, .spi_close = ld_spiclose, .spi_xfer = ld_spixfer,
    .com_open = ld_comopen, .com_close = ld_comclose, .com_write = ld_comwrite, .com_read = ld_comread,
    .com_avail = ld_comavail, .io_error = ld_ioerror,
    .keys_raw = ld_keysraw,
    .gfx_cls = ld_gcls, .gfx_pixel = ld_gpixel, .gfx_line = ld_gline, .gfx_box = ld_gbox, .gfx_rbox = ld_grbox,
    .gfx_circle = ld_gcircle, .gfx_triangle = ld_gtriangle, .gfx_text = ld_gtext, .gfx_font = ld_gfont,
    .gfx_colour = ld_gcolour, .gfx_read = ld_gread, .gfx_write = ld_gwrite, .gfx_save = ld_gsave,
    .dir_change = ld_chdir, .dir_current = ld_getcwd,
    .mem_copy = memcpy, .mem_fill = memset, .mem_move = memmove,   // (Memory.c's, in ITCM)
    .libm = &ldlibm,
    .basic_cmd = ld_basic, .gfx_target = ld_gtarget, .font_size = ld_fontsize, .font_define = ld_fontdef,
    .basic_eval = ld_eval, .sound_state = ld_soundstate, .basic_prep = ld_prep, .basic_exec = ld_exec,
    .image_resize = ld_resize, .gamepad = USBGamepadState, .com_connected = ld_comconnected, .gamepad_axes = USBGamepadAxes,
    .dma2d_copy_nc = ld_dma2dcopync, .file_truncate = ld_truncate, .rtc_alarm = ld_rtcalarm,
    .net_poll = LoaderNetPoll, .net_join = LoaderNetJoin, .net_leave = LoaderNetLeave, .net_ifconfig = LoaderNetIfconfig,
    .net_dns = LoaderNetDns, .sock_open = LoaderSockOpen, .sock_bind = LoaderSockBind,
    .sock_connect = LoaderSockConnect, .sock_listen = LoaderSockListen, .sock_accept = LoaderSockAccept,
    .sock_send = LoaderSockSend, .sock_recv = LoaderSockRecv, .sock_state = LoaderSockState,
    .sock_close = LoaderSockClose, .led = ld_led, .gp_pin = ld_gppin,
    .picture_info = ld_picinfo, .picture_decode = ld_picdecode, .clock_ntp = ld_clockntp, .touch = ld_touch,
    .clock_utc = ld_clockutc, .clock_zone = ld_clockzone, .clock_to_utc = ld_clocktoutc,
    .tls_ca = LoaderTlsCa, .sock_tls = LoaderSockTls,
};

/*******************************************************************************************
 RUN "name.app"
*******************************************************************************************/
// zlib's CRC-32, from a table made in temporary memory
static uint32_t ld_crc(uint32_t *table, uint32_t crc, const unsigned char *p, uint32_t n) {
    crc = ~crc;
    while(n--) crc = table[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// argv: the file's name, then the words of text (a word in quotes may hold spaces), in one heap block
static char **ld_args(char *fname, char *text, int *argc) {
    int n = 1, len = strlen(fname) + 1;
    char *p, *s, **argv;
    for(p = text; ; ) {
        while(*p == ' ') p++;
        if(*p == 0) break;
        n++;
        if(*p == '"') { p++; while(*p && *p != '"') { p++; len++; } if(*p) p++; }
        else while(*p && *p != ' ') { p++; len++; }
        len++;
    }
    argv = GetMemory((n + 1) * sizeof(char *) + len);
    s = (char *)(argv + n + 1);
    argv[0] = s;
    strcpy(s, fname);
    s += strlen(fname) + 1;
    for(n = 1, p = text; ; ) {
        while(*p == ' ') p++;
        if(*p == 0) break;
        argv[n++] = s;
        if(*p == '"') { p++; while(*p && *p != '"') *s++ = *p++; if(*p) p++; }
        else while(*p && *p != ' ') *s++ = *p++;
        *s++ = 0;
    }
    argv[n] = NULL;
    *argc = n;
    return argv;
}

// what a program left open, closed and freed
static void ld_tidy(void) {
    int i;
    LoaderFrameFn = NULL;                                           // its frame hook and its copies (before its display goes)
    ld_dma2dstop();
    ld_iotidy();                                                    // its pins, PWM, buses and ports
    ld_astop();                                                     // its sound, and its music's synth (before its blocks)
    OPLClose();
    __set_BASEPRI(0);                                               // (audio_lock left on)
    for(i = 0; i < LD_FILES; i++) if(ldfile[i] && !ldmodfile[i]) { f_close(ldfile[i]); ld_free(ldfile[i]); ldfile[i] = NULL; }
    for(i = 0; i < LD_DIRS; i++) if(lddir[i]) { f_closedir(lddir[i]); FreeMemory(lddir[i]); lddir[i] = NULL; }
    for(i = 0; i < LD_BLOCKS; i++) if(ldblock[i]) { FreeMemory(ldblock[i]); ldblock[i] = NULL; }
    ld_fontsback();                                                 // (its fonts were in its memory)
    CloseAudio(1);                                                  // (what it played through basic_cmd: PLAY MODFILE...)
}

// BASIC's screen, kept before a program runs (or the display memory is lent) and put back after: a mode change clears
// it, but its mode, font, colours and palette (MAP's) are as they were
static int ldsaved, ldoldmode, ldoldcolour, ldoldpico, ldoldfont, ldoldfc, ldoldbc;
static uint32_t ldoldclut[256];
static void ld_screensave(void) {
    ldoldmode = VideoMode; ldoldcolour = VideoColour; ldoldpico = PicoActive;
    ldoldfont = gui_font; ldoldfc = gui_fcolour; ldoldbc = gui_bcolour;
    memcpy(ldoldclut, CLUT, sizeof(ldoldclut));
    ldpalette = ldvmode = 0;
    ldsaved = 1;
}
static void ld_screenback(void) {
    int changed;
    if(!ldsaved) return;
    ldsaved = 0;
    if(FontTable[gui_font >> 4] == NULL) SetFont(ldoldfont);       // (the console's font was one of the program's)
    changed = VideoMode != ldoldmode || VideoColour != ldoldcolour || PicoActive != ldoldpico;
    if(changed) {
        if(VideoColour != ldoldcolour && PageTable[WPN].address != NULL) {   // (a FRAMEBUFFER it left: setmode refuses a depth
            ReadPage = WritePage = 0;                               // change under one)
            FramebufferClose();
        }
        if(ldoldpico) PicoModeSet(PicoModeNow);                     // (OPTION PICOMITE's window: its MODE again)
        else setmode(ldoldmode, ldoldcolour, 0, 0);
        SetFont(ldoldfont);
        gui_fcolour = ldoldfc;
        gui_bcolour = ldoldbc;
    } else if(ldvmode) {                                            // BASIC's own mode, which setmode would not clear: what the
        gui_fcolour = ldoldfc;                                      // program left on the screen cleared, as a MODE clears it
        gui_bcolour = ldoldbc;                                      // (Peter, 12 Nov 2026: bbc.app's last picture, left in a G1's
        ClearScreen(gui_bcolour);                                   // MODE 1,8 page, came back in BASIC's palette, in blue)
        CurrentX = CurrentY = 0;
    }
    if(ldoldcolour == 8 && (changed || ldpalette)) {
        memcpy(CLUT, ldoldclut, sizeof(CLUT));
        ld_frame();
        HAL_LTDC_ConfigCLUT(&hltdc, CLUT, 256, 0);
    }
}

// a G1's borrowed run given back (after ld_tidy, or when a load fails): the heap no longer executable, the run freed, and
// the low mark malloc's arena may grow to put back to where it was before the load, or to the lowest block still in use.
// The display memory, if lent: cleared (MMBasic's pages, as after a MODE) and written out of the cache, execute-never
// again (Peter: those regions are set for the fastest reads and writes), and BASIC's screen put back
static void ld_giveback(void *oldmin) {
    LoaderNoSbrk = 0;
    if(ldlent2) {                                                   // (a G2's display memory not shown: cleared, as after a
        ldlent2 = 0;                                                // MODE, and written out of the cache)
        memset(ldlent2_at, 0, ldlent2_size);
        SCB_CleanInvalidateDCache_by_Addr((uint32_t *)ldlent2_at, ldlent2_size);
        ldlent2_at = NULL;
    }
    if(ldlent) {
        ldlent = 0;
        memset((void *)LOADER_VRAM_BASE, 0, LOADER_VRAM_SIZE);
        SCB_CleanInvalidateDCache_by_Addr((uint32_t *)LOADER_VRAM_BASE, LOADER_VRAM_SIZE);
        if(LoaderVram) { LoaderVram = 0; MPU_Config_nCacheable(0); }
        ld_screenback();
        { extern void WebGiveBack(void); WebGiveBack(); }          // (the network started again: its block was lent)
    }
    if(ldarea == NULL) return;
    if(LoaderExec) { LoaderExec = 0; MPU_Config_nCacheable(0); }
    FreeMemory(ldarea);
    ldarea = NULL;
    HeapLowMark(oldmin);
}

// a word of a Thumb-2 MOVT (T1) given another immediate: hw1 11110 i 101100 imm4, hw2 0 imm3 Rd imm8
static uint16_t ld_movt_imm(uint16_t *ins) {
    return ((ins[0] & 0xF) << 12) | ((ins[0] & 0x400) << 1) | ((ins[1] & 0x7000) >> 4) | (ins[1] & 0xFF);
}
static void ld_movt_set(uint16_t *ins, uint16_t v) {
    ins[0] = (ins[0] & ~0x040F) | ((v >> 12) & 0xF) | ((v & 0x800) >> 1);
    ins[1] = (ins[1] & ~0x70FF) | ((v & 0x700) << 4) | (v & 0xFF);
}

_Static_assert(CMM2XIP_RAM == 0x30000000 + SDMAP_SIZE && CMM2XIP_RAM + CMM2XIP_RAM_SIZE <= 0x30008000,
               "the in-place runtime's RAM is the 16 KB above the SDRAM heap's page map, below RAMBASE");

// the program file ld_app reads, open as ldfnbr (0: none)
static int ldfnbr;

// the file's next n bytes into buf: 1, or 0 if it is shorter or cannot be read
static int ld_get(void *buf, uint32_t n) {
    UINT got;
    return f_read(FileTable[ldfnbr].fptr, buf, n, &got) == FR_OK && got == n;
}
static void ld_done(void) {
    if(ldfnbr) FileClose(ldfnbr);
    ldfnbr = 0;
}

// the image read in at base checked by its CRC, and moved by its relocations (rel, or NULL if it has none) if it is not
// where it was linked: 0 if it is damaged
static int ld_fixup(char *base, uint32_t *rel, cmm2img_header *h) {
    uint32_t *table = GetTempMemory(256 * sizeof(uint32_t)), i, crc, off;
    int n;
    for(i = 0; i < 256; i++) {
        crc = i;
        for(n = 0; n < 8; n++) crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        table[i] = crc;
    }
    crc = ld_crc(table, 0, (unsigned char *)base, h->image_size);
    if(rel) crc = ld_crc(table, crc, (unsigned char *)rel, h->reloc_count * 4);
    if(crc != h->crc32) return 0;
    if((uint32_t)base != h->link_base) {                            // moved by a multiple of 64 KB: ABS32 words and MOVTs
        uint32_t delta = (uint32_t)base - h->link_base;
        for(i = 0; i < h->reloc_count; i++) {
            off = CMM2IMG_REL_OFFSET(rel[i]);
            if(off + 4 > h->image_size) return 0;
            if(CMM2IMG_REL_KIND(rel[i]) == CMM2IMG_REL_ABS32) {
                uint32_t w;
                memcpy(&w, base + off, 4);
                w += delta;
                memcpy(base + off, &w, 4);
            } else if(CMM2IMG_REL_KIND(rel[i]) == CMM2IMG_REL_MOVT) {
                uint16_t *ins = (uint16_t *)(base + off);
                ld_movt_set(ins, ld_movt_imm(ins) + (delta >> 16));
            } else return 0;
        }
    }
    return 1;
}

/* the file's length is what its header says. If not it is a copy that lost or gained bytes (XMODEM pads a file to a whole
   block), and is damaged: it was "Not a program this firmware can load", while the App User Guide's remedy, to copy it
   again, is under "The program file is damaged" (the conformance tests, and the PicoMite's, December 2026) */
static int ld_length(const cmm2img_header *h) {
    return f_size(FileTable[ldfnbr].fptr) == sizeof(*h) + h->image_size + h->reloc_count * 4;
}

// a file that starts as the PicoMite's programs and modules do (its loader/pmimg.h's PMIMG_MAGIC). They have the same
// names as ours, and an SD card is easily moved from one machine to the other, so one of them is refused by name
static int ld_picomite(const cmm2img_header *h) { return !memcmp(h->magic, "PICOIMG", 8); }

static void ld_modarea(void);

// the program fname from the card, or the runtime xip in the firmware's flash if xip is not NULL, run with text's words
// as its argv[1] on: its exit code, printed if not 0 (as shown's, or not if shown is NULL)
static int ld_app(char *fname, const cmm2xip_header *xip, char *text, char *shown) {
    char *p = text, **argv;
    cmm2img_header h;
    uint32_t *rel = NULL, i, stack, end, off;
    int n, argc, code;
    char *base = (char *)LOADER_BASE;
    uint32_t area = LOADER_SIZE;
    uint64_t need;
    int room = 0;
    void *oldmin = minMMheap;

    ld_modarea();                                                   // (a G2's SQL in the area: closed, or an error in a program)
    CloseAudio(1);                                                  // (first: its refills would stop while the program runs)
    if(!InitSDCard()) return 1;
    ldfnbr = 0;
    if(xip) {                                                       // in the flash: only its stack and heap in the area
        if(memcmp(xip->magic, CMM2XIP_MAGIC, 8) || xip->data_end - xip->data_start > CMM2XIP_RAM_SIZE ||
           xip->bss_end > CMM2XIP_RAM + CMM2XIP_RAM_SIZE) error("Not a program this firmware can load");
        memset(&h, 0, sizeof(h));
        h.api_version = xip->api_version;
        h.stack_size = xip->stack_size;
        h.heap_min = xip->heap_min;
    } else {
        n = FindFreeFileNbr();
        if(!BasicFileOpen(fname, n, FA_READ)) return 1;
        ldfnbr = n;
        memset(&h, 0, sizeof(h));
        if(!ld_get(&h, sizeof(h)) || memcmp(h.magic, CMM2IMG_MAGIC, 8)) {
            ld_done();
            if(ld_picomite(&h)) error("This program is for the PicoMite, not the CMM2");
            error("Not a loadable program");
        }
        if(h.hdr_version != CMM2IMG_HDR_VERSION || h.kind != CMM2IMG_KIND_APP || (h.link_base & 0xFFFF) ||
           h.image_size == 0 || (h.entry & ~1) >= h.image_size) {
            ld_done();
            error("Not a program this firmware can load");
        }
        if(!ld_length(&h)) { ld_done(); error("The program file is damaged"); }
    }
    stack = h.stack_size ? (h.stack_size + 7) & ~7 : CMM2IMG_STACK;
    end = (h.image_size + h.bss_size + 7) & ~7;
    if(h.api_version > CMM2IMG_API_VERSION) { ld_done(); error("Needs a newer firmware"); }
    if(G1Hardware && (h.flags & CMM2IMG_FLAG_G2)) { ld_done(); error("Needs a G2"); }
    int vram = G1Hardware && (h.flags & CMM2IMG_FLAG_VRAM), invram = 0, joined = 0;
    if(G1Hardware) {
        area = 0;
        // OPTION COMPILE's stream is just below the heap. With nothing running from it, it goes to the program too, and is
        // compiled again at the next RUN: it had taken 1 MB from a G1's programs and stood between the heap and the display
        // memory, so that CC stopped with "out of memory" and the NES emulator would not start (two users, 7 Nov 2026)
        int stream = RBStreamSize && !RBLive && (!vram || RB_STREAM_BASE == LOADER_VRAM_BASE + LOADER_VRAM_SIZE);
        if(((vram && SDRAMBASE == LOADER_VRAM_BASE + LOADER_VRAM_SIZE) || stream) && SbrkUnused()) {
            room = ((HeapBottomFree() - LD_G1_RESERVE) / RAMPAGESIZE) * RAMPAGESIZE;   // built --vram: one area, as a G2's
            if(room > 0x10000 && (ldarea = HeapClaimBottom(room)) != NULL) {   // 8 MB (Peter): the display memory and the
                joined = 1;                                         // heap's bottom above it, where newlib's arena would
                invram = vram;                                      // start, were it ever used (syscalls.c: it may not grow
                base = (char *)(vram ? LOADER_VRAM_BASE : RB_STREAM_BASE);   // meanwhile). (V8: the program is above the
                area = ((vram ? LOADER_VRAM_SIZE : 0) + (stream ? RBStreamSize : 0) + room) & ~7;   // heap, out of the way)
                if(stream) RBForget();
            }
        }
        if(!joined) {                                               // a G1: the heap's largest free run but the reserve, from
            room = LargestFreeOnHeap() - LD_G1_RESERVE;             // its first 64 KB boundary (the image's relocations
            if(room < 0) room = 0;                                  // allow a move by whole 64 KBs)
            if(room > 0x10000 && (ldarea = GetMemoryNull(room)) != NULL) {
                base = (char *)(((uint32_t)ldarea + 0xFFFF) & ~0xFFFF);
                area = ((uint32_t)ldarea + room - (uint32_t)base) & ~7;
            }
        }
    }
    // where it goes: its image, .bss and stack in one area (the relocations are read in above the .bss), its heap the
    // area's rest. Else a G1 lends a program built --vram its display memory as a second block: the program there if it
    // fits, the run it borrows then all heap; else the program in the run, the display memory a heap. Of two heaps the
    // larger is the start block's heap (malloc's: a program that knows nothing of heap2 has the most), the other heap2
    uint32_t place = end + (stack > h.reloc_count * 4 ? stack : h.reloc_count * 4), heapsize = 0, heap2size = 0;
    char *heap = NULL, *heap2 = NULL;
    if(joined) {
        ;
    } else if(vram && place <= LOADER_VRAM_SIZE) {
        invram = 1;
        if(ldarea) {
            heap2 = (char *)(((uint32_t)ldarea + 7) & ~7);
            heap2size = ((uint32_t)ldarea + room - (uint32_t)heap2) & ~7;
        }
        base = (char *)LOADER_VRAM_BASE;
        area = LOADER_VRAM_SIZE;
    } else if(vram) {
        heap2 = (char *)LOADER_VRAM_BASE;
        heap2size = LOADER_VRAM_SIZE;
    }
    if(place <= area) {
        heap = base + end;
        heapsize = area - end - stack;
    }
    ldlent2_at = NULL;
    if(!G1Hardware && (h.flags & CMM2IMG_FLAG_PAGES) && heap2 == NULL && !DisplayMerged) {  // (a G2's display memory not
        uint32_t lo = ShareNeeded ? ShareNeeded : 0xD0000000u, hi = RB_STREAM_BASE;           // shown, lent: ldlent2)
        uint32_t w = (uint32_t)PageTable[WritePage].address;
        if(lo + 0x100000u <= hi && !(w >= lo && w < hi)) {
            heap2 = ldlent2_at = (char *)lo;                        // (ldlent2 set once the load is sure to go on, below)
            heap2size = ldlent2_size = hi - lo;
        }
    }
    if(heap2size > heapsize && ldlent2_at == NULL) {                // (a G1's two blocks: the larger malloc's. A G2's
                                                                    // display memory stays heap2: the program asked for it)
        char *t = heap; heap = heap2; heap2 = t;
        uint32_t s = heapsize; heapsize = heap2size; heap2size = s;
    }
    need = (uint64_t)end + stack + h.heap_min;
    if(place > area || heapsize < h.heap_min) {
        ld_done();
        ld_giveback(oldmin);
        if(G1Hardware) {                                            // the largest block, which is what stops it: this had
            int most = area ? area : room;                          // named the display memory alone, with the heap free
            if(vram && most < LOADER_VRAM_SIZE) most = LOADER_VRAM_SIZE;
            if(invram && !joined && most < room) most = room;
            error("Needs % KB, % KB free in one block", (int)(need / 1024), most / 1024);
        }
        error("Needs % KB, more than the 8 MB", (int)(need / 1024));
    }
    ld_screensave();                                                // (BASIC's screen, put back at the end)
    if(ldlent2_at != NULL) ldlent2 = 1;                             // (a G2's display memory not shown, lent: see above)
    if(vram) {                                                      // the display memory lent: the screen first to a mode
        cmm2_video v;                                               // whose page is in the internal RAM (MODE 7,8), so that
        ldlent = 1;                                                 // nothing is drawn where the program goes
        { extern void WebLend(void); WebLend(); }                  // (with it the network block: Src/net, WebGiveBack)
        if(ld_vscaled(7, 8, 1, &v) < 0) { ld_done(); ld_giveback(oldmin); error("Cannot lend the display memory"); }
    }
    for(off = 0; off < h.image_size; off += i) {                    // the image, straight into its place
        i = h.image_size - off;
        if(i > 0x10000) i = 0x10000;
        if(!ld_get(base + off, i)) { ld_done(); ld_giveback(oldmin); error("Cannot read the program"); }
        { extern void LoaderNetLoadPump(void); LoaderNetLoadPump(); }   // (the radio pumped as it reads: LoaderNet.c)
    }
    if(h.reloc_count) {
        rel = (uint32_t *)(base + end);
        if(!ld_get(rel, h.reloc_count * 4)) { ld_done(); ld_giveback(oldmin); error("Cannot read the program"); }
    }
    ld_done();
    if(xip) {                                                       // its .data and .bss in the D2 RAM; the code stays put
        memcpy((void *)xip->data_start, (const void *)xip->data_load, xip->data_end - xip->data_start);
        memset((void *)xip->bss_start, 0, xip->bss_end - xip->bss_start);
    } else {
        if(!ld_fixup(base, rel, &h)) { ld_giveback(oldmin); error("The program file is damaged"); }
        memset(base + h.image_size, 0, h.bss_size);
        SCB_CleanDCache_by_Addr((uint32_t *)base, h.image_size + h.bss_size);   // the code to the SDRAM, where it is
        SCB_InvalidateICache();                                     // fetched (a program run before may be in the cache)
    }
    argv = ld_args(fname, p, &argc);
    ldstart.svc = &ldsvc;
    ldstart.argc = argc;
    ldstart.argv = argv;
    ldstart.heap = heap;
    ldstart.heap_size = heapsize;
    ldstart.heap2 = heap2size ? heap2 : NULL;
    ldstart.heap2_size = heap2size;
    ldstart.base = xip ? (uint32_t)xip : (uint32_t)base;
    MMAbort = 0;
    ldscreen = 1;
    ldmousetried = 0;
    if(ldarea && (!invram || joined)) LoaderExec = 1;               // (a G1: the run it borrows executable while the program
    if(invram) LoaderVram = 1;                                      // runs, and the display memory when the program is there)
    LoaderNoSbrk = joined;
    if(LoaderExec || LoaderVram) MPU_Config_nCacheable(0);
    {                                                               // (its code, for the network's pump: LoaderNet.c)
        extern void LoaderNetProgramStart(uint32_t lo, uint32_t hi);
        if(xip) LoaderNetProgramStart((uint32_t)xip, xip->data_load);
        else LoaderNetProgramStart((uint32_t)base, (uint32_t)base + h.image_size);
    }
    ldstacktop = (uint32_t)base + area;
    lderrorto = NULL;
    {                                                               // (for CrashStart, should it crash: its file's name)
        const char *s = fname, *q;
        for(q = fname; *q; q++) if(*q == '/' || *q == ':') s = q + 1;
        strncpy(Crash.name, s, sizeof(Crash.name) - 1);
        Crash.name[sizeof(Crash.name) - 1] = 0;
        Crash.base = xip ? (uint32_t)xip : (uint32_t)base;
        Crash.size = xip ? CMM2XIP_FLASH_SIZE : h.image_size;
    }
    LoaderActive = 1;
    code = LoaderCall(xip ? (void *)xip->entry : base + h.entry, &ldstart, (uint32_t)base + area);
    { extern void NetPollHold(int on); NetPollHold(1); }            // (no network error until all this is done)
    LoaderActive = 0;
    { extern void LoaderNetProgramEnd(void); LoaderNetProgramEnd(); }
    ld_tidy();                                                      // (a Ctrl-C stays: the BASIC program stops next)
    ld_giveback(oldmin);
    ConsoleRxBufTail = ConsoleRxBufHead;                            // (the keys the program had, not typed into BASIC)
    ld_screenback();
    ld_conback();                                                   // (after it: the font is BASIC's again)
    FreeMemory(argv);
    { extern void NetPollHold(int on); NetPollHold(0); }
    if(lderrorto) {                                                 // an error in it: on to where error() was going
        void *to = lderrorto;
        lderrorto = NULL;
        longjmp(*(jmp_buf *)to, 1);
    }
    if(code && shown) {
        char b[STRINGSIZE + 40];
        snprintf(b, sizeof(b), "%s ended with code %d\r\n", shown, code);
        MMPrintString(b);
    }
    return code;
}

/* The start after a crash (RESTART_CRASH: CrashRestart, stm32h7xx_it.c, noted it in Crash and restarted the board): where
   it was, on the console (in a loadable program, the address as it was linked, for addr2line: a G1 moves it), and OPTION
   AUTORUN turned off and saved, as the PicoMite turns it off, unless it was given NORESET. 1: it is not to run now. A
   crash in the start-up itself, before AUTORUN's turn, saves nothing, as the saving may be what crashed. */
int CrashStart(void) {
    char b[160];
    int n, in = Crash.app && Crash.pc - Crash.base < Crash.size;
    int fw = !in && (Crash.pc - 0x08000000u < 0x200000u || Crash.pc < 0x10000u);   // (else a jump to nowhere: the program's)
    if(Crash.magic != CRASH_MAGIC) return 0;
    Crash.name[sizeof(Crash.name) - 1] = 0;
    n = snprintf(b, sizeof(b), "Restarted after a crash");
    if(Crash.app) n += snprintf(b + n, sizeof(b) - n, fw ? " in the firmware, with %s running," : " in %s", Crash.name);
    n += snprintf(b + n, sizeof(b) - n, " at &H%08lX, fault &H%lX",
                  (unsigned long)(in && Crash.base >= 0xD0000000u ? Crash.pc - Crash.base + LOADER_BASE : Crash.pc),
                  (unsigned long)Crash.cfsr);
    if(Crash.addr != 0xFFFFFFFFu) snprintf(b + n, sizeof(b) - n, ", address &H%08lX", (unsigned long)Crash.addr);
    MMPrintString(b);
    PRet();
    if(!Option.Autorun || (Option.Autorun & AUTORUN_NORESET)) return 0;
    if(Crash.boots == 0) {
        LoadOptions();                                              // (the saved record, so nothing set only in memory is saved)
        Option.Autorun = false;
        SaveOptions(1);
        MMPrintString("OPTION AUTORUN is now OFF\r\n");
    }
    return 1;
}

/* ---- modules (CMM2IMG_KIND_MODULE; docs/SQL_Plan.md, step 3) ----
   A module is loaded beside the BASIC program and kept, one in each slot (15 Nov 2026: USER's beside SQL's).

   SQL's (LOADER_MOD_SQL) is the SQL command's SQLite (A:/sql/sql.mod, Src/SQL.c). On a G2 it is loaded at the
   applications' 8 MB (LOADER_BASE), where it is linked, executable already, and its C library's heap is what the area
   has left (Peter, 13 Nov 2026: SQL there, BASIC's heap untouched): a program run there closes it first (ld_modarea:
   an error from a BASIC program). On a G1 its image goes into a block of MMBasic's heap from a 64 KB boundary (its
   relocations allow whole 64 KBs, as a G1's programs are placed), its heap a second block, and the heap is executable
   while it is there (LoaderModExec: regions 8 and 9, as for a program). Either way its stack follows its .bss, and the
   firmware calls its functions through LoaderModFn, on that stack (SQLite's recursion is not for the main stack: 18 KB
   in the DTCM at least).

   USER's (LOADER_MOD_USER) is the user's own, the USER command's (Src/User.c). On either board its image goes into the
   heap's executable window (GetExecMemory: MPU region 15, where a program's CSUBs run) from a 64 KB boundary, and its
   C library's heap into the heap. User.c calls its functions on the main stack, as a CSUB's are called, so that they
   can call the interpreter, an error leaves them as it leaves a command, and a USER( in a USER command's arguments can
   call the module again; the stack after its .bss is for its start alone.

   GIT's (LOADER_MOD_GIT) is A:/git/git.mod, the GIT command's (User.c's cmd_git, docs/Git_Plan.md), a USER module in a
   slot of its own, as NN's is: it reaches GitHub through the network services, with TLS (version 27).

   NN's (LOADER_MOD_NN) is A:/nn/nn.mod, a USER module that runs neural networks (User.c's cmd_nn, docs/Neural_Net_Plan.md),
   placed and called as USER's are, in a slot of its own so that a program can have its own USER module beside it. NN OPEN
   loads it with a heap the size the model needs.

   TTS's (LOADER_MOD_TTS) is A:/tts/tts.mod, PLAY TTS's speech (TTS.c, apps/tts), placed as USER's are. Its functions are
   called on its own stack, as SQL's are: its work is done from the routine checks, which run on a thread's stack too,
   and on SQL's while SQL works.

   TTF's (LOADER_MOD_TTF) is A:/ttf/ttf.mod, the TrueType fonts (TTF.c, apps/ttf), placed and called as TTS's are: statements,
   PRINT and the GUI's drawing call it.

   A module goes when its command closes it, or when the heap does (HeapWipe: RUN, NEW, a program loaded, CHAIN), its
   forget() called first and its files closed after. */
#define LD_MOD_HEAP 0x10000                                         // a USER module's C library's heap if its header asks none
int LoaderModExec;                                                  // 1 while SQL's module is in a G1's heap
static uint32_t ldmodsp __attribute__((used));                      // the stack LoaderModCall uses: its top
static void *ldmodfn __attribute__((used));                         // the function LoaderModCall calls

// ldmodfn called on the module's stack, with r0-r3 and the FPU's argument registers as they came, its results (r0-r1,
// s0/d0) as it leaves them: so cast to the function's own type, LoaderModFn(f) calls f with any arguments that are all
// in registers (four words at most). A module's function is never called from inside another's, but for TTS's from the
// routine checks SQL's makes: by then this has done with ldmodsp and ldmodfn, and each has a stack of its own.
__attribute__((naked)) static void LoaderModCall(void) {
    __asm volatile(
        "push {r4, lr}           \n"
        "mov r4, sp              \n"
        "ldr r12, =ldmodsp       \n"
        "ldr r12, [r12]          \n"
        "mov sp, r12             \n"
        "ldr r12, =ldmodfn       \n"
        "ldr r12, [r12]          \n"
        "blx r12                 \n"
        "mov sp, r4              \n"
        "pop {r4, pc}            \n"
        ".ltorg                  \n");
}
// fn, of the module in slot, to be called on that module's stack
void *LoaderModFnIn(int slot, const void *fn) { ldmodfn = (void *)fn; ldmodsp = ldmod[slot].sp; return (void *)LoaderModCall; }
void *LoaderModFn(const void *fn) { return LoaderModFnIn(LOADER_MOD_SQL, fn); }

// the table of slot's module (a cmm2mod_head first), or NULL if none is loaded: a command that keeps the table compares
// it with this before each use, since the heap may have gone since
const void *LoaderModuleTable(int slot) { return ldmod[slot].head; }
const void *LoaderModuleHead(void) { return ldmod[LOADER_MOD_SQL].head; }

// the bytes of SQL's module's own heap (its C library's: the pool is in it)
uint32_t LoaderModuleHeapSize(void) { return ldmod[LOADER_MOD_SQL].head ? ldmod[LOADER_MOD_SQL].start.heap_size : 0; }

// before a program runs in the applications' area: a G2's module there (SQL) goes first, at the prompt; from a BASIC
// program it is an error, so that a database open there is never closed under the program (Peter, 13 Nov 2026: SQL in
// a G2's applications' area, as programs that use it and run an application are few)
static void ld_modarea(void) {
    if(G1Hardware && !CurrentLinePtr) { TTSDrop(); TTFDrop(); }     // (at the prompt: a G1's program borrows the heap they are in)
    if(!ldmod[LOADER_MOD_SQL].head || !ldmod[LOADER_MOD_SQL].area) return;
    if(CurrentLinePtr) error("SQL CLOSE first: the database is in the programs' memory");
    LoaderModuleDrop(LOADER_MOD_SQL);
}

// slot's module gone: its forget() called, its files closed, its blocks freed (a G1's heap execute-never again)
void LoaderModuleDrop(int slot) {
    ldmod_t *m = &ldmod[slot];
    int i;
    if(m->head) {
        const cmm2mod_head *t = m->head;
        m->head = NULL;
        if(t->forget) {
            if(slot != LOADER_MOD_SQL) t->forget();                 // (USER's and NN's on the main stack, as their other functions)
            else ((void (*)(void))LoaderModFnIn(slot, (const void *)t->forget))();
        }
    }
    for(i = 0; i < LD_FILES; i++) if(ldfile[i] && ldmodfile[i] == slot + 1) { f_close(ldfile[i]); ld_free(ldfile[i]); ldfile[i] = NULL; ldmodfile[i] = 0; }
    if(m->heap) FreeMemory(m->heap);
    if(m->block) FreeMemory(m->block);
    m->heap = m->block = NULL;
    m->area = 0;
    m->size = 0;
    m->name[0] = 0;
    if(slot == LOADER_MOD_SQL && LoaderModExec) { LoaderModExec = 0; MPU_Config_nCacheable(0); }
}

// every module gone (HeapWipe)
void LoaderModuleForget(void) {
    TTSDrop();                                                      // (PLAY TTS's: its sound off first)
    TTFDrop();                                                      // (the TrueType fonts', out of the font table first)
    for(int s = LOADER_MODS - 1; s >= 0; s--) LoaderModuleDrop(s);
    LoaderNetClose();                                               // and the sockets a module had (GIT's: TLS, whose
}                                                                   // state is in this heap: version 27, LoaderNet.c)

// a block of the executable window, as ld_try runs it (GetExecMemory's error caught: the module's file is open)
typedef struct { uint32_t size; void *p; } ldexecreq;
static void ld_execmembody(void *a) { ldexecreq *r = a; r->p = GetExecMemory(r->size); }

// the module in fname loaded as SQL's, with heap bytes of heap for its C library: its table, or an MMBasic error
const void *LoaderModule(char *fname, uint32_t heap) { return LoaderModuleLoad(LOADER_MOD_SQL, fname, heap, NULL); }

// the module in fname loaded in slot (or the one loaded there, if it is that), with heap bytes of heap for its C library
// (0: on a G2, SQL's all the area has; a USER module the least its header asks, else LD_MOD_HEAP) and basic its start
// block's: its table, or an MMBasic error
const void *LoaderModuleLoad(int slot, char *fname, uint32_t heap, const void *basic) {
    ldmod_t *m = &ldmod[slot];
    cmm2img_header h;
    uint32_t *rel = NULL, stack, end, place, off, i;
    const cmm2mod_head *t;
    char *base, *hp;
    int n;
    if(m->head && !strcasecmp(m->name, fname)) return m->head;
    LoaderModuleDrop(slot);
    if(strlen(fname) >= sizeof(m->name)) error("Invalid file name");
    if(!InitSDCard()) error("SD card not found");
    n = FindFreeFileNbr();
    if(!BasicFileOpen(fname, n, FA_READ)) error("Cannot find $", fname);
    ldfnbr = n;
    memset(&h, 0, sizeof(h));
    if(!ld_get(&h, sizeof(h)) || memcmp(h.magic, CMM2IMG_MAGIC, 8) || h.hdr_version != CMM2IMG_HDR_VERSION ||
       h.kind != CMM2IMG_KIND_MODULE || (h.link_base & 0xFFFF) || h.image_size == 0 || (h.entry & ~1) >= h.image_size) {
        ld_done();
        if(ld_picomite(&h)) error("$ is for the PicoMite, not the CMM2", fname);
        error("$ is not a module this firmware can load", fname);
    }
    if(!ld_length(&h)) { ld_done(); error("$ is damaged", fname); }
    if(h.api_version > CMM2IMG_API_VERSION) { ld_done(); error("$ needs a newer firmware", fname); }
    if(G1Hardware && (h.flags & CMM2IMG_FLAG_G2)) { ld_done(); error("$ needs a G2", fname); }
    stack = h.stack_size ? (h.stack_size + 7) & ~7 : CMM2IMG_STACK;
    end = (h.image_size + h.bss_size + 7) & ~7;
    place = end + (stack > h.reloc_count * 4 ? stack : h.reloc_count * 4);   // (the relocations read in where the stack goes)
    if(heap == 0 && slot != LOADER_MOD_SQL) heap = h.heap_min ? h.heap_min : LD_MOD_HEAP;
    heap = (heap + 7) & ~7;
    if(slot == LOADER_MOD_SQL && !G1Hardware) {                     // SQL's on a G2: the applications' 8 MB, where it is
        uint32_t room;                                              // linked (no move), its heap all that is left there
        base = (char *)LOADER_BASE;                                 // unless less is asked for (Peter, 13 Nov 2026); BASIC's
        hp = (char *)(((uint32_t)base + place + 7) & ~7);           // heap untouched
        room = (LOADER_BASE + LOADER_SIZE - (uint32_t)hp) & ~7;
        if(heap > room) { ld_done(); error("$ has % KB, not %", fname, (int)(room / 1024), (int)(heap / 1024)); }
        if(heap == 0) heap = room;
        m->area = 1;
    } else if(slot == LOADER_MOD_SQL) {                             // SQL's on a G1: two blocks of the heap
        if(heap == 0 || (m->block = GetMemoryNull(place + 0x10000)) == NULL || (m->heap = GetMemoryNull(heap)) == NULL) {
            ld_done();
            LoaderModuleDrop(slot);
            error("$ needs % KB of the heap", fname, (int)((place + 0x10000 + heap) / 1024));
        }
        base = (char *)(((uint32_t)m->block + 0xFFFF) & ~0xFFFF);
        hp = m->heap;                                               // (GetMemory's blocks are 8-byte aligned)
    } else {                                                        // USER's: the executable window, and the heap
        ldexecreq r = {place + 0x10000, NULL};
        if(ld_try(ld_execmembody, &r) || r.p == NULL) {
            ld_done();
            error("$ needs % KB of executable memory", fname, (int)(r.size / 1024));
        }
        m->block = r.p;
        if((m->heap = GetMemoryNull(heap)) == NULL) {
            ld_done();
            LoaderModuleDrop(slot);
            error("$ needs % KB of the heap", fname, (int)(heap / 1024));
        }
        base = (char *)(((uint32_t)m->block + 0xFFFF) & ~0xFFFF);
        hp = m->heap;
    }
    for(off = 0; off < h.image_size; off += i) {
        i = h.image_size - off;
        if(i > 0x10000) i = 0x10000;
        if(!ld_get(base + off, i)) { ld_done(); LoaderModuleDrop(slot); error("Cannot read $", fname); }
        { extern void LoaderNetLoadPump(void); LoaderNetLoadPump(); }   // (the radio pumped as it reads: LoaderNet.c)
    }
    if(h.reloc_count) {
        rel = (uint32_t *)(base + end);
        if(!ld_get(rel, h.reloc_count * 4)) { ld_done(); LoaderModuleDrop(slot); error("Cannot read $", fname); }
    }
    ld_done();
    if(!ld_fixup(base, rel, &h)) { LoaderModuleDrop(slot); error("$ is damaged", fname); }
    memset(base + h.image_size, 0, h.bss_size);
    SCB_CleanDCache_by_Addr((uint32_t *)base, h.image_size + h.bss_size);   // the code to the SDRAM, where it is fetched
    SCB_InvalidateICache();
    if(slot == LOADER_MOD_SQL && !m->area) {                        // (a G2's area is executable already: MPU region 8; the
        LoaderModExec = 1;                                          // window, MPU region 15)
        MPU_Config_nCacheable(0);                                   // (the heap executable)
    }
    memset(&m->start, 0, sizeof(m->start));
    m->start.svc = &ldsvc;
    m->start.heap = hp;
    m->start.heap_size = heap;
    m->start.base = (uint32_t)base;
    m->start.basic = basic;
    m->sp = ((uint32_t)base + end + stack) & ~7;
    m->size = h.image_size;                                         // (a file it opens from its start is its own)
    t = ((const cmm2mod_head *(*)(cmm2img_start *))LoaderModFnIn(slot, base + h.entry))(&m->start);
    if(t == NULL || t->magic != CMM2MOD_MAGIC) { LoaderModuleDrop(slot); error("$ is not a module", fname); }
    m->head = t;
    strcpy(m->name, fname);
    return t;
}

// the C compiler (cc.app) run on src, its object to bc, with the options' words before the source: an error if it fails
// (its messages, file:line, are on the console already)
static void ld_compile(char *src, char *bc, char *options) {
    char args[STRINGSIZE * 3];
    snprintf(args, sizeof(args), "-o \"%s\" %s \"%s\"", bc, options, src);
    if(ld_app(LD_CC_DIR "cc.app", NULL, args, NULL)) error("$ did not compile", src);
}

// a loadable program that a command runs for itself, args its words: its exit code
int LoaderApp(char *fname, char *args) {
    return ld_app(fname, NULL, args, NULL);
}

// prog.c's object, prog.bc beside it
static void ld_bcname(char *src, char *bc) {
    int n = strlen(src);
    if(n < 3 || n + 2 > STRINGSIZE - 1) error("Invalid file name");
    memcpy(bc, src, n - 2);
    strcpy(bc + n - 2, ".bc");
}

extern const uint8_t MmbrunImage[];                                 // mmbrun, at CMM2XIP_FLASH (bank 2's sector 2: .xip)
_Static_assert(CMM2XIP_FLASH == FLASH_SAVED_OPTION_ADDR + SAVED_OPTIONS_SIZE, "mmbrun follows the options in sector 2");

// a compiled program, C or translated BASIC, run by mmbrun in place in the firmware's flash (the one runtime, Peter 4 Nov
// 2026: bcrun with the BASIC runtime, which a C program leaves alone), the words after it its argv[1] on
static void ld_bc(char *bc, char *text) {
    char args[STRINGSIZE * 2];
    snprintf(args, sizeof(args), "\"%s\" %s", bc, text);
    ld_app("mmbrun", (const cmm2xip_header *)MmbrunImage, args, bc);
}

// a file's date and time as one number (FAT's: 2 second steps), or -1 if it is not there
static int64_t ld_ftime(char *name) {
    char p[FF_MAX_LFN + 4];
    FILINFO fno;
    if(ld_path(name, p) || f_stat(p, &fno) != FR_OK) return -1;
    return ((int64_t)fno.fdate << 16) | fno.ftime;
}

// RUN of a loadable program (.app), a compiled C program (.bc) or a C source (.c: compiled first to the .bc beside it,
// unless that is newer). 0 for any other name: RUN carries on with a BASIC program.
int LoaderRun(char *name) {
    char fname[STRINGSIZE], *p;
    int n;
    if(name) strcpy(fname, name);                                   // RUN f$: its value
    else {                                                          // RUN "name": the quoted name of the line's text
        p = runcmd;
        if(*p++ != '"') return 0;
        for(n = 0; *p && *p != '"' && n < STRINGSIZE - 1; ) fname[n++] = *p++;
        fname[n] = 0;
    }
    char *e = strrchr(fname, '.');
    if(e == NULL || (strcasecmp(e, ".APP") && strcasecmp(e, ".BC") && strcasecmp(e, ".C"))) return 0;
    RunPrelude();                                                   // (the console's reset and all, as for a BASIC program)
    p = runcmd;                                                     // the words after the name's comma (runcmd is "name",text)
    if(*p == '"') { p++; while(*p && *p != '"') p++; if(*p) p++; }
    while(*p == ' ') p++;
    if(*p == ',') p++;
    if(!strcasecmp(e, ".APP")) ld_app(fname, NULL, p, fname);
    else if(!strcasecmp(e, ".BC")) ld_bc(fname, p);
    else {
        char bc[STRINGSIZE];
        int64_t ct;
        ld_bcname(fname, bc);
        if(!InitSDCard()) return 1;
        if((ct = ld_ftime(fname)) < 0) error("Cannot find $", fname);
        if(ld_ftime(bc) <= ct) ld_compile(fname, bc, "");          // (missing, or not newer: FAT's times are 2 s apart)
        ld_bc(bc, p);
    }
    return 1;
}

// CC file$ [, options$]: file$ compiled by the C compiler, prog.c to prog.bc beside it; options$ the compiler's (-v: each
// pass shown, -k: the intermediate files kept, -o name: another object's name)
void cmd_cc(void) {
    char src[STRINGSIZE], bc[STRINGSIZE], options[STRINGSIZE];
    getargs(&cmdline, 3, ",");
    if(argc != 1 && argc != 3) error("Argument count");
    strcpy(src, getCstring(argv[0]));
    strcpy(options, argc == 3 ? (char *)getCstring(argv[2]) : "");
    ld_bcname(src, bc);
    if(!InitSDCard()) return;
    if(ld_ftime(src) < 0) error("Cannot find $", src);
    ld_compile(src, bc, options);
}
