/***************************************************************************
CMM2 MMBasic

Lpt.c

OPEN "LPT1:" (Peter, 28 Dec 2026): a printer that a program writes to as it does to a file. Whatever takes a file number
prints on it: PRINT #n, and each listing that has one (LIST PINS #n, OPTION LIST #n, FILES #n ...).

    OPEN "LPT1:[options]" FOR OUTPUT AS #n      options: words for printer.app, such as -ds for both sides of the paper
    CLOSE #n                                    printed now, or an error if it could not be

What is written goes to a text file on the card, LPT_SPOOL, and CLOSE runs printer.app (apps/printer: it knows the printers
and has the printer's address) on it, as CC runs the C compiler: the BASIC program waits until the printer has it all. Nothing
is printed without CLOSE: a program that ends or stops with LPT1: open leaves the text in the file, and so does a CLOSE that
fails. The next OPEN starts the file again.

In bank 2 with the network (.net, STM32H743II_FLASH.ld): only statements run this, never while the flash is written.

Copyright 2026 Peter Mather. (The firmware's licence: see the other files.)
***************************************************************************/
#include <string.h>
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "ff.h"
#include "Loader.h"
#include "Lpt.h"

#define LPT_APP   "A:/printer/printer.app"
#define LPT_SPOOL "A:/printer/printout.txt"

extern int ExistsFile(char *p);                                     // (Src/net/WebMite_cmm2.c)

int LptFnbr;                                                        // LPT1:'s file number, or 0: ForceFileClose clears it
static char lptoptions[128];                                        // OPEN's words for printer.app
static char __attribute__((section(".d2bss"))) lptlisted[61];       // the name of what LIST ALL listed on it first, or ""
static int __attribute__((section(".d2bss"))) lptcol, lptmore, lptextra;    // LptPut's: the column, and the bytes still to come, and in all
                                                                    // after the first, of a UTF-8 character

// OPEN "LPT1:..." FOR OUTPUT AS #n: name the string, ffnbr the last argument
void LptOpen(char *name, char *mode, char *ffnbr) {
    int fnbr;
    ThreadMainOnly();                                               // (as RUN of a loadable program, which CLOSE does)
    if(!str_equal(mode, "OUTPUT")) error("LPT1: is for OUTPUT");
    if(LptFnbr) error("LPT1: is already open");
    name += 5;
    if(strlen(name) >= sizeof(lptoptions)) error("Too many options");
    if(!InitSDCard()) return;
    if(ExistsFile(LPT_APP) != 1) error("Cannot find $", LPT_APP);   // (now, not after the program has written it all)
    if(*ffnbr == '#') ffnbr++;
    fnbr = getint(ffnbr, 1, MAXOPENFILES);
    if(!BasicFileOpen(LPT_SPOOL, fnbr, FA_WRITE | FA_CREATE_ALWAYS)) return;
    strcpy(lptoptions, name);
    lptlisted[0] = 0;
    lptcol = lptmore = 0;
    LptFnbr = fnbr;
}

// What is written to LPT1:'s file number (FilePutStr and FilePutChar). A tab, as PRINT's comma is, goes in as the spaces that
// the screen shows for it, up to OPTION TAB's next column: printer.app takes a tab to the next fourth column, whatever the
// option is (a user's report, 1 Jan 2027). A UTF-8 character is one column, as it is on the paper, once it is whole: until then
// its bytes are counted, as Latin-1 letters can begin like one (CHR$(233) and CHR$(160))
void LptPut(char *s, int n) {
    int i, k = 0;                                                   // (s[k] on is still to be written)
    for(i = 0; i < n; i++) {
        unsigned char c = s[i];
        if(c == '\t') {
            int t = Option.Tab - lptcol % Option.Tab;
            if(i > k) FilePutData(s + k, LptFnbr, i - k);
            FilePutData("          ", LptFnbr, t);                  // (OPTION TAB's most, 10)
            lptcol += t;
            lptmore = 0;
            k = i + 1;
        } else if(lptmore && (c & 0xC0) == 0x80) {
            lptcol++;
            if(--lptmore == 0) lptcol -= lptextra;
        } else {
            lptmore = lptextra = c < 0xC2 || c > 0xF4 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
            if(c == '\r' || c == '\n' || c == '\f') lptcol = 0;
            else if(c >= ' ' && c != 127) lptcol++;                 // (printer.app leaves out the other control characters)
        }
    }
    if(n > k) FilePutData(s + k, LptFnbr, n - k);
}

// the name in a path
static char *lptbase(char *path) {
    for(char *p = path; *p; p++) if(*p == '/' || *p == ':') path = p + 1;
    return path;
}

// LIST ALL #fnbr lists this file, or the program in memory from its file: on LPT1: the first one heads the pages (a user's
// report, 31 Dec 2026: they had the running program's name, or MMBasic at the prompt. The PicoMite's 91f6068)
void LptListed(int fnbr, char *path) {
    if(fnbr && fnbr == LptFnbr && !lptlisted[0]) snprintf(lptlisted, sizeof(lptlisted), "%s", lptbase(path));
}

// CLOSE of LPT1:'s file number. Its pages are headed with the name of what LIST ALL listed, or else the running program's
void LptClose(void) {
    int fnbr = LptFnbr;
    char args[STRINGSIZE + sizeof(lptoptions)], *title = lptlisted, *p;
    ThreadMainOnly();
    int empty = f_size(FileTable[fnbr].fptr) == 0;
    FileClose(fnbr);                                                // (LptFnbr is 0 now, an error or not)
    if(empty) return;
    if(!*title && CurrentLinePtr && (p = ProgName()) != NULL) title = lptbase(p);
    snprintf(args, sizeof(args), "-q -t \"%.60s\" %s \"" LPT_SPOOL "\"", *title ? title : "MMBasic", lptoptions);
    ScrewUpTimer = 0;                                               // (EXECUTE's second is not for this)
    if(LoaderApp(LPT_APP, args) && !MMAbort) error("Not printed. The text is in $", LPT_SPOOL);
}
