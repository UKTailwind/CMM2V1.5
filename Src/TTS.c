/***************************************************************************
CMM2 MMBasic

TTS.c

PLAY TTS (Peter, 26 Dec 2026: "port the code to the cmm2 ... check for the existence of the new app and use the new syntax
and code if found and SAM if not"): speech from text, said while the BASIC program goes on, in five languages. It is the
PicoMite's PLAY TTS (its misc/TTS.c). SVOX PicoTTS is the module A:/tts/tts.mod (apps/tts), loaded by the first PLAY TTS and
kept until PLAY TTS CLOSE or the heap goes (RUN, NEW, CHAIN). With no such file on the card PLAY TTS is SAM's, as it always was
(cmd_tts, Audio.c), and so is PLAY TTS PHONETIC with the file there: PicoTTS has no such thing.

    PLAY TTS text$ [, interrupt]            a text said: the command returns at once, and texts given while one is being said
    PLAY TTS text%() [, interrupt]          wait their turn (text%(): a LONGSTRING). The interrupt when it has been said
    PLAY TTS FILE file$ [, interrupt]       a text file read out
    PLAY TTS VOICE voice$ [, speed [, pitch]]   for the texts that follow: gb (at first), us, de, fr, es or it, "" for the
                                            voice there is; speed (20 to 500) and pitch (50 to 200) in per cent, 100 if not
                                            given
    PLAY TTS CLOSE                          it stops, and its memory is given back

PLAY STOP, PAUSE, RESUME and VOLUME are as for PLAY WAV (so PLAY STOP calls no interrupt), and MM.INFO(SOUND) is "TTS" while
any of it is to be heard, as SAM's is.

The module is in the heap's executable window, as USER's is, its 3 MB in the heap, and its functions are called on a stack of
its own (LoaderModFnIn): TTSCheck comes from the routine checks, which run in a thread, in SQL's module while it works, or in a
loadable program's poll (one that runs PLAY TTS by basic_cmd). The sound is a loadable program's stream (LoaderSound, Loader.c)
that the module's fill makes: 16 bits at 44.1 kHz through the DACs' DMA, HDMI and Bluetooth.

In bank 2 with the network (.net, STM32H743II_FLASH.ld): statements and the full routine checks run this, never while the flash
is written. The refill in PendSV (ttsfill) is no different from Loader.c's own, which is in bank 2 too.

Copyright 2026 Peter Mather. (The firmware's licence: see the other files.)
***************************************************************************/
#include <string.h>
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "Loader.h"
#include "ttsmod.h"

#define TTS_MODULE "A:/tts/tts.mod"
#define TTS_FOLDER "A:/tts/"

extern int ExistsFile(char *p);                                     // (Src/net/WebMite_cmm2.c)
extern int64_t *sqllong(char *p);                                   // a LONGSTRING named by p, or NULL (SQL.c)

volatile char TTSOn;                                                // the module is there (main.c's routinechecks reads it)
static const ttsmod *tts;                                           // and its table
static bool within;                                                 // in TTSCheck: its files' reads come back to it
static uint32_t checked;                                            // when TTSCheck was last here (us, the low half)

#define CALL(T, f) ((T)LoaderModFnIn(LOADER_MOD_TTS, (const void *)(f)))   // (its arguments are plain values)
#define SPEAKING (CurrentlyPlaying == P_SPEECH || CurrentlyPlaying == P_PAUSE_SPEECH)

// p after the word w, or NULL; NULL too where it is a variable's or a function's name (VOICE$, FILE%())
static char *ttsword(char *p, const char *w) {
    p = checkstring(p, (char *)w);
    return p && (*p == '$' || *p == '%' || *p == '(' || *p == '+') ? NULL : p;
}

// the stream's next frames, in PendSV: silence while it is paused, and in the two buffers made before it starts
static void ttsfill(int16_t *buf, uint32_t frames) {
    if(CurrentlyPlaying == P_SPEECH) tts->fill(buf, frames);
    else memset(buf, 0, frames * 4);
}

static void ttsneed(void) {
    const ttsmod *t;
    if(tts) return;
    t = LoaderModuleLoad(LOADER_MOD_TTS, TTS_MODULE, 0, NULL);
    if(t->head.version != TTSMOD_VERSION) {
        LoaderModuleDrop(LOADER_MOD_TTS);
        error("$ is not for this firmware", TTS_MODULE);
    }
    tts = t;
    within = false;                                                 // (an error that jumped out of a step before)
    TTSOn = 1;
    CALL(void (*)(const char *), t->open)(TTS_FOLDER);
}

// PLAY TTS, tp being what follows: 0 if it is for SAM
int TTSSpeech(char *tp) {
    char *p;
    const char *m, *text;
    int64_t *a;
    int n, rate;
    uint32_t id = 0;
    if(ttsword(tp, "PHONETIC")) return 0;
    if(tts == NULL && !ExistsFile(TTS_MODULE)) {
        if(ttsword(tp, "CLOSE")) return 1;
        if(ttsword(tp, "VOICE") || ttsword(tp, "FILE")) error("This needs $", TTS_MODULE);
        return 0;
    }
    if(ttsword(tp, "CLOSE")) {
        TTSDrop();
        return 1;
    }
    if((p = ttsword(tp, "VOICE"))) {
        getargs(&p, 5, ",");
        if(!(argc & 1)) error("Argument count");
        text = *argv[0] ? getCstring(argv[0]) : "";
        n = argc >= 3 && *argv[2] ? getint(argv[2], 20, 500) : 100;
        rate = argc == 5 ? getint(argv[4], 50, 200) : 100;
        ttsneed();
        m = CALL(const char *(*)(const char *, int, int), tts->voice)(*text ? text : NULL, n, rate);
    } else {
        if((p = ttsword(tp, "FILE"))) tp = p;
        getargs(&tp, 11, ",");                                      // (as many as SAM's, to say what is wrong with them)
        if(argc > 3) error("Too many arguments: PLAY TTS VOICE sets the speed and pitch");
        if(!(argc & 1)) error("Argument count");
        if(CurrentlyPlaying != P_NOTHING && !SPEAKING) error("Sound output in use");
        if(argc == 3) {
            if(!CurrentLinePtr) error("No program running");
            id = (uint32_t)GetIntAddress(argv[2]);
        }
        if(p) {
            text = getCstring(argv[0]);                             // (the module's services find it as OPEN does)
            n = -1;
        } else if((a = sqllong(argv[0]))) {
            text = (char *)(a + 1);
            n = (int)a[0];
        } else {
            text = getstring(argv[0]);
            n = (unsigned char)*text++;
        }
        ttsneed();
        m = CALL(const char *(*)(const char *, int, uint32_t), tts->say)(text, n, id);
        if(m == NULL && !SPEAKING) {
            WAVInterrupt = NULL;                                    // (a finished sound's handler must not fire for this)
            WAVcomplete = 0;
            rate = LoaderSound(ttsfill, P_SPEECH);
            if(rate < 0) {
                tts->sh->cancel = 1;
                error("Not enough memory");
            }
            CALL(void (*)(int), tts->start)(rate);
        }
    }
    if(m) error("$", (char *)m);
    checked = (uint32_t)MicrosNow();                                // (this statement's own time is not made up for)
    return 1;
}

// from the routine checks while the module is there: more of the speech made if the module's time for that has come, and a
// text's end told. One step, a ms or two. A BASIC program's checks are a ms apart; where they are more than two (SAVE IMAGE's,
// one a row) the steps that were due in the rest of it are made up for, for 5 ms at most
void TTSCheck(void) {
    uint32_t t0 = (uint32_t)MicrosNow(), gap = t0 - checked;
    int r;
    checked = t0;
    gap = gap > 2000 ? gap - 2000 : 0;
    if(within || !SPEAKING || t0 - tts->sh->at < tts->sh->wait) return;
    within = true;
    do {
        gap = gap > tts->sh->wait ? gap - tts->sh->wait : 0;
        r = CALL(int (*)(int), tts->step)(!(WAVInterrupt != NULL && WAVcomplete));   // (an interrupt still to be taken: no other yet)
    } while(r == 0 && gap && (uint32_t)MicrosNow() - t0 < 5000);
    checked = (uint32_t)MicrosNow();
    within = false;
    if(r == 0) return;
    if(r == TTSMOD_QUIET) CloseAudio(0);
    WAVInterrupt = (char *)tts->sh->ended;
    WAVcomplete = true;
    if(WAVInterrupt != NULL) IntSignal();
}

// CloseAudio's, the sound having gone off: what was left to say is given up
void TTSStopped(void) {
    if(tts) tts->sh->cancel = 1;
}

// the module gone (PLAY TTS CLOSE, and first of all in LoaderModuleForget: the heap is going)
void TTSDrop(void) {
    if(tts == NULL) return;
    if(SPEAKING) CloseAudio(1);
    TTSOn = 0;
    tts = NULL;
    LoaderModuleDrop(LOADER_MOD_TTS);
}
