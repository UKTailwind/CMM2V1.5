/***************************************************************************
CMM2 MMBasic
Audio.h

Include file that contains the globals and defines for Audio.c in MMBasic.

Copyright 2011-2026 Geoff Graham, Peter Mather and Gerry Allardice.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holders nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

4. The name MMBasic be used when referring to the interpreter in any
   documentation and promotional material and the original copyright message
  be displayed  on the console at startup (additional copyright messages may
   be added).

5. All advertising materials mentioning features or use of this software must
   display the following acknowledgement: This product includes software
   developed by Geoff Graham and Peter Mather.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

**********************************************************************************/



/**********************************************************************************
 the C language function associated with commands, functions or operators should be
 declared here
**********************************************************************************/

#if !defined(INCLUDE_COMMAND_TABLE) && !defined(INCLUDE_TOKEN_TABLE)
// General definitions used by other modules

#ifndef AUDIO_HEADER
#define AUDIO_HEADER
/* The audio socket's left (its tip) is wired to the DACs' channel 2 (PA5) and its right to channel 1 (PA4) on every
   generation, the other way round from what the firmware took them to be from the first (Peter, 24 Nov 2026: PLAY
   TONE's left came out of the right speaker, against a PicoMite, on a G1 and a G3). Every left sample, and DAC 1, go
   to DAC_LEFT; a write that holds both channels takes DAC_CH1(left, right) for channel 1 and DAC_CH2 for channel 2. */
#define DAC_LEFT        DAC_CHANNEL_2
#define DAC_RIGHT       DAC_CHANNEL_1
#define DAC_CH1(l, r)   (r)
#define DAC_CH2(l, r)   (l)
#define DAC_LEFT_DHR    (DAC1->DHR12R2)                              // the values last written (a G3's HDMI takes them)
#define DAC_RIGHT_DHR   (DAC1->DHR12R1)
// P_SPEECH, P_PAUSE_SPEECH: PLAY TTS by its module (TTS.c), played as P_STREAM is; P_TTS is SAM's. Last, for the tests of >= P_STREAM
typedef enum { P_NOTHING, P_PAUSE_TONE, P_TONE, P_PAUSE_SOUND, P_SOUND, P_WAV, P_PAUSE_WAV, P_FLAC, P_MP3, P_MOD, P_PAUSE_MOD, P_PAUSE_FLAC, P_TTS, P_DAC, P_PAUSE_MP3, P_ARRAY, P_PAUSE_ARRAY, P_SAMPLE, P_PAUSE_SAMPLE, P_BBC, P_PAUSE_BBC, P_OPL, P_PAUSE_OPL, P_STREAM, P_SPEECH, P_PAUSE_SPEECH} e_CurrentlyPlaying;
extern void AudioCardWait(void);                                    // the card drivers', as they wait: a sound made from memory refilled
// P_STREAM: a loadable program's sound, made by it in PendSV (Loader.c) and played as MOD is; its music by the synth:
extern uint32_t OPLRate(void);                                      // the rate the audio timer gives for 44.1 kHz
extern int OPLStreamPlay(const void *midi, uint32_t size, int loop, const unsigned char *bank, uint32_t frames);
extern void OPLStreamMix(int16_t *buf, uint32_t frames);            // the music's next frames added to buf
extern void OPLStreamStop(void);
extern void OPLStreamVolume(int v);
extern void OPLStreamPause(int p);
extern void OPLStreamDivide(int n);                                // the output at 1/n of the chip's rate (1-4)
extern int OPLStreamPlaying(void);
// PLAY OPL, PLAY MIDI, PLAY NOTE and PLAY MIDIFILE (OPL.c, G2 only): the OPL3 synth, refilled as MOD is
extern int cmd_play_opl(char *cmdline);                             // 1 if cmdline was one of them
extern void OPLRefill(int buffer);                                  // buffer 1 or 2 (sbuff1/sbuff2) filled and counted
extern void OPLClose(void);
extern const char *OPLSoundName(void);                              // MM.INFO(SOUND): "OPL" or "MIDI"
extern const char *OPLTrack(void);                                  // MM.INFO(TRACK): the file playing, or NULL
extern volatile e_CurrentlyPlaying CurrentlyPlaying; 
extern volatile e_CurrentlyPlaying CurrentlyPlayinge;
extern int PWM_FREQ;
extern unsigned short noisetable[4096];             // (in D2 RAM: Audio.c)
extern char *sbuff1, *sbuff2;
extern unsigned char *stress; //numbers from 0 to 8
extern unsigned char *phonemeLength; //tab40160
extern unsigned char *phonemeindex;
extern volatile int playreadcomplete;
// AudioBBC.c: the BBC Micro sound engine of PLAY BBC SOUND and PLAY BBC ENVELOPE (the PicoMite's)
extern volatile int vol_target_left, vol_target_right;            // PLAY VOLUME: vol_left and vol_right ramp to these
extern volatile int sound_v_target_left[], sound_v_target_right[];  // PLAY SOUND's channel volumes ramp to these
extern void ramp_volume(void);
#define BBC_BUFFER_SIZE 4096                                        // 1024 frames, 23 ms at 44100 (the PicoMite's 2048 is 11.6 ms)
extern int fillBBCBuffer(char *buf, int bufsize);
extern int BBCSoundQueue(int chan, int amp, int pitch, int dur);
extern int BBCSoundFree(int chan);
extern void BBCEnvelope(const uint8_t *e);
extern void BBCSoundReset(void);
extern void BBCSoundRelease(void);
extern volatile uint64_t bcount[3];
extern unsigned char *phonemeIndexOutput; //tab47296
extern unsigned char *stressOutput; //tab47365
extern unsigned char *phonemeLengthOutput; //tab47416
extern unsigned char speed;
extern unsigned char pitch;
extern unsigned char mouth;
extern unsigned char throat;
extern unsigned char *pitches; // tab43008
extern unsigned char *frequency1;
extern unsigned char *frequency2;
extern unsigned char *frequency3;
extern void Audio_Interrupt(void);
extern unsigned char *amplitude1;
extern unsigned char *amplitude2;
extern unsigned char *amplitude3;
extern volatile int wav_filesize;                                    // head and tail of the ring buffer for com1
extern int trackplaying, trackstoplay;
extern const int mapping[101];

;
typedef struct sa_flist {
    char fn[FF_MAX_LFN];
} a_flist;
#define MAXALBUM 20                                                 // the tracks an album (alist) holds
extern int PlayAlbumTrack(int n);

extern unsigned char *sampledConsonantFlag; // tab44800
#endif
#endif
