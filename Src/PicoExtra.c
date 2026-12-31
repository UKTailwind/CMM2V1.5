/* PicoExtra.c - what OPTION PICOMITE does that only a statement or a function of the program asks for: the PicoMite's OPTIONs
   that are taken and do nothing, its other MM.INFO items, RTC, LOAD, SAVE and the like. The mode itself is PicoMode.c's.
   In bank 2's sector 2, after the options and mmbrun (the link script's .xip2: bank 1, .bank2 and .net are full), which
   SaveOptions keeps in RAM while it erases the sector: so nothing here may be called by an interrupt, by routinechecks()
   or at the start-up, and nothing that writes the flash is here. */
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "PicoMode.h"
#include "Thread.h"

int PicoIsPC3(void) {
    const char *n = PicoDeviceName();
    return n != NULL && strstr(n, "PC3") != NULL;
}

/* The OPTIONs of a PicoMite's own hardware, its pins, power, drives' and panels' wiring: a program or a user may give
   them, and there is nothing here for them to set, so they are taken and do nothing. (Called last: OPTION's own come
   first, as does all of OPTION AUDIO BLUETOOTH.) */
int PicoOptionTaken(char *p) {
    static const char *const names[] = {"AUTOREFRESH", "BACKLIGHT", "CPUSPEED", "CYW43 PINS",
        "FAST AUDIO", "GPS", "HDMI PINS", "HEARTBEAT", "LCD SPI", "LCD320", "LCDPANEL", "LOCAL KEYBOARD", "MODBUFF",
        "PLATFORM", "POWER", "PS2 PINS", "PSRAM PIN", "RTC AUTO", "SDCARD", "SERIAL CONSOLE", "SYSTEM I2C", "SYSTEM SPI",
        "TOUCH", "VGA PINS"};
    if(PicoFlavour() == PICO_NONE) return 0;
    for(int i = 0; i < (int)(sizeof(names) / sizeof(names[0])); i++) if(checkstring(p, (char *)names[i])) return 1;
    return 0;
}

// the PicoMite's OPTION CPUSPEED can be khz: its PLL's VCO, a whole number of 12 MHz, divided by 1 to 7 twice
static int PicoCpuSpeed(int khz) {
    for(int n = 320; n >= 16; n--) {
        int vco = n * 12000;
        if(vco < 750000 || vco > 1600000) continue;
        for(int a = 7; a >= 1; a--) for(int b = a; b >= 1; b--) if(vco % (a * b) == 0 && vco / (a * b) == khz) return 1;
    }
    return 0;
}

/* MM.INFO's items that only a PicoMite has, about its own chip and firmware (MM.INFO calls it for a name it does not
   know, sret a temporary string): those with a sensible answer here give it, the others 0. */
int PicoInfo(char *p) {
    extern char _estack[];
    static const char *const zero[] = {"CHEAPMAX", "CHEAPTOTAL", "DEBUG", "FLASHTOP", "MODBUFF ADDRESS", "PWM COUNT", "PWM DUTY",
        "PWM SLICE", "TLSHEAP", "ADC"};
    char *q;
    if(PicoFlavour() == PICO_NONE) return 0;
    targ = T_INT;
    iret = 0;
    if(checkstring(p, "AUTORUN")) {
        strcpy(sret, Option.Autorun ? "On" : "Off");
        CtoM(sret);
        targ = T_STR;
    } else if(checkstring(p, "STACKPEAK")) iret = (int64_t)((uint32_t)_estack - StackLowest());
    else if(checkstring(p, "SYSTICK")) iret = SysTick->VAL;
    else if(checkstring(p, "SPI SPEED")) StandardError(45);         // (a PC3's: it has no system SPI)
    else if((q = checkstring(p, "VALID CPUSPEED"))) {
        int khz = getint(q, 252000, 496000);
        iret = PicoCpuSpeed(khz);
        targ = T_INT;
    } else {
        for(int i = 0; i < (int)(sizeof(zero) / sizeof(zero[0])); i++) if(checkstring(p, (char *)zero[i])) return 1;
        return 0;
    }
    return 1;
}

/* RTC, the PicoMite's command for a clock chip, which a PC3 has on its board. Here TIME$ and DATE$ are the clock (Clock.c
   keeps the DS3231 with them), so GETTIME has nothing to do and SETTIME sets them; the registers are the DS3231's. RTC is
   no command of ours: a statement that starts with a name that is none comes here before "Unknown command". */
int PicoCommand(char *p) {
    extern uint8_t DS3231_WR_Reg(uint16_t reg, uint8_t *buf, uint8_t len);
    extern uint8_t DS3231_RD_Reg(uint16_t reg, uint8_t *buf, uint8_t len);
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    char *q;
    uint8_t v = 0;
    if(PicoFlavour() == PICO_NONE || (p = checkstring(p, "RTC")) == NULL) return 0;
    if(checkstring(p, "GETTIME")) return 1;
    if((q = checkstring(p, "SETTIME"))) {
        int y, mo, d, h, mi, s = 0;
        getcsvalues(&q, 11);
        if(argc == 1) {                                             // "DD/MM/YY HH:MM[:SS]" or "DD/MM/YYYY HH:MM[:SS]"
            char *t = getCstring(argv[0]);
            char c1, c2;
            if(sscanf(t, "%d%c%d%c%d %d:%d:%d", &d, &c1, &mo, &c2, &y, &h, &mi, &s) < 7 || (c1 != '/' && c1 != '-') || c2 != c1)
                error("Date/time format");
        } else {
            if(argc != 11) StandardError(2);
            y = getint(argv[0], 0, 2099);
            mo = getint(argv[2], 1, 12);
            d = getint(argv[4], 1, 31);
            h = getint(argv[6], 0, 23);
            mi = getint(argv[8], 0, 59);
            s = getint(argv[10], 0, 59);
        }
        y = y % 100 + 2000;
        if(mo < 1 || mo > 12) error("Month is not valid");
        if(d < 1 || d > days[mo - 1] + (mo == 2 && y % 4 == 0)) error("Day is invalid");
        if(h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 59) error("Invalid time");
        ClockSetLocal(y, mo, d, h, mi, s, 0);
        return 1;
    }
    if((q = checkstring(p, "GETREG"))) {
        void *ptr;
        int reg, type;
        getcsvaluesbut(&q, 3, ARG_LEAVE(1));                        // (the variable is not worked out)
        if(argc != 3) StandardError(2);
        reg = getint(argv[0], 0, 255);
        ptr = findvar(argv[2], V_FIND);
        if(VREC(VarIndex)->type & T_CONST) StandardError(22);
        type = FoundType();
        if(type & T_STR) StandardError(6);
        if(Option.RTCinstalled == 0 || DS3231_RD_Reg(reg, &v, 1)) StandardError(30);
        if(type & T_NBR) *(MMFLOAT *)ptr = v;
        else *(long long int *)ptr = v;
        return 1;
    }
    if((q = checkstring(p, "SETREG"))) {
        int reg;
        getcsvalues(&q, 3);
        if(argc != 3) StandardError(2);
        reg = getint(argv[0], 0, 255);
        v = getint(argv[2], 0, 255);
        if(Option.RTCinstalled == 0 || DS3231_WR_Reg(reg, &v, 1)) StandardError(30);
        return 1;
    }
    error("Unknown command");
    return 1;
}

// LOAD DATA and SAVE DATA (wr) at an address that is not a word's (OPTION PICOMITE: rounded down otherwise): through a
// buffer that is, as FatFs hands whole sectors to the card's DMA. The bytes moved
unsigned int FileDataOdd(int fnbr, char *address, unsigned int size, int wr) {
    char *b = GetTempMemory(8192);
    unsigned int done = 0, n, k;
    while(done < size) {
        k = size - done > 8192 ? 8192 : size - done;
        if(wr) memcpy(b, address + done, k);
        FSerror = wr ? f_write(FileTable[fnbr].fptr, b, k, &n) : f_read(FileTable[fnbr].fptr, b, k, &n);
        if(FSerror != FR_OK || n != k) break;
        if(!wr) memcpy(address + done, b, k);
        done += k;
        routinechecks(1);
    }
    return done;
}

/* OPTION PICOMITE: the PicoMite's LOAD file$ [, R] [, C], a program. Here the program in memory is always a file's, the
   last one that was run or edited, so LOAD makes the file that one, as RUN does, without starting it. With R it is
   RUN file$, at the prompt or in a program. C (leave the comments out) changes nothing. */
void PicoLoad(void) {
    static char __attribute__((section(".d2bss"))) name[STRINGSIZE + 2];
    extern int executerun;
    int run = 0;
    char *f;
    ThreadMainOnly();                                               // (a thread cannot replace the program: Thread.c)
    getargs(&cmdline, 5, ",");
    if(!(argc & 1)) error("Syntax");
    for(int i = 2; i < argc; i += 2) {
        if(checkstring(argv[i], "R")) run = 1;
        else if(!checkstring(argv[i], "C")) error("Syntax");
    }
    if(!run && CurrentLinePtr) error("Invalid in a program");
    f = getFstring(argv[0]);
    if(!run) {
        FileLoadProgram(f, 0);
        return;
    }
    sprintf(name, "\"%s\"", f);
    if(!CurrentLinePtr) executerun = 1;                             // (typed at the prompt: ended as RUN's program is)
    cmdline = name;
    cmd_run();
}

/* and its SAVE file$: the program's file copied to this one, which at the prompt is then the program's. (A running
   program goes on as it was: its file stays the one it was run from.) */
void PicoSave(void) {
    char to[STRINGSIZE + 4], *buf, *from = ProgName();
    int fnbr;
    unsigned int nbr, size;
    strcpy(to, getFstring(cmdline));
    if(*to == 0) error("Syntax");
    if(strchr(&to[strlen(to) > 4 ? strlen(to) - 4 : 0], '.') == NULL) strcat(to, ".BAS");   // (as FileLoadProgram)
    if(from == NULL) error("Nothing to save");
    fnbr = FindFreeFileNbr();
    if(!BasicFileOpen(from, fnbr, FA_READ)) return;
    size = f_size(FileTable[fnbr].fptr);
    if((buf = GetMemoryNull(size + 1)) == NULL) {                   // (read whole: the two may be the same file)
        FileClose(fnbr);
        error("Not enough memory");
    }
    FSerror = f_read(FileTable[fnbr].fptr, buf, size, &nbr);
    FileClose(fnbr);
    if(nbr == size && BasicFileOpen(to, fnbr, FA_WRITE | FA_CREATE_ALWAYS)) {
        FSerror = f_write(FileTable[fnbr].fptr, buf, size, &nbr);
        FileClose(fnbr);
    }
    FreeMemorySafe((void *)&buf);
    if(nbr != size) error("File write error");
    if(!CurrentLinePtr) FileLoadProgram(to, 0);
}


/* BLIT MEMORY332 address, x, y [, blank], the PicoMite's (its graphics/Blit.c, docompressed332): a picture of 8-bit pixels
   for MODE 5. Its width and height, two bytes each, then runs of a count (1 to 255) and a pixel, which go on from row to
   row. A pixel of blank (0 to 255) is left alone, and what is outside the page is not drawn. */
void PicoBlit332(char *p) {
    int blank = -1, w, h, x, y;
    getargs(&p, 7, ",");
    if(argc < 5) error("Syntax");
    if(!DisplayMerged || VideoColour != 8) error("Only available with an RGB332 display");
    const uint8_t *s = (const uint8_t *)GetPeekAddr(argv[0]);
    x = (int)getinteger(argv[2]);
    y = (int)getinteger(argv[4]);
    if(argc == 7) blank = getint(argv[6], 0, 255);
    w = ((const uint16_t *)s)[0] & 0x7FFF;
    h = ((const uint16_t *)s)[1] & 0x7FFF;
    int maxW = PageTable[WritePage].xmax, maxH = PageTable[WritePage].ymax;
    if(w > maxW || h > maxH) error("Invalid dimensions, w=%, h=%", w, h);
    uint8_t *page = PageTable[WritePage].address;
    s += 4;
    for(int left = w * h, col = 0, row = 0; left > 0; s += 2) {
        int n = s[0];                                               // (a count of 0 is none)
        if(n > left) n = left;
        left -= n;
        if(n == 0 && s[1] == 0) break;                              // (the end of what was filled in: not a picture)
        while(n > 0) {
            int k = w - col < n ? w - col : n, a = x + col, b = a + k;
            if(a < 0) a = 0;
            if(b > maxW) b = maxW;
            if(s[1] != blank && y + row >= 0 && y + row < maxH && b > a) memset(page + (y + row) * maxW + a, s[1], b - a);
            n -= k;
            col += k;
            if(col == w) { col = 0; row++; }
        }
    }
}
