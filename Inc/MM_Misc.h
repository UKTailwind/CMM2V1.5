/***************************************************************************
CMM2 MMBasic
MM_Misc.h

Include file that contains the globals and defines for MM_Misc.c in MMBasic.
These are miscelaneous commands and functions that do not easily sit anywhere else.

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

------------------------------------------------------------------------------
  * In addition the software components from STMicroelectronics are provided
  * subject to the license as detailed below:
------------------------------------------------------------------------------
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2020 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under Ultimate Liberty license
  * SLA0044, the "License"; You may not use this file except in compliance with
  * the License. You may obtain a copy of the License at:
  *                             www.st.com/SLA0044
  *
*******************************************************************************/


#if !defined(INCLUDE_COMMAND_TABLE) && !defined(INCLUDE_TOKEN_TABLE)
    // General definitions used by other modules

    #ifndef MISC_HEADER
    #define MISC_HEADER

   	extern void MIPS16 OtherOptions(void);

    extern char *InterruptReturn;
    extern int check_interrupt(void);
    extern void CursorFollowMouse(void);
    extern char *GetIntAddress(char *p);
    extern long long int Getuptime(void);
    extern volatile uint64_t g_uptime;
    extern void MIPS16 CrunchData(char **p, int c);
    extern unsigned int GetPeekAddr(char *p);
    extern unsigned int GetPokeAddr(char *p);
    // struct for the interrupt configuration
    #define T_LOHI   1
    #define T_HILO   2
    #define T_BOTH   3
    struct s_inttbl {
            int pin;                                   // the pin on which the interrupt is set
            int last;					// the last value of the pin (ie, hi or low)
            char *intp;					// pointer to the interrupt routine
            int lohi;                                  // trigger condition (T_LOHI, T_HILO, etc).
    };
    struct s_nunstruct {
    	char x;
    	char y;
    	int ax; //classic left x
    	int ay; //classic left y
    	int az; //classic centre
    	int Z;  //classic right x
    	int C;  //classic right y
    	int L;  //classic left analog
    	int R;  //classic right analog
    	unsigned short x0; //classic buttons
    	unsigned short y0;
    	unsigned short z0;
    	unsigned short x1;
    	unsigned short y1;
    	unsigned short z1;
    	uint32_t type;
    	uint8_t calib[16];
    	uint8_t classic[6];
    };
    #define NBRINTERRUPTS	    10			// number of interrupts that can be set
    extern struct s_inttbl inttbl[NBRINTERRUPTS];
    extern void floatindexsort(MMFLOAT a[], long long index[],int n, int flags, int startpoint);
    extern int TickPeriod[NBRSETTICKS];
    extern volatile int TickTimer[NBRSETTICKS+1];
    extern char *TickInt[NBRSETTICKS+1];
	extern volatile unsigned char TickActive[NBRSETTICKS];

	extern unsigned int CurrentCpuSpeed;
	extern unsigned int PeripheralBusSpeed;
	extern char *OnKeyGOSUB;
	extern char EchoOption;
	extern char *FrameInterrupt;
	extern volatile int Framecomplete;
	extern char *nun1Interruptc;
	extern char *nun2Interruptc;
	extern char *nun3Interruptc;
	extern char *nun1Interruptz;
	extern char *nun2Interruptz;
	extern char *nun3Interruptz;
	extern volatile int nun1foundz,nun2foundz,nun3foundz;
	extern volatile int nun1foundc,nun2foundc,nun3foundc;
	extern char *mouse0Interruptc;
	extern char *mouse1Interruptc;
	extern char *mouse2Interruptc;
	extern char *mouse3Interruptc;
	extern char *mouse0Interruptz;
	extern char *mouse1Interruptz;
	extern char *mouse2Interruptz;
	extern char *mouse3Interruptz;
	extern char *mouse0Interruptu;
	extern char *mouse1Interruptu;
	extern char *mouse2Interruptu;
	extern char *mouse3Interruptu;
	extern volatile int mouse0foundz,mouse1foundz,mouse2foundz,mouse3foundz;
	extern volatile int mouse0foundc,mouse1foundc,mouse2foundc,mouse3foundc;
	extern volatile int mouse0leftup,mouse1leftup,mouse2leftup,mouse3leftup;

	extern char *KeyInterrupt;
	extern char *ADCInterrupt;
	extern volatile char *DACInterrupt;
	extern char *CountInterrupt;
	extern void mouse0close(void);
	extern void initMouse0(int sensitivity);
	extern void mouse0start(int sensitivity);                       // the PS/2 mouse started (MiscSTM32.c)
	extern void mouse0release(void);                                // what a program leaves: OPTION MOUSE 0's runs on (mouse.c)
	extern int MouseOptionStart(void);                              // OPTION MOUSE 0's started if not yet, quietly (UiMouse.c)
	extern int CMM1;
	extern int sendCRLF;
	extern int CRLFDefault(void);                                   // OPTION CRLF's default: CRLF, CR under OPTION PICOMITE
	extern int BootCount;                                           // MM.INFO(BOOT COUNT): this start's number (main.c)
	// the clock (Clock.c): UTC inside, local time through OPTION TIMEZONE and its daylight saving rule
	#include <time.h>
	#define ZONE_NONE 0x7FFFFFFF
	extern int ZoneSession;                                         // a WEB NTP offset's seconds from UTC, until a restart; ZONE_NONE: OPTION TIMEZONE's
	#define ZoneInUse() (ZoneSession != ZONE_NONE || (Option.TimeZone != TIMEZONE_OFF && (Option.TimeZone || Option.DST[0] || Option.DST[1])))
	extern void RtcRead(struct tm *t);                              // the H743's RTC as it stands, UTC (I2C.c)
	extern void ZoneLocal(struct tm *t);                            // a UTC date and time as the local one
	extern int ZoneOffset(long long utc);                           // the seconds to add to UTC for the local time then
	extern long long ZoneToUTC(long long local);                    // a local time (seconds, as if UTC) as UTC
	extern MMFLOAT ZoneHours(void);                                 // MM.INFO(TIMEZONE)
	extern long long ClockUTC(void);                                // the clock: seconds since 1970, UTC
	extern void ClockSetUTC(long long utc, int state);              // both clocks set; state 1 it now holds UTC, 0 a local time, -1 as it was
	extern void ClockSetLocal(int y, int mo, int d, int h, int mi, int s, int us);   // set to a local date and time (TIME$ =, DATE$ =)
	extern long long ClockMicros(void);                             // the clock: microseconds since 1970, UTC
	extern void ClockSetMicros(long long us, int state);            // both clocks set, to the fraction of the second
	extern void ClockMove(long long secs, int state);               // the clock moved by whole seconds, its fraction kept
	extern void ClockNTP(long long us);                             // WEB NTP's time into the clock
	extern void ClockCheck(void);                                   // the H743's RTC against the DS3231 (RUN, the prompt)
	extern void ClockService(void);                                 // the DS3231's part of the routine checks
	extern int RtcSubTicks;                                         // how far into its second RtcRead found the RTC, in 4096ths
	extern void DS3231GetTime(void);                                // the counters from the DS3231, as local time (OPTION DS3231 ON)
	extern void ClockGPS(long long utc, int ms, unsigned int age);  // a GPS fix's time into the clock, with a zone set
	extern void ClockBootNTP(void);                                 // NTP at the start-up, with a zone set
	extern int ClockOption(char *cmdline);                          // OPTION TIMEZONE
	extern void ClockOptionList(void);
	extern void ClockOptionText(char *tz);                          // the option as typed, or OFF: MM.INFO(OPTION TIMEZONE)
	extern int ClockZone(char *tz, int size);                       // the loader's clock_zone
	extern int copy_clock(void);                                    // the DS3231's whole seconds in: 1 copied, 0 not (no sensible time), -1 no DS3231 answered
	extern int ClockStart(int lost);                                // the start-up's check of the clocks: 1 to ask for the time
	extern MMFLOAT optionangle;
	extern int optiony;
#endif
#endif
