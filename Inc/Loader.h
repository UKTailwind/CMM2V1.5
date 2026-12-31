/* Loadable programs: Src/Loader.c. RUN "name.app" runs one; docs/Loader_Plan.md has the design. */
#ifndef LOADER_HEADER
#define LOADER_HEADER
#include <stdint.h>
extern int LoaderRun(char *name);                   // RUN's hook: 1 if it ran a program (name NULL: RUN "name.app")
extern int LoaderApp(char *fname, char *args);      // a loadable program run by a command (Lpt.c): its exit code
extern void LoaderError(void *to);                  // error()'s, about to longjmp to the jmp_buf to: from inside a program
                                                    // it does not return (Loader.c)
extern uint64_t MicrosNow(void);                    // microseconds since start-up (TIM16 and uSecTimer, read in step)
extern void *LoaderAlloc(uint32_t size);            // a block of the heap for a program, or NULL; freed when it ends
extern void LoaderRelease(void *p);
extern void (*volatile LoaderFrameFn)(void);      // a program's frame hook (version 6): the LTDC's interrupt pends it
extern volatile int LoaderFramePend;
extern void LoaderDMA2D(void);                     // the DMA2D's interrupt: the program's copies
// a crash (a fault, in a program or the firmware), noted by CrashRestart (stm32h7xx_it.c) in RAM that the reset it makes
// keeps, for CrashStart as the board starts again
typedef struct {
    uint32_t magic;                                // CRASH_MAGIC: boots is good (and the rest, with RESTART_CRASH)
    uint32_t boots;                                // how many in a row came before the start-up had got to OPTION AUTORUN
    uint32_t pc, lr, cfsr, addr;                   // where it was, SCB->CFSR, and the address that was wrong (or 0xFFFFFFFF)
    uint32_t app, base, size;                      // 1 if a loadable program was running; where its code was; its file's
    char name[32];                                 // name (these three by ld_app, as it starts one)
} crash_t;
#define CRASH_MAGIC 0xC7A54ED1u
extern crash_t Crash;                              // (main.c)
extern volatile int CrashBootDone;                 // the start-up has got to OPTION AUTORUN (main.c)
extern int CrashStart(void);                       // the start after one: what it was, and OPTION AUTORUN off; 1: not run now
// modules (CMM2IMG_KIND_MODULE, 7.00.00RC6): beside the BASIC program, gone with the heap, one in each slot (15 Nov 2026).
// SQL's (SQL.c's SQLite): a G2 loads it in the applications' 8 MB (a program run there closes it first: an error from a
// BASIC program), a G1 in the heap. USER's (User.c): in the heap's executable window on either, its functions called on
// the main stack
#define LOADER_MOD_SQL  0
#define LOADER_MOD_USER 1
#define LOADER_MOD_NN   2                  // NN's (User.c's cmd_nn): A:/nn/nn.mod, a USER module in a slot of its own
#define LOADER_MOD_GIT  3                  // GIT's (User.c's cmd_git): A:/git/git.mod, the same (docs/Git_Plan.md)
#define LOADER_MOD_TTS  4                  // PLAY TTS's (TTS.c): A:/tts/tts.mod, placed as USER's, called on its own stack
#define LOADER_MOD_TTF  5                  // the TrueType fonts' (TTF.c): A:/ttf/ttf.mod, as PLAY TTS's
#define LOADER_MODS     6
extern int LoaderModExec;                          // 1 while a module is in the heap: the heap executable (main.c)
extern const void *LoaderModule(char *fname, uint32_t heap);   // fname loaded as SQL's (or the one loaded): its table, or an error
extern const void *LoaderModuleHead(void);         // the table of SQL's module, or NULL
extern uint32_t LoaderModuleHeapSize(void);        // its own heap's bytes (heap 0 to LoaderModule on a G2: all there is)
extern void LoaderModuleForget(void);              // every module gone (HeapWipe): each one's forget() first
extern void *LoaderModFn(const void *fn);          // fn of SQL's module, to be called on its stack: cast to its type and call
extern void *LoaderModFnIn(int slot, const void *fn);   // and of slot's module, on that one's
extern const void *LoaderModuleLoad(int slot, char *fname, uint32_t heap, const void *basic);  // fname loaded in slot, its
                                                   // C library given heap bytes (0: the header's least, or 64 KB), basic
                                                   // its start block's (a USER module's): its table, or an error
extern const void *LoaderModuleTable(int slot);    // the table of slot's module, or NULL
extern void LoaderModuleDrop(int slot);            // slot's module gone: its forget() first
extern int LoaderSound(void (*fill)(int16_t *buf, uint32_t frames), int as);   // a sound made by fill, as a program's stream:
                                                   // as is its CurrentlyPlaying; the rate, or negative
// PLAY TTS by the speech module (TTS.c), which is there while TTSOn is set
extern volatile char TTSOn;
extern int TTSSpeech(char *tp);                    // PLAY TTS: 0 if it is for SAM (Audio.c's cmd_tts)
extern void TTSCheck(void);                        // the routine checks', while TTSOn is set
extern void TTSStopped(void);                      // CloseAudio's, of its sound
extern void TTSDrop(void);                         // the module gone
extern char *TTSDue(void);                         // the interrupt SUB of a text that has been said, still to be called, or NULL
extern void TTSTaken(void);                        // it is called now (check_interrupt's)
extern void TTSNoneDue(void);                      // and none of them is to be
#endif
