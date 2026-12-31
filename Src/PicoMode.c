/***********************************************************************************************************************
OPTION PICOMITE: the PicoMite's MODE and RESOLUTION on the CMM2 (22 Oct 2026, docs/PicoMite_CMM2_Mode_Map.md)

OPTION PICOMITE VGA | HDMI [, resolution] says which PicoMite a program was written for (its MODE numbers mean other
displays on the two), and at which of its resolutions (OPTION RESOLUTION there, which sets it here too). With none
given it is the one OPTION DEFAULT MODE's monitor timing is (PicoResFromMode), so that the prompt, EDIT, FM and the
programs keep one timing (26 Oct 2026). OPTION PICOMITE NONE, the default, leaves MODE the CMM2's.

Under it, MODE n (a number alone) is the PicoMite's mode n: its size, its colours and its framebuffers, as MODE
n,1 (MODE 1), n,4 (2 and 3), n,16 (4) and n,8 (5). Each PicoMite resolution has one CMM2 timing (PicoBase), which all
its modes use, as on the PicoMite, where MODE never changes the monitor's timing: its smaller modes are made from it
as the CMM2 makes mode 7 from mode 8, the pixel clock divided by 2 or 4 and each row shown 2 or 4 times, so a pixel is
2x2 or 4x4 as there (Peter, 23 Oct, on the monitor). The display's pages are the PicoMite's size exactly, so MM.HRES,
MM.VRES, the clipping, the console and a program's PEEKs and POKEs are the PicoMite's. Where the timing is larger
(720x400 and 800x480 on 848x480) the LTDC shows them as a window at the top left, the rest of the
screen the background (black), where nothing can be drawn (decisions 3 and 4). MODE with a colour depth is still the
CMM2's MODE.

RUN starts a program in MODE 1 (decision 7). When it ends its mode stays at the prompt, its framebuffers closed and its
font, colours and tiles the mode's own, as the PicoMite's end does, until EDIT or FM, which use the CMM2's own display
(decision 8). MODE always clears the screen (decision 9). RESOLUTION (OPTION PICOMITE HDMI) changes the resolution
until the next restart, and sets MODE 1, as the PicoMite HDMI's does.
***********************************************************************************************************************/
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "PicoMode.h"

extern const int xres[], yres[];
extern void setmode(int mode, int colour, int bc, int force);

int PicoActive;
int PicoModeNow = 1;
int PicoResNow = -1;                                                // (-1: OPTION PICOMITE's)
static int PicoFontNow = 1;

/* OPTION PICOMITE in a program: for that program alone (Peter, 9 Nov 2026: "permanent when executed at the command
   prompt but temporary if executed in a program"). Its device (-1: none given, the saved option's) and resolution are
   kept here, not in Option, so that an OPTION that saves the options meanwhile cannot save them: they last through
   CHAIN and a RUN in the program, and go when it ends (END, an error, Ctrl-C: PicoTempEnd, at the prompt) */
static int PicoTempDev = -1, PicoTempRes;
static int PicoDev(void) { return PicoTempDev >= 0 ? PicoTempDev : Option.Picomite; }
static int PicoResOpt(void) { return PicoTempDev >= 0 ? PicoTempRes : Option.PicoRes; }

// the PicoMite's resolutions (OPTION RESOLUTION): the VGA builds have the first four
static const struct { short w, h; const char *name, *alias; } PicoRes[] = {
    {640, 480, "640x480", "640"}, {720, 400, "720x400", "720"}, {800, 600, "800x600", "800"}, {848, 480, "848x480", "848"},
    {800, 480, "800x480", NULL}, {1024, 600, "1024x600", NULL}, {1280, 720, "1280x720", "1280"},
    {1024, 768, "1024x768", "1024"},
    {640, 480, "640x480, 315000", NULL}};                           // (PICORES_75: 640x480 given the speed 315000)
#define PICORES_75 8
#define PICORES (int)(sizeof(PicoRes) / sizeof(PicoRes[0]))
// the CMM2 timing each resolution is shown on (Peter, 23 Oct): its own where the CMM2 has it, and 848x480 for 720x400
// and 800x480. 1024x600 is mode 18, which has the PicoMite's 1024x600 timing since 24 Oct (it was a window at the top
// of 1024x768 while mode 18 was a panel's timing, which monitors showed poorly)
static const unsigned char PicoBase[] = {8, 19, 1, 10, 10, 18, 11, 9, PICO75_MODE};   // (720x400 MODE 19's own since 14
                                                                    // Nov 2026, Peter: it was a window on 848x480)

/* The PicoMite builds OPTION PICOMITE can name: their MM.DEVICE$ (core/MM_Misc.c, fun_device: the RP2350's with its
   " RP2350A" or " RP2350B"), which a program may test to configure itself (Peter, 23 Oct 2026). Option.Picomite is the
   index (0: NONE). The name says only whether MODE is the VGA builds' or the HDMI builds'; nothing else is limited by
   it. OPTION PICOMITE VGA and HDMI are the builds nearest a CMM2: a USB keyboard and the RP2350's modes. */
static const char *const PicoNames[] = {NULL,
    "PicoMiteVGA", "PicoMiteVGA RP2350A", "PicoMiteVGA RP2350B",
    "PicoMiteVGAUSB", "PicoMiteVGAUSB RP2350A", "PicoMiteVGAUSB RP2350B",          // (the last VGA one: PICO_LASTVGA)
    "PicoMiteHDMI RP2350A", "PicoMiteHDMI RP2350B", "PicoMiteHDMIUSB RP2350A", "PicoMiteHDMIUSB RP2350B",
    "PicoMitePC3 RP2350A", "PicoMitePC3 RP2350B", "PicoMiteHDMIBTH RP2350A", "PicoMiteHDMIBTH RP2350B",
    "PicoMiteHDMIWEB RP2350A", "PicoMiteHDMIWEB RP2350B"};
#define PICONAMES (int)(sizeof(PicoNames) / sizeof(PicoNames[0]))
#define PICO_LASTVGA 6
#define PICO_DEFVGA 6                                               // OPTION PICOMITE VGA: PicoMiteVGAUSB RP2350B
#define PICO_DEFHDMI 10                                             // OPTION PICOMITE HDMI: PicoMiteHDMIUSB RP2350B

int PicoFlavour(void) {
    int d = PicoDev();                                              // (erased flash: 0xFF, NONE)
    if(d < 1 || d >= PICONAMES) return PICO_NONE;
    return d <= PICO_LASTVGA ? PICO_VGA : PICO_HDMI;
}

// MM.DEVICE$ under OPTION PICOMITE: the PicoMite's name it gives, NULL under NONE
const char *PicoDeviceName(void) {
    return PicoFlavour() == PICO_NONE ? NULL : PicoNames[PicoDev()];
}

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

// MM.INFO(MAX GP): under OPTION PICOMITE the PicoMite's highest GP, 47 on an RP2350B and 29 on the others; without it
// the highest GP with a pin here, 46 (GP40-46, the RP2350B's analogue inputs, are second names since 8.00.00b2: it
// was 37, Peter 18 Nov 2026)
int PicoMaxGP(void) {
    const char *n = PicoDeviceName();
    if(n == NULL) return 46;                                        // (no OPTION PICOMITE: the highest GP with a pin here)
    return strstr(n, "RP2350B") ? 47 : 29;
}

/* the PicoMite resolution OPTION DEFAULT MODE's monitor timing is, for OPTION PICOMITE with none given: 640x480 for a
   mode with no PicoMite resolution, and on VGA for one that is HDMI's only. (A user's report, 26 Oct 2026: with
   DEFAULT MODE 9 and the programs at 640x480 the monitor changed timing at every RUN and every EDIT.) */
static int PicoResFromMode(void) {
    static const unsigned char m[][2] = {{8, 0}, {19, 1}, {1, 2}, {10, 3}, {18, 5}, {11, 6}, {9, 7}};   // DEFAULT MODE, PicoRes[]
    int r = 0;
    for(int i = 0; i < (int)(sizeof(m) / sizeof(m[0])); i++) if(Option.mode == m[i][0]) r = m[i][1];
    if(PicoFlavour() == PICO_VGA && r > 3) r = 0;
    return r;
}

static int PicoResolution(void) {
    if(PicoResNow >= 0) return PicoResNow;
    return PicoResOpt() < PICORES ? PicoResOpt() : PicoResFromMode();   // (PICORES_AUTO, as erased flash)
}

// a resolution as the PicoMite's OPTION RESOLUTION and RESOLUTION take it, for this flavour
static int PicoResArg(char *p, int flavour) {
    for(int i = 0; i < (flavour == PICO_VGA ? 4 : PICORES); i++)
        if(checkstring(p, (char *)PicoRes[i].name) || (PicoRes[i].alias && checkstring(p, (char *)PicoRes[i].alias))) return i;
    error("Invalid resolution");
    return 0;
}

// a speed after 640x480 (OPTION RESOLUTION, RESOLUTION and OPTION PICOMITE): 252000, 315000 or 378000. The PicoMite's
// 640x480 is 60 Hz at 252000 and 378000 (its clock / 10 and / 15) and 75 Hz at 315000 (Peter, 14 Nov 2026): that is
// PICORES_75, on PICO75_MODE. Mode 8 was 75 Hz until 9 Nov, and the speed was only checked
static int PicoSpeedArg(int res, char *p) {
    int s;
    if(res != 0 && res != PICORES_75) error("Syntax");              // (the speed only for 640x480)
    s = getint(p, 252000, 378000);
    if(!(s == 252000 || s == 315000 || s == 378000)) error("Invalid speed");
    return s == 315000 ? PICORES_75 : 0;
}

/* argv is the word w and nothing more. A resolution after it with no comma was taken as the word alone, and so as
   640x480 (a user's report, 26 Oct 2026): it is said to want the comma. */
static int PicoWord(char *arg, const char *w) {
    char *p = checkstring(arg, (char *)w);
    if(p == NULL) return 0;
    skipspace(p);
    if(*p) {
        for(int i = 0; i < PICORES; i++)
            if(checkstring(p, (char *)PicoRes[i].name) || (PicoRes[i].alias && checkstring(p, (char *)PicoRes[i].alias)))
                error("A comma is needed before the resolution");
        error("Syntax");
    }
    return 1;
}

/* MODE n under OPTION PICOMITE: the PicoMite's mode n at the current resolution (its setmode() and ResetDisplay(),
   graphics/Draw.c), on that resolution's CMM2 timing, its pixels 1x1, 2x2 or 4x4 as there */
void PicoModeSet(int n) {
    int f = PicoFlavour(), res = PicoResolution(), w = PicoRes[res].w, h = PicoRes[res].h, depth, font, scale = 1;
    int quad = res >= 5 && res <= 7, mode = PicoBase[res];          // 1024x600, 1280x720, 1024x768: HDMI's 4x4 modes
    if(f == PICO_NONE) error("Needs OPTION PICOMITE");
    if(n < 1 || n > (f == PICO_VGA ? 3 : 5)) error("% is invalid (valid is 1 to %)", n, f == PICO_VGA ? 3 : 5);
    switch(n) {
        case 1:                                                     // 1 bit and tiles; font 3 at HDMI's 1280x720 and 1024x768
            depth = 1;
            font = (res == 6 || res == 7) ? ((2 << 4) | 1) : 1;
            break;
        case 3:                                                     // 16 colours, the full resolution (half at the 4x4 ones)
            depth = 4;
            font = 1;
            if(quad) scale = 2;
            break;
        case 4:                                                     // RGB555, HDMI's 640x480 and 720x400 only
            if(res > 1 && res != PICORES_75) error("Mode not available in this resolution");
            depth = 16;
            font = (6 << 4) | 1;
            scale = 2;
            break;
        default:                                                    // 2: 16 colours, 5: 256; half the resolution (a quarter
            depth = n == 2 ? 4 : 8;                                 // at the 4x4 ones)
            font = (6 << 4) | 1;
            scale = quad ? 4 : 2;
            break;
    }
    w /= scale;
    h /= scale;
    if(depth == 4 && !Rgb121SizeFits(w, h, scale)) error("Mode not available in this resolution");
    FrameInterrupt = NULL;                                          // (as MODE without one)
    ModeReqW = w;                                                   // the display the PicoMite's size, its pixels 'scale'
    ModeReqH = h;                                                   // square: setmode takes these
    ModeReqHs = ModeReqVs = scale;
    ModeReqFont = font;
    setmode(mode, depth, 0, 1);                                     // (forced: the PicoMite's MODE always clears)
    PicoModeNow = n;
    PicoFontNow = font;
}

/* the end of a program (or an error) with a PicoMite mode on the display: the mode stays, as the PicoMite's do_end
   (setmode(mode, false)) leaves it, with its framebuffers closed, the drawing back on N at its full height (POKE DISPLAY
   VRES), the colours white on black, the mode's font and, in MODE 1, the tiles in the default colours */
void PicoModeEnd(void) {
    Rgb121CloseAll();
    WritePage = ReadPage = 0;
    for(int i = 0; i <= LastPage; i++) if(PageTable[i].address) PageTable[i].ymax = ModeYres(VideoMode);
    gui_fcolour = PromptFC = Option.DefaultFC;                     // (OPTION DEFAULT COLOURS', white on black unless set)
    gui_bcolour = PromptBC = Option.DefaultBC;
    SetFont(PicoFontNow);
    Option.DefaultFont = gui_font;
    if(VideoColour == 1) MonoTilesReset();
}

/* OPTION PICOMITE VGA | HDMI | NONE [, resolution]: saved at the prompt; in a program, for that program (PicoTempDev);
   no resolution: OPTION DEFAULT MODE's */
void PicoOption(char *tp) {
    int d = -1, res = PICORES_AUTO;
    char *p;
    getargs(&tp, 5, ",");                                           // (a speed after 640x480 too, as OPTION LIST gives it)
    if(argc < 1) error("Syntax");
    if(PicoWord(argv[0], "NONE")) d = 0;
    else if(PicoWord(argv[0], "VGA")) d = PICO_DEFVGA;
    else if(PicoWord(argv[0], "HDMI")) d = PICO_DEFHDMI;
    else if(*argv[0] == '"') {                                      // a name as a string
        char *s = getCstring(argv[0]);
        for(int i = 1; i < PICONAMES; i++) if(strcasecmp(s, PicoNames[i]) == 0) d = i;
    } else {                                                        // or as words: the longest first (PicoMiteVGA RP2350A
        for(int i = PICONAMES - 1; i >= 1 && d < 0; i--)            // before PicoMiteVGA), the whole argument
            if((p = checkstring(argv[0], (char *)PicoNames[i])) != NULL) {
                skipspace(p);
                if(*p == 0) d = i;
            }
    }
    if(d < 0) error("Invalid device");
    if(argc == 3 || argc == 5) {
        if(d == 0) error("Syntax");
        res = PicoResArg(argv[2], d <= PICO_LASTVGA ? PICO_VGA : PICO_HDMI);
        if(argc == 5) res = PicoSpeedArg(res, argv[4]);
    } else if(argc != 1) error("Syntax");
    if(CurrentLinePtr) {                                            // in a program: for it alone, not saved, and at once
        int f = PicoFlavour(), r = PicoResolution();
        PicoTempDev = d;
        PicoTempRes = res;
        PicoResNow = -1;
        if(PicoFlavour() != f || PicoResolution() != r) {           // (as it is already: the display left alone)
            if(d) PicoModeSet(1);                                   // the PicoMite's MODE 1, which RUN gives a program under it
            else DefaultModeSet(0, Option.mode == 12);              // NONE: the CMM2's own, as RUN sets it
        }
        return;
    }
    Option.Picomite = d;
    Option.PicoRes = res;
    PicoResNow = -1;
    SaveOptions(1);
}

// the prompt, after a program (main.c): its OPTION PICOMITE goes with it, and the saved one is in force again
void PicoTempEnd(void) {
    if(PicoTempDev < 0) return;
    PicoTempDev = -1;
    PicoResNow = -1;                                                // (a RESOLUTION it gave was under its option)
}

/* OPTION RESOLUTION res [, speed]: the PicoMite's (VGA and HDMI versions), OPTION PICOMITE's resolution, saved; at the
   prompt only. The PicoMite restarts; nothing needs to here. */
void PicoOptionResolution(char *tp) {
    int f = PicoFlavour(), res;
    if(CurrentLinePtr) error("Invalid in a program");
    if(f == PICO_NONE) error("Needs OPTION PICOMITE");
    getargs(&tp, 3, ",");
    if(argc != 1 && argc != 3) error("Syntax");
    res = PicoResArg(argv[0], f);
    if(argc == 3) res = PicoSpeedArg(res, argv[2]);
    Option.PicoRes = res;
    PicoResNow = -1;
    SaveOptions(1);
}

// OPTION LIST: the option as it is entered (its resolution only when one was given)
void PicoOptionList(void) {
    if(Option.Picomite < 1 || Option.Picomite >= PICONAMES) return;   // (the saved option, not a program's)
    MMPrintString("OPTION PICOMITE ");
    MMPrintString((char *)PicoNames[Option.Picomite]);
    if(Option.PicoRes < PICORES) {
        MMPrintString(", ");
        MMPrintString((char *)PicoRes[Option.PicoRes].name);
    }
    MMPrintString("\r\n");
}

// OPTION LIST's CURRENT lines: the resolution OPTION PICOMITE's modes use and where it comes from, and the PicoMite mode
// on the display, if one is
void PicoCurrentList(void) {
    char b[64];
    int res = PicoResolution();
    if(PicoFlavour() == PICO_NONE) return;
    if(PicoResNow >= 0) sprintf(b, "%s (RESOLUTION)", PicoRes[res].name);
    else if(Option.PicoRes < PICORES) sprintf(b, "%s", PicoRes[res].name);
    else sprintf(b, "%s (from DEFAULT MODE %d)", PicoRes[res].name, Option.mode);
    PO2Str("PICOMITE resolution", b, 3);
    if(PicoActive) {
        sprintf(b, "%d, %dx%d", PicoModeNow, HRes, VRes);
        PO2Str("PICOMITE MODE", b, 3);
    }
}

/* The PicoMite's colours are 24-bit numbers: RGB(RED) is &HFF0000, and PIXEL(x, y) = RGB(RED) is true where red was
   drawn. The CMM2's have a transparency in the four bits above, which only its 12 and 32-bit depths use, so with the
   option RGB(), MM.INFO(FCOLOUR) and MM.INFO(BCOLOUR) leave them out at every other depth. */
int PicoColour(int c) {
    return (PicoFlavour() != PICO_NONE && VideoColour != 12 && VideoColour != 32) ? c & 0xFFFFFF : c;
}

/* A pixel's colour in MODES 4 and 5 as the PicoMite's PIXEL(), SAVE IMAGE and SAVE PNG give it. Its HDMI resolutions
   of 640x480 and 720x400 are RGB555, five bits of each colour at the top of its byte (red F80000, white F8F8F8); at the
   others MODE 5's byte is RGB332 and is given as that (white E0E0C0). MODES 1 to 3 give the full colour. */
uint32_t PicoShown(uint32_t c) {
    if(!PicoActive || PicoModeNow < 4) return c;
    int res = PicoResolution();
    return c & (res <= 1 || res == PICORES_75 ? 0xF8F8F8 : 0xE0E0C0);
}

// the PicoMite's CMM1map: MAP MAXIMITE's 16 colours, and what OPTION LEGACY ON makes of the colours 0 to 15
const int PicoCMM1[16] = {0x000000, 0x0000FF, 0x00FF00, 0x00FFFF, 0xFF0000, 0xFF00FF, 0xFFFF00, 0xFFFFFF,
                          0x004000, 0x0040FF, 0x008000, 0x0080FF, 0xFF4000, 0xFF40FF, 0xFF8000, 0xFF80FF};

/* RESOLUTION res [, speed]: the PicoMite HDMI's (graphics/Draw.c, cmd_resolution), here the resolution OPTION PICOMITE's
   modes map from until the next restart; then MODE 1. Its VGA builds have none. The speed (640x480's 252000, 315000 or
   378000) is checked and has nothing to change here. */
void cmd_resolution(void) {
    int res;
    if(PicoFlavour() != PICO_HDMI) error("Needs OPTION PICOMITE HDMI");
    getargs(&cmdline, 3, ",");
    if(argc != 1 && argc != 3) error("Syntax");
    res = PicoResArg(argv[0], PICO_HDMI);
    if(argc == 3) res = PicoSpeedArg(res, argv[2]);
    PicoResNow = res;
    PicoModeSet(1);
}
