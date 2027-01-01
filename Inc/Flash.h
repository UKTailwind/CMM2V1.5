/***************************************************************************
CMM2 MMBasic
Flash.h

Include file that contains the globals and defines for flash save/load in MMBasic.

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

*******************************************************************************/
#include "stdint.h"
#include "Configuration.h"
#define FLASH_BASE_ADDR      (uint32_t)(FLASH_BASE)
#define FLASH_END_ADDR       (uint32_t)(0x081E0000)


	/* Base address of the Flash sectors Bank 1 */
	#define ADDR_FLASH_SECTOR_0_BANK1     ((uint32_t)0x08000000) /* Base @ of Sector 0, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_1_BANK1     ((uint32_t)0x08020000) /* Base @ of Sector 1, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_2_BANK1     ((uint32_t)0x08040000) /* Base @ of Sector 2, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_3_BANK1     ((uint32_t)0x08060000) /* Base @ of Sector 3, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_4_BANK1     ((uint32_t)0x08080000) /* Base @ of Sector 4, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_5_BANK1     ((uint32_t)0x080A0000) /* Base @ of Sector 5, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_6_BANK1     ((uint32_t)0x080C0000) /* Base @ of Sector 6, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_7_BANK1     ((uint32_t)0x080E0000) /* Base @ of Sector 7, 128 Kbytes */
	/* Base address of the Flash sectors Bank 2 */
	#define ADDR_FLASH_SECTOR_0_BANK2     ((uint32_t)0x08100000) /* Base @ of Sector 0, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_1_BANK2     ((uint32_t)0x08120000) /* Base @ of Sector 1, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_2_BANK2     ((uint32_t)0x08140000) /* Base @ of Sector 2, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_3_BANK2     ((uint32_t)0x08160000) /* Base @ of Sector 3, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_4_BANK2     ((uint32_t)0x08180000) /* Base @ of Sector 4, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_5_BANK2     ((uint32_t)0x081A0000) /* Base @ of Sector 5, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_6_BANK2     ((uint32_t)0x081C0000) /* Base @ of Sector 6, 128 Kbytes */
	#define ADDR_FLASH_SECTOR_7_BANK2     ((uint32_t)0x081E0000) /* Base @ of Sector 7, 128 Kbytes */
	#define SAVED_VAR_RAM_ADDR     ((uint32_t)0x38800000)   /* Start of Saved Variables flash area */
   // #define PROGRAMSTARTCODE 0
 	//#define FLASH_PROGRAM_ADDR       ADDR_FLASH_SECTOR_0_BANK2   /* Start Basic Program flash area */
    #define PROGRAMSTARTCODE 2                                   /* OPTION FLASH 2-6 was bank 2 sectors 3-7; V8 has no
                                                                    OPTION FLASH and the program is in the SDRAM (Memory.h
                                                                    PROGRAM_RAM): kept for Option.ProgramStartCode's reset */
    #define FLASH_PROGRAM_ADDR       ADDR_FLASH_SECTOR_3_BANK2   /* Start Basic Program flash area (OPTION FLASH 2's) */
    #define FLASH_FIRMWARE_END       ADDR_FLASH_SECTOR_3_BANK2   /* the firmware: bank 1 and bank 2 sectors 0-1 (the linker
                                                                    script's .bank2; sector 0 19 Oct, sector 1 2 Nov 2026),
                                                                    and sector 2, the options and mmbrun (4 Nov 2026) */
	#define SAVED_VAR_RAM_SIZE 0x1000  // amount of flash reserved for saved variables
	#define SAVED_OPTIONS_SIZE 0x1000  // the options' part of sector 2: mmbrun follows (cmm2img.h CMM2XIP_FLASH)
	#define FLASH_SAVED_OPTION_ADDR  ADDR_FLASH_SECTOR_2_BANK2   /* Start of Saved Options flash area: bank 2's sector 2,
	                                                                right after the firmware, mmbrun after the options, all
	                                                                in the one .bin (Peter, 4 Nov 2026) */
	#define SAVED_OPTIONS_FLASH 4
/* Base address of the Flash sectors */

/**********************************************************************************
 the C language function associated with commands, functions or operators should be
 declared here
**********************************************************************************/
#if !defined(INCLUDE_COMMAND_TABLE) && !defined(INCLUDE_TOKEN_TABLE) && !defined(FLASH_INCLUDED)
#define FLASH_INCLUDED

    // IMPORTANT: Change the string constant in cmd_memory() if you change PROG_FLASH_SIZE
#define EDIT_BUFFER_SIZE 512*1024// ((unsigned int)(RAMEND - (unsigned int)RAMBASE - 1024))  // this is the maximum RAM that we can get
struct option_s {
    char Autorun;
    char Tab;
    char Invert;
    char Listcase;
// 4
    uint32_t  PIN;
    uint32_t  Baudrate;
    int DefaultFC, DefaultBC;      // the default colours
    short DISPLAY_WIDTH;
    short DISPLAY_HEIGHT;
// 24
    short RTC_Calibrate;
    volatile uint8_t USBPolling;
    uint8_t mode;
// 28
    char Height;
    char Width;
    char Console;
    char DefaultFont;
// 32
    char SerialPullup;
    char TabTen;                    // 10: OPTION TAB is 10, and Tab is 8 (TabStop, main.c). It was fulltime, which could be 1
    char USBKeyboard;
    int8_t colourmode;
// 36
    uint8_t showstatus;
    char colourmap;
    char SDspeed;
    uint8_t editfont;
// 40
    uint8_t F11Key[64];
    uint8_t F12Key[64];
// 88
    uint8_t rtcdrive;
    uint8_t noLED;
    uint8_t ConsolePort;
    int8_t Mouse;
    uint8_t Sensitivity;
    uint8_t RTCinstalled;
    uint8_t profile;
    uint8_t sleep;
    uint8_t CPUmode;
    int8_t ProgramStartCode;
// 100
	short RepeatStart;
	short RepeatRate;
	uint8_t path[128];
	uint16_t MaxCtrls;
	signed char offsets[OFFSET_MODES+1];         // (not MAX_MODES: the layout of the saved options stays as it was)
	uint8_t F15Key[64];                 // OPTION F15, F16, F19, F20: Shift-F3, Shift-F4, Shift-F7, Shift-F8 (Gerry's b14)
	uint8_t F16Key[64];
	uint8_t F19Key[64];
	uint8_t F20Key[64];
	uint8_t layout;                     // OPTION_LAYOUT; options saved before the keys above have erased flash there
	uint8_t libflash;                   // LIBRARY: 'L' when bank 2 sector 7 holds the flash library (erased flash: none)
	uint8_t libhash[4];                 // and the hash of the files LIBRARY LOAD made it from (0: from none)
	uint8_t mousespeed[4];              // OPTION MOUSE SENSITIVITY: a float, USB mice's divisor (erased flash: 0)
	uint8_t Compile;                    // OPTION COMPILE: RB_OFF, RB_ON or RB_SHADOW (Stream.h; erased flash, 0xFF: OFF)
	uint8_t Picomite;                   // OPTION PICOMITE: the PicoMite build named, 0 NONE (PicoMode.c; erased: NONE)
	uint8_t PicoRes;                    // and its resolution (PicoMode.c's table; erased: OPTION DEFAULT MODE's)
	uint8_t PrintScreenFormat;          // OPTION PRINTSCREEN FORMAT: 1 BMP, else PNG (Console.c; erased: PNG)
	uint8_t KeyLocks;                   // OPTION KEYBOARD's Caps Lock (bit 0) and Num Lock (bit 1) at a keyboard's
	                                    // connection (USBKeyboard.c; erased flash, 0xFF: both off, as always here)
	uint8_t F1Key[64];                  // OPTION F1 and F5 to F9 (the PicoMite's): the key's string at the prompt in
	uint8_t F5Key[64];                  // place of its own (main.c); layout 2, emptied in a record saved before it
	uint8_t F6Key[64];
	uint8_t F7Key[64];
	uint8_t F8Key[64];
	uint8_t F9Key[64];
	uint8_t VRes_reserved;              // OPTION SCREEN KEYBOARD n (the PicoMite's): the screen's % for the on-screen
	uint8_t Multi;                      // keyboard (OSK.c), 0 none; and its , M (the modifiers held by a finger); layout 3
	// layout 4 (V8, Wi-Fi: docs/Web_Plan.md): the PicoMite's WEB options, as its misc/FileIO.h has them; in a record
	// saved before it, erased flash, so LoadOptions empties them (Wi-Fi off)
	uint8_t SSID[64];                   // OPTION WIFI ssid$, password$ [, hostname$] [, ip$, mask$, gateway$] [, country$]
	uint8_t PASSWORD[64];               // (MAXKEYLEN each)
	char hostname[32];                  // (the PicoMite's is 28, though its OPTION WIFI takes 31 characters)
	char ipaddress[16];
	char mask[16];
	char gateway[16];
	uint8_t wifi_country_code;          // WiFi.c's table: 0 worldwide
	signed char Telnet;                 // OPTION TELNET CONSOLE: 0 OFF, 1 ON, -1 ONLY
	char disabletftp;                   // OPTION TFTP OFF: 1
	uint8_t NoHeartbeat;                // (the PicoMite's heartbeat on the radio's LED; the RM2 module has none)
	uint16_t TCP_PORT;                  // OPTION TCP SERVER PORT n [, response time]: 0 none
	uint16_t ServerResponceTime;
	uint16_t UDP_PORT;                  // OPTION UDP SERVER PORT n [, response time]: 0 none
	uint16_t UDPServerResponceTime;
	uint8_t Dvi;                        // OPTION DVI: 1 ON, a G3's MS7210 sends DVI (MS7210.c); anything else OFF: erased
	                                    // flash (0xFF, where a layout 4 record saved before it had end), or 0 from
	                                    // LoadOptions's clearing of a record before layout 4 (SSID to end)
	// layout 5 (V8, Bluetooth: docs/Bluetooth_Plan.md): the PicoMite PC3's, as its misc/FileIO.h has them; in a record
	// saved before it LoadOptions sets them: Bluetooth off, the WiFi as OPTION WIFI had it, no pairings
	uint8_t Radio;                      // OPTION RADIO: RADIO_WIFI_OFF (1) and RADIO_BT_OFF (2), the halves left off
	uint8_t audio_bluetooth;            // OPTION AUDIO BLUETOOTH [idle]: 0 off, else the idle time in seconds + 1
	uint8_t bt_tlv[2048];               // the Bluetooth pairings: BTstack's TLV store (Src/net/bt/picomite/BTKeyboard.c's
	                                    // two banks of 1 KB), saved with the options; 0xFF erased
	// layout 6 (27 Nov 2026): OPTION DEFAULT MODE's colour depth (Peter: MODE 9,16 at the prompt and for every
	// program, the web browser's); in a record saved before it LoadOptions sets 8
	uint8_t ModeDepth;                  // 8 or 16 (DefaultDepth(): anything else is 8)
	// layout 7 (6 Dec 2026): OPTION DEFAULT MODE's font (Peter: "add it to the OPTION DEFAULT MODE command as an extra
	// parameter", for a user's font 1 in MODE 16); in a record saved before it LoadOptions sets 0
	uint8_t ModeFont;                   // a built-in font's number, 1 to FONT_BUILTIN_NBR; anything else: the mode's own
	// layout 8 (8 Dec 2026): OPTION TIMEZONE (the PicoMite's, its 59ffa24): hours from UTC as quarters, 6:2 fixed point
	// (Nepal's 5.75 is 23), TIMEZONE_OFF for none, the default (Peter, 8 Dec 2026). The loader's clock_ntp sets the
	// clock by NTP in it (radio.app), and WEB NTP without an offset uses it
	int8_t TimeZone;
	// layout 9 (9 Dec 2026, the clock in UTC: Src/Clock.c): OPTION TIMEZONE's daylight saving rule, when it starts
	// and when it ends, 16 bits each, low byte first (Clock.c's DST_ bits: month, week, day, hour); 0: none. In a
	// record saved before it LoadOptions sets none
	uint8_t DST[4];
	uint8_t end;
// 128
};
#define AUTORUN_SLOT 0x10               // Option.Autorun: 0 OFF, 1 ON (program memory's), AUTORUN_SLOT + n flash slot n's
#define AUTORUN_NORESET 0x80            // (OPTION AUTORUN n, the PicoMite's), and AUTORUN_NORESET with NORESET (MM_Misc.c)
#define AutorunSlot() ((Option.Autorun & 0x70) == AUTORUN_SLOT ? Option.Autorun & 0x0F : 0)
#define OPTION_LAYOUT 9                 // Option.layout: 1 the record has the F15-F20 keys, 2 F1 and F5-F9 too, 3 SCREEN
                                        // KEYBOARD's, 4 the WEB options, 5 OPTION RADIO's and the pairings, 6 OPTION
                                        // DEFAULT MODE's depth, 7 its font, 8 OPTION TIMEZONE, 9 its daylight saving
                                        // rule (LoadOptions)
#define DefaultDepth() (Option.ModeDepth == 16 ? 16 : 8)   // the default mode's colour depth (OPTION DEFAULT MODE n, d)
#define RADIO_WIFI_OFF 1                // Option.Radio (the PicoMite PC3's Hardware_Includes.h)
#define RADIO_BT_OFF 2
#define RADIO_NONE_SET 4                // with both of them: OPTION RADIO NONE was given, or a G3 V1.2 found no module.
                                        // Without it they are only the default, which is WEB on a G3 V1.2 (LoadOptions)
#define RadioWifiOn() (!(Option.Radio & RADIO_WIFI_OFF))
#define RadioBtOn() (!(Option.Radio & RADIO_BT_OFF))
// sizeof(struct option_s) at layout 3, which ended where SSID starts: OPTION DISK LOAD takes such a file too
#define OPTION_SIZE_L3 ((__builtin_offsetof(struct option_s, SSID) + 1 + __alignof__(struct option_s) - 1) & ~(__alignof__(struct option_s) - 1))
// and at layout 4 (8.00.00b1), which ended where Radio starts, with its end byte
#define OPTION_SIZE_L4 ((__builtin_offsetof(struct option_s, Radio) + 1 + __alignof__(struct option_s) - 1) & ~(__alignof__(struct option_s) - 1))
// and at layout 5 (8.00.00b2), which ended where ModeDepth is, with its end byte
#define OPTION_SIZE_L5 ((__builtin_offsetof(struct option_s, ModeDepth) + 1 + __alignof__(struct option_s) - 1) & ~(__alignof__(struct option_s) - 1))
// and at layout 6 (8.00.00b7), which ended where ModeFont is, with its end byte
#define OPTION_SIZE_L6 ((__builtin_offsetof(struct option_s, ModeFont) + 1 + __alignof__(struct option_s) - 1) & ~(__alignof__(struct option_s) - 1))
// and at layout 7 (8.00.00RC1), which ended where TimeZone is, with its end byte
#define OPTION_SIZE_L7 ((__builtin_offsetof(struct option_s, TimeZone) + 1 + __alignof__(struct option_s) - 1) & ~(__alignof__(struct option_s) - 1))
// and at layout 8 (never released: OPTION TIMEZONE without its rule), which ended where DST is, with its end byte
#define OPTION_SIZE_L8 ((__builtin_offsetof(struct option_s, DST) + 1 + __alignof__(struct option_s) - 1) & ~(__alignof__(struct option_s) - 1))
#define TIMEZONE_OFF (-128)             // Option.TimeZone: OPTION TIMEZONE OFF

extern volatile struct option_s Option, SOption;
extern unsigned char *CFunctionFlash;
extern volatile uint32_t  realflashpointer, realmempointer;
void ResetAllOptions(void);
void ResetAllFlash(void);
void SaveOptions(int check);
void LoadOptions(void);
int FlashWriteInit(uint32_t sector);
void FlashWriteByte(unsigned char b);
void FlashWriteWord(unsigned int i);
void FlashWriteAlign(void);
void FlashWriteClose(void);
void MemWriteByte(unsigned char b);
void MemWriteWord(unsigned int i);
void MemWriteAlign(void);
void MemWriteClose(void);
void UpdateFlash(uint32_t address, uint32_t data);
int GetFlashOption(const unsigned int *w) ;
void SetFlashOption(const unsigned int *w, int x) ;
uint32_t GetSector(uint32_t Address);
void cmd_var(void);
long long int CallCFunction(char *CmdPtr, char *ArgList, char *DefP, char *CallersLinePtr);
extern char *SDMemory;
extern char *ProgMemory;
extern void ClearSavedVars(void);
extern int OldLayoutMove(void);


/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/


#endif


/**********************************************************************************
 All command tokens tokens (eg, PRINT, FOR, etc) should be inserted in this table
**********************************************************************************/
#ifdef INCLUDE_COMMAND_TABLE

	{ "Var",	    	T_CMD,				0, cmd_var	},

#endif


/**********************************************************************************
 All other tokens (keywords, functions, operators) should be inserted in this table
**********************************************************************************/
#ifdef INCLUDE_TOKEN_TABLE

#endif
