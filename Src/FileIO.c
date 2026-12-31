/***************************************************************************

CMM2 MMBasic
FileIO.c

Does all the SD Card related file I/O in MMBasic.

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


#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "TTF.h"

//** SD CARD INCLUDES ***********************************************************
#include "ff.h"
#include "diskio.h"
#include "Lpt.h"
//#include "integer.h"
#include "ltdc.h"
#include "picojpeg.h"

int OptionFileErrorAbort = true;
extern void Display_Refresh(void);
extern BYTE MDD_SDSPI_CardDetectState(void);
// FatFs definitions
FATFS FatFs;
FATFS FatFs_USB;                                                    // a USB flash drive, C: (USBDrive.c)
bool usb_msc_is_mounted(void);
extern volatile BYTE USBDriveStat;
char FileGetChar(int fnbr);
char FilePutChar(char c, int fnbr);
int FileEOF(int fnbr);
void File_CloseAll(void);
int InitSDCard(void);

/* OPTION LOGGING (the PicoMite's): an error message added to A:/log.txt with its CR-LF. It is called inside error(), so
   it uses FatFs alone and gives no error of its own: nothing is written when the card is not there, and an error
   while it writes is not logged. (The FIL is static: the error may be that the heap is full.) */
int OptionLogging = 0;
void LogError(const char *msg) {
    static FIL f;
    static int busy;
    UINT n;
    if(busy || (disk_status(0) & STA_NOINIT)) return;
    busy = 1;
    if(f_open(&f, "0:/log.txt", FA_WRITE | FA_OPEN_APPEND) == FR_OK) {
        f_write(&f, msg, strlen(msg), &n);
        f_write(&f, "\r\n", 2, &n);
        f_close(&f);
    }
    busy = 0;
}
char *ChangeToDir(char *p);
void LoadImage(char *p);
void LoadPNG(char *p);
void LoadGIF(char *p);
void LoadFont(char *p);
void cmd_LoadJPGImage(char *p);
int dirflags;
FRESULT FSerror;
volatile BYTE SDCardStat = STA_NOINIT | STA_NODISK;
volatile int diskcheckrate = 0;
extern 	volatile unsigned int checkSD;
#define SDbufferSize 512
extern unsigned int __attribute__((section(".my_section"))) _excep_cause;
extern int as_strcmpi (const char *s1, const char *s2);
int jxpos=0, jypos=0;
extern RTC_HandleTypeDef hrtc;
extern volatile uint8_t pagesetdone;
char filepath[FF_MAX_LFN]="A:/";
void DrivePath(char *out);
void DriveCurrent(void);
extern int docheck;
extern LTDC_LayerCfgTypeDef pLayerCfg;
char fullpathname[FF_MAX_LFN];
char fullfilepathname[FF_MAX_LFN];
typedef struct sa_dlist {
    char from[STRINGSIZE];
    char to[STRINGSIZE];
} a_dlist;
a_dlist *dlist;

int nDefines;
int LineCount=0;
// 8*8*4 bytes * 3 = 768
int16_t *gCoeffBuf;

// 8*8*4 bytes * 3 = 768
uint8_t *gMCUBufR;
uint8_t *gMCUBufG;
uint8_t *gMCUBufB;

// 256 bytes
int16_t *gQuant0;
int16_t *gQuant1;
uint8_t *gHuffVal2;
uint8_t *gHuffVal3;
uint8_t *gInBuf;
#define BLOCK_SIZE 4096
/*****************************************************************************************
Mapping of errors reported by the file system to MMBasic file errors
*****************************************************************************************/
const int ErrorMap[] = {        0,                                  // 0
                                1,                                  // Assertion failed
                                2,                                  // Low level I/O error
                                3,                                  // No response from SDcard
                                4,                                  // Could not find the file
                                5,                                  // Could not find the path
                                6,                                  // The path name format is invalid
                                7,                                  // Prohibited access or directory full
                                8,                                  // Directory exists or path to it cannot be found
                                9,                                  // The file/directory object is invalid
                               10,                                  // SD card is write protected
                               11,                                  // The logical drive number is invalid
                               12,                                  // The volume has no work area
                               13,                                  // Not a FAT volume
                               14,                                  // Format aborted
                               15,                                  // Could not access volume
                               16,                                  // File sharing policy
                               17,                                  // Buffer could not be allocated
                               18,                                  // Too many open files
                               19,                                  // Parameter is invalid
							   20									// Not present
                            };

/******************************************************************************************
Text for the file related error messages reported by MMBasic
******************************************************************************************/
const char *FErrorMsg[] = {	"",
		"A hard error occurred in the low level disk I/O layer",
		"Assertion failed",
		"SD Card not found",
		"Could not find the file",
		"Could not find the path",
		"The path name format is invalid",
		"Access denied due to prohibited access or directory full",
		"The file or directory already exists",                     // FR_EXIST (FatFs words it "Access denied due to prohibited access")
		"The file/directory object is invalid",
		"The physical drive is write protected",
		"The logical drive number is invalid",
		"The volume has no work area",
		"There is no valid FAT volume",
		"The f_mkfs() aborted due to any problem",
		"Could not get a grant to access the volume within defined period",
		"The operation is rejected according to the file sharing policy",
		"LFN working buffer could not be allocated",
		"Number of open files > FF_FS_LOCK",
		"Given parameter is invalid",
		"SD card not present",
		"USB drive not present"                                     // 21 (InitUSBDrive)
};




//////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////// MMBASIC COMMANDS & FUNCTIONS FOR THE SDCARD /////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// setup the SD Card based on the settings saved in flash



/* SAVE IMAGE (and SAVE COMPRESSED IMAGE, the PicoMite's name for it) compressed where that loses nothing (Peter, 26 Oct
   2026): the area's colours are counted first, and 16 or fewer make a 4-bit BMP and up to 256 an 8-bit one, each with
   its palette and RLE compression (RLE4 is what the PicoMite's SAVE COMPRESSED IMAGE writes for its 16 colours; LOAD
   BMP reads both). An area of more colours is saved 24 bits a pixel, as it always was. The colours are the ones the
   screen shows (MODE n,4 after MAP), in any mode. */
#define SAVEPAL_SLOTS 512
typedef struct {
    uint32_t pal[256];                                              // the colours, 0xRRGGBB
    int16_t slot[SAVEPAL_SLOTS];                                    // their hash table: an index into pal, -1 for none
    int n;
} savepal_t;

// colour c's index in the palette, added if it is new (add); -1 when it is not there and cannot be (256 already)
static int SavePalIndex(savepal_t *sp, uint32_t c, int add) {
    unsigned h = (c * 2654435761u) >> 23;
    while(sp->slot[h] >= 0) {
        if(sp->pal[sp->slot[h]] == c) return sp->slot[h];
        h = (h + 1) & (SAVEPAL_SLOTS - 1);
    }
    if(!add || sp->n == 256) return -1;
    sp->pal[sp->n] = c;
    sp->slot[h] = sp->n;
    return sp->n++;
}

// a screen capture's top layer in 12-bit colour (Console.c's ScreenShot): the page the LTDC's second layer shows and a
// row's room for it; -1 and NULL for SAVE IMAGE and SAVE PNG in a program, which save the page as it is
int SaveTopLayer = -1;
char *SaveTopRow = NULL;

// row i of the area as w colours, three bytes each (blue, green, red), as the screen shows them. Every ReadBuffer sees to
// the routine checks at each row, so a sound that is playing has its buffers refilled while a picture is saved (each row was
// also followed by an f_sync while anything played, 40 ms: a screen took 30 s, and a MOD played at a quarter of its speed)
static void SaveImageRow(int x, int i, int w, char *buf) {
    ReadBuffer(x, i, x + w - 1, i, buf);
    Rgb121SaveLayer(buf, x, i, w);                                 // (OPTION PICOMITE's modes: the layer over N)
    if(VideoColour == 4) Rgb121Shown(buf, w);                      // (MODE n,4: after MAP)
    if(PicoActive && PicoModeNow >= 4)                             // (as its PIXEL() gives them: PicoMode.c)
        for(unsigned char *q = (unsigned char *)buf, *e = q + w * 3; q < e; q += 3) {
            uint32_t c = PicoShown(q[2] << 16 | q[1] << 8 | q[0]);
            q[0] = c;
            q[1] = c >> 8;
            q[2] = c >> 16;
        }
    if(VideoColour == 12) {                                         // (four bytes a pixel in 12-bit colour: three kept)
        char *pp = buf;
        if(SaveTopLayer >= 0 && SaveTopRow) {                       // a capture: as the LTDC blends them, the page over the
            unsigned char *b = (unsigned char *)buf, *t = (unsigned char *)SaveTopRow;   // background colour by its alpha
            int rp = ReadPage, bg[3] = {VideoBackground & 0xFF, (VideoBackground >> 8) & 0xFF, (VideoBackground >> 16) & 0xFF};
            ReadPage = SaveTopLayer;                                // (0 to 15), and the top layer's page over that by its own
            ReadBuffer(x, i, x + w - 1, i, SaveTopRow);
            ReadPage = rp;
            for(int j = 0; j < w; j++, b += 4, t += 4)
                for(int c = 0; c < 3; c++)
                    b[c] = (t[3] * t[c] + (15 - t[3]) * ((b[3] * b[c] + (15 - b[3]) * bg[c]) / 15)) / 15;
        }
        for(int j = 0; j < w * 4; j++) if(j % 4 != 3) *pp++ = buf[j];
    }
}

/* a row of palette indices as BMP RLE: a run of one index as its count and the index (RLE4: the index in both nibbles),
   three or more that are not a run as 0, n and the indices (absolute mode, padded to a word), and 0, 0 at the end.
   RLE4's absolute runs are an even number of pixels, so whole bytes (Pillow before 13.0 read an odd one a byte short:
   CMM2V1.5 issue 7) */
static int SaveRleRow(const uint8_t *ix, int w, uint8_t *o, int bits) {
    int i = 0, n = 0;
    while(i < w) {
        int run = 1, s = i, k = 0;
        while(i + run < w && run < 255 && ix[i + run] == ix[i]) run++;
        if(run >= 2) {
            o[n++] = run;
            o[n++] = bits == 4 ? (ix[i] << 4 | ix[i]) : ix[i];
            i += run;
            continue;
        }
        while(i < w && k < 255 && !(i + 2 < w && ix[i] == ix[i + 1] && ix[i] == ix[i + 2])) { i++; k++; }   // up to a run of 3
        if(bits == 4 && k >= 3 && (k & 1)) { i--; k--; }           // (RLE4: an even number, the last pixel then a run)
        if(k < 3) {                                                 // (too few for absolute mode: a run of one each)
            while(s < i) { o[n++] = 1; o[n++] = bits == 4 ? ix[s] << 4 : ix[s]; s++; }
            continue;
        }
        o[n++] = 0;
        o[n++] = k;
        if(bits == 4) {
            for(int b = 0; b < k / 2; b++) o[n++] = ix[s + 2 * b] << 4 | ix[s + 2 * b + 1];
            if((k / 2) & 1) o[n++] = 0;
        } else {
            while(s < i) o[n++] = ix[s++];
            if(k & 1) o[n++] = 0;
        }
    }
    o[n++] = 0;
    o[n++] = 0;
    return n;
}

static void SaveImageWrite(int fnbr, const void *p, int n) {
    unsigned int nbr;
    FSerror = f_write(FileTable[fnbr].fptr, p, n, &nbr);
    ErrorCheck(fnbr);
    if((int)nbr != n) error("Not enough space on the SD card");
}

/* the area x, y, w, h (rows from y down the screen) as a BMP with a palette and RLE, when it has 256 colours or fewer;
   0, with nothing written, when it has more */
static int SaveImageRLE(int fnbr, int x, int y, int w, int h, char *line) {
    savepal_t *sp = GetTempMemory(sizeof(savepal_t));
    uint8_t *ix, *o, hdr[54], q[4];
    int i, k, bits, size;
    memset(sp->slot, 0xFF, sizeof(sp->slot));
    sp->n = 0;
    for(i = y; i < y + h; i++) {                                    // the colours: given up at the 257th
        SaveImageRow(x, i, w, line);
        for(k = 0; k < w * 3; k += 3)
            if(SavePalIndex(sp, (uint8_t)line[k] | (uint8_t)line[k + 1] << 8 | (uint32_t)(uint8_t)line[k + 2] << 16, 1) < 0)
                return 0;
    }
    bits = sp->n <= 16 ? 4 : 8;
    ix = GetTempMemory(w);
    o = GetTempMemory(w * 2 + 16);
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 'B'; hdr[1] = 'M';
    k = 54 + 4 * sp->n;                                             // where the pixels start
    hdr[10] = k; hdr[11] = k >> 8;
    hdr[14] = 40;
    for(i = 0; i < 4; i++) { hdr[18 + i] = w >> (8 * i); hdr[22 + i] = h >> (8 * i); }
    hdr[26] = 1;                                                    // planes
    hdr[28] = bits;
    hdr[30] = bits == 4 ? 2 : 1;                                    // BI_RLE4, BI_RLE8
    hdr[38] = hdr[42] = 0x13; hdr[39] = hdr[43] = 0x0B;             // 2835 pixels a metre (72 dpi), as the PicoMite's
    hdr[46] = sp->n; hdr[47] = sp->n >> 8;                          // the colours used
    SaveImageWrite(fnbr, hdr, 54);                                  // (the sizes are written at the end)
    for(i = 0; i < sp->n; i++) {
        q[0] = sp->pal[i]; q[1] = sp->pal[i] >> 8; q[2] = sp->pal[i] >> 16; q[3] = 0;
        SaveImageWrite(fnbr, q, 4);
    }
    size = 0;
    for(i = y + h - 1; i >= y; i--) {                               // a BMP's rows from the bottom
        int n, c;
        SaveImageRow(x, i, w, line);
        for(k = 0; k < w; k++) {
            c = SavePalIndex(sp, (uint8_t)line[3 * k] | (uint8_t)line[3 * k + 1] << 8 | (uint32_t)(uint8_t)line[3 * k + 2] << 16, 0);
            ix[k] = c < 0 ? 0 : c;                                  // (a colour drawn since it was counted: the first)
        }
        n = SaveRleRow(ix, w, o, bits);
        if(i == y) o[n++] = 0, o[n++] = 1;                          // the end of the picture
        SaveImageWrite(fnbr, o, n);
        size += n;
    }
    k = 54 + 4 * sp->n + size;                                      // the file's size and the pixels'
    f_lseek(FileTable[fnbr].fptr, 2);
    q[0] = k; q[1] = k >> 8; q[2] = k >> 16; q[3] = k >> 24;
    SaveImageWrite(fnbr, q, 4);
    f_lseek(FileTable[fnbr].fptr, 34);
    q[0] = size; q[1] = size >> 8; q[2] = size >> 16; q[3] = size >> 24;
    SaveImageWrite(fnbr, q, 4);
    return 1;
}

// LOAD DATA and SAVE DATA (wr) at an address that is not a word's (OPTION PICOMITE: rounded down otherwise): through a
// buffer that is, as FatFs hands whole sectors to the card's DMA. The bytes moved
static unsigned int FileDataOdd(int fnbr, char *address, unsigned int size, int wr) {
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

static void PicoSave(void);
void OPTSIZE cmd_save(void) {
    int fnbr = 0;
    unsigned int nbr;
    char *p, *pp, *flinebuf;
    int x,y,w,h, filesize;
    unsigned char bmpfileheader[14] = {'B','M', 0,0,0,0, 0,0, 0,0, 54,0,0,0};
    unsigned char bmpinfoheader[40] = {40,0,0,0, 0,0,0,0, 0,0,0,0, 1,0, 24,0};
    unsigned char bmppad[3] = {0,0,0};
    int i;
    if(!InitSDCard()) return;
	int maxH=PageTable[ReadPage].ymax;
    int maxW=PageTable[ReadPage].xmax;
    if((p = checkstring(cmdline, "CONTEXT")) != NULL) {            // SAVE CONTEXT [CLEAR]: the globals, to A:/.vars
        int clear = checkstring(p, "CLEAR") != NULL;
        ThreadsNone();                                              // (the globals are every thread's: Thread.c)
        if(clear) ClearGlobalsAllowed();
        else checkend(p);
        if(SaveContext() && clear) ClearGlobals();                  // (not if there was no card to save them on)
        return;
    }
    // (the file's number is chosen after its name and the other arguments: a FUNCTION in them can open a file)
    if((p = checkstring(cmdline, "IMAGE")) != NULL || (p = checkstring(cmdline, "COMPRESSED IMAGE")) != NULL){
    	getargs(&p,9,",");
        if((void *)ReadBuffer == (void *)DisplayNotSet) error("SAVE IMAGE not available on this display");
        pp = getFstring(argv[0]);
        if(argc!=1 && argc!=9)error("Syntax");
        if(strchr(pp, '.') == NULL) strcat(pp, ".BMP");
        if(argc==1){
        	x=0; y=0; h=maxH; w=maxW;
        } else {
        	x=getint(argv[2],0,maxW-1);
        	y=getint(argv[4],0,maxH-1);
        	w=getint(argv[6],1,maxW-x);
        	h=getint(argv[8],1,maxH-y);
    		if(optiony) y=maxH-y-h;                                 // Y axis up: the area from y up, as BOX draws it (x was mirrored
    		                                                        // too, and the area below y saved)
        }
        fnbr = FindFreeFileNbr();                                   // (after x, y, w and h: an error in them emptied the old file)
        if(!BasicFileOpen(pp, fnbr, FA_WRITE | FA_CREATE_ALWAYS)) return;
    	int savey=optiony;
    	optiony=0;
        flinebuf = GetTempMemory(maxW * 4);
        if(SaveImageRLE(fnbr, x, y, w, h, flinebuf)) {              // 256 colours or fewer: a palette and RLE
            optiony=savey;
            FileClose(fnbr);
            return;
        }
        filesize=54 + 3*w*h;
        bmpfileheader[ 2] = (unsigned char)(filesize    );
        bmpfileheader[ 3] = (unsigned char)(filesize>> 8);
        bmpfileheader[ 4] = (unsigned char)(filesize>>16);
        bmpfileheader[ 5] = (unsigned char)(filesize>>24);

        bmpinfoheader[ 4] = (unsigned char)(       w    );
        bmpinfoheader[ 5] = (unsigned char)(       w>> 8);
        bmpinfoheader[ 6] = (unsigned char)(       w>>16);
        bmpinfoheader[ 7] = (unsigned char)(       w>>24);
        bmpinfoheader[ 8] = (unsigned char)(       h    );
        bmpinfoheader[ 9] = (unsigned char)(       h>> 8);
        bmpinfoheader[10] = (unsigned char)(       h>>16);
        bmpinfoheader[11] = (unsigned char)(       h>>24);
		f_write(FileTable[fnbr].fptr, bmpfileheader, 14, &nbr);
		f_write(FileTable[fnbr].fptr, bmpinfoheader, 40, &nbr);
        for(i = y+h-1; i >= y; i--){
           SaveImageRow(x, i, w, flinebuf);
           f_write(FileTable[fnbr].fptr, flinebuf, w*3, &nbr);
           if((w*3) % 4 !=0) f_write(FileTable[fnbr].fptr, bmppad, 4-((w*3) % 4) , &nbr);
        }
        optiony=savey;
    } else if((p = checkstring(cmdline, "PNG")) !=NULL){            // SAVE PNG file$ [, x, y, w, h]: the area as SAVE IMAGE takes
    	getargs(&p,9,",");                                          // it, as an 8-bit RGB PNG (the PicoMite's: PngEncoder.c)
        if((void *)ReadBuffer == (void *)DisplayNotSet) error("SAVE PNG not available on this display");
        pp = getFstring(argv[0]);
        if(argc!=1 && argc!=9)error("Syntax");
        if(strchr(pp, '.') == NULL) strcat(pp, ".PNG");
        if(argc==1){
        	x=0; y=0; h=maxH; w=maxW;
        } else {
        	x=getint(argv[2],0,maxW-1);
        	y=getint(argv[4],0,maxH-1);
        	w=getint(argv[6],1,maxW-x);
        	h=getint(argv[8],1,maxH-y);
    		if(optiony) y=maxH-y-h;                                 // (Y axis up: the area from y up, as SAVE IMAGE)
        }
        fnbr = FindFreeFileNbr();
        if(!BasicFileOpen(pp, fnbr, FA_WRITE | FA_CREATE_ALWAYS)) return;
    	int savey=optiony;
    	optiony=0;
        flinebuf = GetTempMemory(maxW * 4);
        PngBegin(fnbr, w, h);
        for(i = y; i < y+h; i++){                                   // (from the top: a BMP's rows are from the bottom)
           SaveImageRow(x, i, w, flinebuf);                         // (as SAVE IMAGE reads them: MODE n,4's MAP, 12-bit's three bytes)
           PngRow((uint8_t *)flinebuf);
        }
        PngEnd();
        optiony=savey;
    } else if((p = checkstring(cmdline, "DATA")) !=NULL){
		getargs(&p,5,",");
		if(argc!=5)error("Syntax");
		int pico = PicoFlavour() != PICO_NONE;                      // (the PicoMite's: the name and the address as given)
		uint32_t address = pico ? GetPeekAddr(argv[2]) : (GetPeekAddr(argv[2]) & 0b11111111111111111111111111111100);
		pp = getFstring(argv[0]);
		if(!pico && strchr(pp, '.') == NULL) strcat(pp, ".DAT");
		uint32_t size=getint(argv[4],1,0x7FFFFFFF);
		for(uint32_t i=address;i<address+size;i++)if(!PEEKRANGE(i)) error("Address");
		fnbr = FindFreeFileNbr();
		if(!BasicFileOpen(pp, fnbr, FA_WRITE | FA_CREATE_ALWAYS)) return;
		if(address & 3) nbr = FileDataOdd(fnbr, (char *)address, size, 1);
		else f_write(FileTable[fnbr].fptr,  (char *)address, size, &nbr);
		if(nbr!=size){ ForceFileClose(fnbr); error("File write error"); }
    } else if(PicoFlavour() != PICO_NONE) {
    	PicoSave();
    	return;
    } else {
    	error("Syntax");
    }

    FileClose(fnbr);
}
int cmpstr(char *s1,char *s2)
{
  unsigned char *p1 = (unsigned char *) s1;
  unsigned char *p2 = (unsigned char *) s2;
  unsigned char c1, c2;

  if (p1 == p2)
    return 0;

  do
    {
      c1 = tolower (*p1++);
      c2 = tolower (*p2++);
      if (c1 == '\0') return 0;
    }
  while (c1 == c2);

  return c1 - c2;
}

int massage(char *buff){
	int i=nDefines;
	while(i--){
		char *p=dlist[i].from;
		while(*p){
			*p=toupper(*p);
			p++;
		}
		p=dlist[i].to;
		while(*p){
			*p=toupper(*p);
			p++;
		}
		STR_REPLACE(buff,dlist[i].from,dlist[i].to,false);
	}
	STR_REPLACE(buff,"=<","<=",3);
	STR_REPLACE(buff,"=>",">=",3);
	STR_REPLACE(buff," ,",",",3);
	STR_REPLACE(buff,", ",",",3);
	STR_REPLACE(buff," *","*",3);
	STR_REPLACE(buff,"* ","*",3);
	STR_REPLACE(buff,"- ","-",3);
	STR_REPLACE(buff," /","/",3);
	STR_REPLACE(buff,"/ ","/",3);
	STR_REPLACE(buff,"= ","=",3);
	STR_REPLACE(buff,"+ ","+",3);
	STR_REPLACE(buff," )",")",3);
	STR_REPLACE(buff,") ",")",3);
	STR_REPLACE(buff,"( ","(",3);
	STR_REPLACE(buff,"> ",">",3);
	STR_REPLACE(buff,"< ","<",3);
	STR_REPLACE(buff," '","'",3);
	return strlen(buff);
}
// a word at s, in any case, not run on into a name
static int WordAt(const char *s, const char *w) {
    int n = strlen(w);
    return strncasecmp(s, w, n) == 0 && !isnamechar(s[n]);
}

// A /* ... */ block comment as the manual has it: "/* and */ must be the first non-space characters at the start of a
// line and have a space or end-of-line after them ... Multi-line comments cannot be used inside subroutines and
// functions. Any characters after */ on a line are also treated as a comment." The loaders drop a block's lines, so
// anything else fails the load here (Peter, 23 Oct 2026: "the loader should be rigorous"): /**** or /*text, a */ on
// the /* line or one after a statement, a */ with no /*, a /* in a SUB or FUNCTION (the PicoMite takes /**** and leaves
// the others to its run). s is the line, its leading spaces stepped over; *block holds the /* line's number while in a
// block; *insub is set from a SUB or FUNCTION line to its END SUB or END FUNCTION. Returns 1 for a block's line
// (dropped), 0 for a line, -1 with *msg the error.
static int BlockComment(char *s, int *block, int *insub, int line, const char **msg) {
    char *p = s;
    int start = 1;                                                  // at a statement's start
    if(*block) {
        if(s[0] == '*' && s[1] == '/') {
            if(s[2] != ' ' && s[2] != 0) { *msg = "*/ needs a space or the end of the line after it"; return -1; }
            *block = 0;                                             // (the rest of its line is comment)
        }
        return 1;
    }
    if(s[0] == '/' && s[1] == '*') {
        if(s[2] != ' ' && s[2] != 0) { *msg = "/* needs a space or the end of the line after it"; return -1; }
        if(*insub) { *msg = "/* cannot be used inside a SUB or FUNCTION"; return -1; }
        if(strstr(&s[2], "*/")) { *msg = "*/ must be at the start of a line"; return -1; }   // (/* ... */ on one line)
        *block = line;
        return 1;
    }
    if(s[0] == '*' && s[1] == '/') { *msg = "*/ without a /*"; return -1; }
    while(*p) {                                                     // the rest of the line, statement by statement
        if(start) {
            while(*p == ' ') p++;
            if(WordAt(p, "REM") || WordAt(p, "DATA")) break;        // (comment, or DATA's unquoted items)
            if(WordAt(p, "SUB") || WordAt(p, "FUNCTION")) *insub = 1;
            else if(WordAt(p, "END")) {
                char *q = p + 3;
                while(*q == ' ') q++;
                if(WordAt(q, "SUB") || WordAt(q, "FUNCTION")) *insub = 0;
            }
            start = 0;
            continue;
        }
        if(*p == '"') {                                             // a string, to its closing quote
            p++;
            while(*p && *p != '"') p++;
            if(*p) p++;
            continue;
        }
        if(*p == '\'') break;                                       // a comment
        if((p[0] == '/' && p[1] == '*') || (p[0] == '*' && p[1] == '/')) {   // (after a statement, a THEN, a line number)
            *msg = p[0] == '/' ? "/* must be at the start of a line" : "*/ must be at the start of a line";
            return -1;
        }
        if(*p == ':') start = 1;
        p++;
    }
    return 0;
}

// "#COMMENT END" in any case and with any number of spaces between the words (the PicoMite's IsCommentEnd): checked
// before the line's spaces are collapsed, where "#COMMENT  END" ended no block
static int IsCommentEnd(const char *s) {
    if(*s++ != '#' || strncasecmp(s, "COMMENT", 7) != 0 || s[7] != ' ') return 0;
    for(s += 7; *s == ' '; s++);
    return strncasecmp(s, "END", 3) == 0;
}

// a RUN statement at s[c]: RUN as a word, after the line's start, a ':', THEN or ELSE
static int RunStatementAt(const char *s, int c, int len) {
    int k = c - 1;
    if(strncasecmp(s + c, "RUN", 3) != 0 || (c + 3 < len && s[c + 3] != ' ')) return 0;
    while(k >= 0 && s[k] == ' ') k--;
    if(k < 0 || s[k] == ':') return 1;
    return k >= 3 && (strncasecmp(s + k - 3, "THEN", 4) == 0 || strncasecmp(s + k - 3, "ELSE", 4) == 0) &&
           (k == 3 || s[k - 4] == ' ' || s[k - 4] == ':');
}

/* A line of a program, or one typed at the prompt, put in capitals for tokenise(), but for its strings, a DATA line and
   RUN's argument: a file's name and the program's command line keep their case (Peter, 3 Nov 2026: CHDIR "A:/Doom" :
   RUN "doom.app", -timedemo demo1 gave doom.app -TIMEDEMO). A line that starts with RUN is left as it is; after a ':',
   THEN or ELSE the argument runs to the next ':', comment or single-line IF's ELSE, where tokenise() ends its text. */
void OPTSIZE ProgramLineUpper(char *s, int len, int data) {
    int c, q = 0, run = 0;
    if(data || RunStatementAt(s, 0, len)) return;
    for(c = 0; c < len; c++) {
        if(s[c] == '"') { q = !q; continue; }
        if(q) continue;
        if(run) {
            if(s[c] == ':' || s[c] == '\'') run = 0;
            else if(c && s[c - 1] == ' ' && strncasecmp(s + c, "ELSE", 4) == 0 && (c + 4 >= len || s[c + 4] == ' '))
                run = 0;
            else continue;
        }
        if(RunStatementAt(s, c, len)) {
            s[c] = 'R'; s[c + 1] = 'U'; s[c + 2] = 'N';
            c += 2;
            run = 1;
            continue;
        }
        s[c] = toupper(s[c]);
    }
}

void importfile(char *pp, char *tp, char **p, uint32_t buf, int convertdebug){
    int blockcomment = 0;                                          // within /* ... */ (a block comment): its /* line
    int insub = 0;                                                  // within a SUB or FUNCTION (BlockComment)
    const char *bm;
    int fnbr;
    char buff[256];
    char qq[FF_MAX_LFN] = {0};
    char num[10];
    int importlines=0;
    int ignore=0;
	char *fname, *sbuff, *op, *ip;
    int c, f, slen, data;
    char  *q;
    if((q=strchr(tp,34)) == 0) error("Syntax");
    q++;
    if((q=strchr(q,34)) == 0) error("Syntax");
    fname = getFstring(tp);
	if(strchr(&fname[strlen(fname)-4], '.') == NULL) strcat(fname, ".INC");
    f=strlen(fname);
	q=&fname[strlen(fname)-4];
	if(strcasecmp(q,".inc")!=0)error("must be a .inc file");
	if(!(fname[1]==':' || fname[0] == 92 || fname[0]==47)) {
		if(strlen(pp) + strlen(fname) >= sizeof(qq)) { PathTooLong(0); return; }   // (folder and name, unchecked: #22)
		strcpy(qq,pp);strcat(qq,fname);
	}
	else strcpy(qq,fname);
	fnbr = FindFreeFileNbr();
	BasicFileOpen(qq, fnbr, FA_READ);
    while(!FileEOF(fnbr)) {
    	int toggle=0, len=0;// while waiting for the end of file
    	sbuff=buff;
        if(((uint32_t)*p - buf) >= EDIT_BUFFER_SIZE - 256*6) error("Not enough memory");
        mymemset(buff,0,256);
		MMgetline(fnbr, (char *)buff);									    // get the input line
		data=0;
		importlines++;
		LineCount++;
		routinechecks(1);
		len=strlen(buff);
		toggle=0;
		for(c=0;c<strlen(buff);c++){
			if(buff[c] == TAB) buff[c] = ' ';
		}
		while(*sbuff==' '){
			sbuff++;
			len--;
		}
		if(!ignore || blockcomment) {                               // a /* ... */ block comment (BlockComment), not in #COMMENT's
			c = BlockComment(sbuff, &blockcomment, &insub, importlines, &bm);
			if(c < 0) error("Line % of $: $", importlines, fname, bm);
			if(c) continue;
		}
		if(ignore && !IsCommentEnd(sbuff))*sbuff='\'';                  // (# lines too, but its END)
		if(strncasecmp(sbuff,"rem ",4)==0 || (len==3 && strncasecmp(sbuff,"rem",3)==0 )){
			sbuff+=2;
			*sbuff='\'';
			continue;
		}
		if(strncasecmp(sbuff,"mmdebug",7)==0 && !isnamechar(sbuff[7]) && convertdebug==1){   // the word (not MMDEBUGGER), as the program's own
			sbuff+=6;
			*sbuff='\'';
			continue;
		}
		if(strncasecmp(sbuff,"data ",5)==0)data=1;
		slen=len;
		op=sbuff;
		ip=sbuff;
		while(*ip){
			if(*ip==34){
				if(toggle==0)toggle=1;
				else toggle=0;
			}
			if(!toggle && (*ip==' ' || *ip==':')){
				*op++=*ip++; //copy the first space
				while(*ip==' '){
					ip++;
					len--;
				}
			}
			else *op++=*ip++;
		}
		slen=len;
		ProgramLineUpper(sbuff, slen, data);                        // (but its strings, DATA and RUN's text)
		toggle=0;
		for(c=0;c<slen;c++){
			if(sbuff[c]==34){
				if(toggle==0)toggle=1;
				else toggle=0;
			}
			if(!toggle && sbuff[c]==39 && len==slen){
				len=c;//get rid of comments
				break;
			}
		}
		if(sbuff[0]=='#'){
			char *tp=checkstring(&sbuff[1], "DEFINE");
			if(tp){
				getargs(&tp,3,",");
				if(nDefines>=MAXDEFINES){
				    FreeMemorySafe((void *)&buf);
				    FreeMemorySafe((void *)&dlist);
					error("Too many #DEFINE statements");
				}
				strcpy(dlist[nDefines].from,getFstring(argv[0]));
				strcpy(dlist[nDefines].to,getFstring(argv[2]));
				nDefines++;
			} else {
				if(cmpstr("COMMENT END",&sbuff[1])==0)ignore=0;
				if(cmpstr("COMMENT START",&sbuff[1])==0)ignore=1;
				if(cmpstr("MMDEBUG ON",&sbuff[1])==0)convertdebug=0;
				if(cmpstr("MMDEBUG OFF",&sbuff[1])==0)convertdebug=1;
				if(cmpstr("INCLUDE ",&sbuff[1])==0){
					error("Can't import from an import");
				}
			}
		} else {
			// the line is crunched (massage) before its '|file,line marker is added, and checked as it is kept: a
			// line the PicoMite takes (255 characters with its one-character mark) then fits with the longer marker
			// (MMbg's line 5649). The whole buffer is used (leading spaces were stepped over).
			if(sbuff != buff){ memmove(buff, sbuff, len); sbuff = buff; }
			if(len + (toggle ? 1 : 0) > 254){
				FreeMemorySafe((void *)&buf);
				FreeMemorySafe((void *)&dlist);
				error("Line % of $ is too long", importlines, fname);
			}
			if(toggle)sbuff[len++]=34;
			sbuff[len]=0;
			strreplace_overflow = 0;
			len=massage(sbuff); //can't risk crushing lines with a quote in them
			if(strreplace_overflow){                                 // a #DEFINE made the line longer than buff
				FreeMemorySafe((void *)&buf);
				FreeMemorySafe((void *)&dlist);
				error("Line % of $ is too long", importlines, fname);
			}
			while(len && sbuff[len-1]==' ')len--;                   // (a stripped comment's spaces)
			IntToStr(num,importlines,10);
			if(len + 3 + f + (int)strlen(num) > 254){
				FreeMemorySafe((void *)&buf);
				FreeMemorySafe((void *)&dlist);
				error("Line % of $ is too long", importlines, fname);
			}
			sbuff[len++]=39;
			sbuff[len++]='|';
			memcpy(&sbuff[len],fname,f);
			len+=f;
			sbuff[len++]=',';
			strcpy(&sbuff[len],num);
			len+=strlen(num);
			sbuff[len]=0;
			if((sbuff[0]!=39) || (sbuff[0]==39 && sbuff[1]==39)){
				memcpy(*p,sbuff,len);
				*p+=len;
				**p='\n';
				*p+=1;
			}
		}
    }
    FileClose(fnbr);
    if(blockcomment) error("No matching */ for the /* in line % of $", blockcomment, fname);
    return ;
}
// load a file into program memory
// the program in the file fname (".BAS" added already), read with its #INCLUDE files and made ready to tokenise:
// comments, #DEFINE, #COMMENT and MMDEBUG dealt with, each line marked with its line number ('|n). A heap block of
// EDIT_BUFFER_SIZE, and dlist (the #DEFINEs) for the caller to free with it; the file's full name in name. NULL if the
// file would not open (under ON ERROR SKIP). Nothing is cleared: RUN clears first, RAM FILE LOAD not at all.
static char *ProgramText(char *fname, char *name) {
    int fnbr;
    char *p,*op, *ip, *buf, *sbuff, buff[STRINGSIZE];
    char pp[FF_MAX_LFN] = {0};
    char num[10];
    int c;
    int convertdebug=1;
    int ignore=0;
    int blockcomment = 0;                                           // within /* ... */ (a block comment): its /* line
    int insub = 0;                                                  // within a SUB or FUNCTION (BlockComment)
    const char *bm;
    nDefines=0;
    LineCount=0;
    int i,importlines=0, data;
    if(!InitSDCard()) return NULL;
    fnbr = FindFreeFileNbr();
	if(!BasicFileOpen(fname, fnbr, FA_READ)) return NULL;
	strcpy(name,fullfilepathname);
    i=strlen(name)-1;
    while(i>0 && !(name[i] == 92 || name[i]==47))i--;
    memcpy(pp,name,i+1);
    p = buf = GetMemory(EDIT_BUFFER_SIZE);
    dlist=GetMemory(sizeof(a_dlist)*MAXDEFINES);

    while(!FileEOF(fnbr)) {                                     // while waiting for the end of file
    	int toggle=0, len=0, slen;// while waiting for the end of file
    	sbuff=buff;
        if((p - buf) >= EDIT_BUFFER_SIZE - 256*6) error("Not enough memory");
        mymemset(buff,0,256);
		MMgetline(fnbr, (char *)buff);									    // get the input line
		data=0;
		importlines++;
		LineCount++;
    	routinechecks(1);
		len=strlen(buff);
		toggle=0;
		for(c=0;c<strlen(buff);c++){
			if(buff[c] == TAB) buff[c] = ' ';
		}
		while(sbuff[0]==' '){ //strip leading spaces
			sbuff++;
			len--;
		}
		if(!ignore || blockcomment) {                               // a /* ... */ block comment (BlockComment), not in #COMMENT's
			c = BlockComment(sbuff, &blockcomment, &insub, importlines, &bm);
			if(c < 0) {
			    FreeMemorySafe((void *)&buf);
			    FreeMemorySafe((void *)&dlist);
				error("Line %: $", importlines, bm);
			}
			if(c) continue;
		}
		if(ignore && !IsCommentEnd(sbuff))*sbuff='\'';                  // (# lines too, but its END)
		if(strncasecmp(sbuff,"rem ",4)==0 || (len==3 && strncasecmp(sbuff,"rem",3)==0 )){
			sbuff+=2;
			*sbuff='\'';
			continue;
		}
		if(strncasecmp(sbuff,"mmdebug",7)==0 && !isnamechar(sbuff[7]) && convertdebug==1){   // (the word: not MMDEBUGGER)
			sbuff+=6;
			*sbuff='\'';
			continue;
		}
		if(strncasecmp(sbuff,"data ",5)==0)data=1;
		slen=len;
		op=sbuff;
		ip=sbuff;
		while(*ip){
			if(*ip==34){
				if(toggle==0)toggle=1;
				else toggle=0;
			}
			if(!toggle && (*ip==' ' || *ip==':')){
				*op++=*ip++; //copy the first space
				while(*ip==' '){
					ip++;
					len--;
				}
			} else *op++=*ip++;
		}
		slen=len;
		if(sbuff[0]=='#'){
			char *tp=checkstring(&sbuff[1], "DEFINE");
			if(tp){
				getargs(&tp,3,",");
				if(nDefines>=MAXDEFINES){
				    FreeMemorySafe((void *)&buf);
				    FreeMemorySafe((void *)&dlist);
					error("Too many #DEFINE statements");
				}
				strcpy(dlist[nDefines].from,getFstring(argv[0]));
				strcpy(dlist[nDefines].to,getFstring(argv[2]));
				nDefines++;
			} else {
				if(cmpstr("COMMENT END",&sbuff[1])==0)ignore=0;
				if(cmpstr("COMMENT START",&sbuff[1])==0)ignore=1;
				if(cmpstr("MMDEBUG ON",&sbuff[1])==0)convertdebug=0;
				if(cmpstr("MMDEBUG OFF",&sbuff[1])==0)convertdebug=1;
				if(cmpstr("INCLUDE",&sbuff[1])==0){
					importfile(pp, &sbuff[8],&p, (uint32_t)buf, convertdebug);
				}
			}
		} else {
			ProgramLineUpper(sbuff, slen, data);                    // (but its strings, DATA and RUN's text)
			toggle=0;
			for(c=0;c<slen;c++){
				if(sbuff[c]==34){
					if(toggle==0)toggle=1;
					else toggle=0;
				}
				if(!toggle && sbuff[c]==39 && len==slen){
					len=c;//get rid of comments
					break;
				}
			}
			// the line is crunched (massage) before its '|line marker is added, and checked as it is kept: a line
			// the PicoMite takes (255 characters with its one-character mark) then fits with the longer marker
			// (MMbg's line 5649). The whole buffer is used (leading spaces were stepped over).
			if(sbuff != buff){ memmove(buff, sbuff, len); sbuff = buff; }
			if(len + (toggle ? 1 : 0) > 254){
			    FreeMemorySafe((void *)&buf);
			    FreeMemorySafe((void *)&dlist);
				error("Line % is too long", importlines);
			}
			if(toggle)sbuff[len++]=34;
			sbuff[len]=0;
			strreplace_overflow = 0;
			len=massage(sbuff); //can't risk crushing lines with a quote in them
			if(strreplace_overflow){                                 // a #DEFINE made the line longer than buff
			    FreeMemorySafe((void *)&buf);
			    FreeMemorySafe((void *)&dlist);
				error("Line % is too long", importlines);
			}
			while(len && sbuff[len-1]==' ')len--;                   // (a stripped comment's spaces)
			IntToStr(num,importlines,10);
			if(len + 2 + (int)strlen(num) > 254){
			    FreeMemorySafe((void *)&buf);
			    FreeMemorySafe((void *)&dlist);
				error("Line % is too long", importlines);
			}
			sbuff[len++]=39;
			sbuff[len++]='|';
			strcpy(&sbuff[len],num);
			len+=strlen(num);
			sbuff[len]=0;
			if((sbuff[0]!=39) || (sbuff[0]==39 && sbuff[1]==39)){
				mycpy(p,sbuff,len);
				p+=len;
				*p++='\n';
			}
		}

    }
    *p = 0;                                                         // terminate the string in RAM
    FileClose(fnbr);
    if(blockcomment) {
        FreeMemorySafe((void *)&buf);
        FreeMemorySafe((void *)&dlist);
        error("No matching */ for the /* in line %", blockcomment);
    }
    return buf;
}

int FileLoadProgram(char *fname, int mode) {
    int size=0;
    char *buf, name[FF_MAX_LFN]={0}, buff[STRINGSIZE];
	if(mode & 1){                                                   // (1: fname is an expression, 2: CHAIN, the globals kept)
		strcpy(buff,getFstring(fname));
	} else strcpy(buff,fname);
	if(strchr(&buff[strlen(buff)-4], '.') == NULL) strcat(buff, ".BAS");
	if(ProgMemory != ProgFlash) {                                   // a flash slot's program runs from the heap, which goes next:
		int f = FindFreeFileNbr();                                  // the file is found first, or that program runs on
		if(!InitSDCard() || !BasicFileOpen(buff, f, FA_READ)) return false;
		FileClose(f);
	}
	SlotProgramLeave();                                             // program memory is where a program loads (ImageSlots.c)
	ProgFromSlot = 0;
	if(mode & 2) {                                                  // as ClearProgram, but the globals stay
		ClearRuntimeKeepGlobals();
		TraceOn = false;
		sendCRLF = CRLFDefault();
	} else
    ClearProgram();												    // clear any leftovers from the previous program
    if((buf = ProgramText(buff, name)) == NULL) return false;
    SaveProgramToFlash(buf, false, name, size);                     // into program memory, the SDRAM's (V8: never the flash, so
                                                                    // there is no comparing first to spare it a write)
    FreeMemorySafe((void *)&buf);
    FreeMemorySafe((void *)&dlist);
    return true;
}

// RAM FILE LOAD (ImageSlots.c): the program in the file fname tokenised into a heap block, as RUN loads it but with
// nothing cleared, so that a running program goes on; its length in *len. Its CSUB records hold addresses in the block.
// NULL if the file would not open (under ON ERROR SKIP). The tokeniser's line state is put back after, as LIBRARY
// LOAD's is, and so is MM.INFO(LINES), the running program's.
char *ProgramFileImage(char *fname, int *len) {
    extern int tknfile, tknline;
    extern char *tknfilename;
    int savefile = tknfile, saveline = tknline, savelines = LineCount;
    char *savename = tknfilename, buff[STRINGSIZE], name[FF_MAX_LFN] = {0}, *buf, *img;
    strcpy(buff, fname);
    if(strchr(&buff[strlen(buff) > 4 ? strlen(buff) - 4 : 0], '.') == NULL) strcat(buff, ".BAS");
    if((buf = ProgramText(buff, name)) == NULL) return NULL;
    SaveProgramToMemory(buf, false, name);
    tknfile = savefile; tknline = saveline; tknfilename = savename;
    LineCount = savelines;
    img = SDMemory;
    SDMemory = NULL;
    FreeMemorySafe((void *)&buf);
    FreeMemorySafe((void *)&dlist);
    if((*len = ImageLayout((unsigned char *)img, 512 * 1024, NULL)) == 0) {
        FreeMemorySafe((void *)&img);
        error("Invalid program");
    }
    return img;
}
/* LOAD FONT file$ [, ...]: a TrueType font (TTF.c), or one of MMBasic's own, a .FNT file: DefineFont #8, its words in hex (the
   header, then the characters) and End DefineFont. Blank lines, comments and any number of words on a line are taken, as the
   PicoMite has it (its misc/FileIO.c); words after the last character are ignored, and characters that are not there are
   blank. The file is read whole and closed before its text is looked at, and the font that was there stays until the new
   one is ready: so an error leaves neither a file open nor half a font. */
static void LoadFONT(char *p) {
    char *text, *t;
    const char *err = NULL;
    unsigned char *font = NULL;
    uint32_t c, size, got, *dest = NULL;
    int f, i, bits, words = 0, started = 0;
    UINT br;
    getargs(&p, 7, ",");                                            // this MUST be the first executable line in the function
    if(argc == 0) error("Argument count");
    if(!InitSDCard()) return;
    p = getFstring(argv[0]);                                        // get the file name
    if(TTFLoad(p, argc, argv)) return;                              // (a TrueType file, and the other arguments: TTF.c)
    if(strchr(p, '.') == NULL) strcat(p, ".FNT");
    f = FindFreeFileNbr();
    if(!BasicFileOpen(p, f, FA_READ)) return;
    size = f_size(FileTable[f].fptr);
    if((text = GetMemoryNull(size + 1)) == NULL) {                  // (zeroed: the text's end)
        FileClose(f);
        error("Not enough memory");
    }
    for(got = 0; got < size; got += br) {
        FSerror = f_read(FileTable[f].fptr, text + got, size - got > 16384 ? 16384 : size - got, &br);
        if(FSerror || br == 0) {
            FreeMemorySafe((void **)&text);
            ErrorCheck(f);
            FileClose(f);
            error("Cannot read $", p);
        }
        routinechecks(1);
    }
    FileClose(f);
    for(t = text; err == NULL; ) {
        while(*t == ' ' || *t == TAB || *t == '\r' || *t == '\n') t++;
        if(*t == 0 || mem_equal(t, "End", 3)) break;
        if(*t != '\'' && !started) {
            if(!mem_equal(t, "DefineFont", 10)) break;              // (not a font: there is no header)
            for(t += 10; *t == ' ' || *t == TAB || *t == '#'; t++);
            if(strtoul(t, NULL, 10) != LOADFONT_NBR) err = "Fonts load into #8";
            started = 1;
            while(*t && *t != '\n') t++;
            continue;
        }
        if(*t == '\'') {                                            // a comment
            while(*t && *t != '\n') t++;
            continue;
        }
        for(c = i = 0; isxdigit((unsigned char)*t); i++, t++) c = c << 4 | (*t <= '9' ? *t - '0' : toupper(*t) - 'A' + 10);
        if(i == 0 || i > 8 || ((unsigned char)*t > ' ' && *t != '\'')) err = "Invalid hex word";
        else if(font == NULL) {                                     // the header: width, height, first character, how many
            bits = (c & 0xff) * ((c >> 8) & 0xff);
            words = (bits / 8 * (c >> 24) + 3) / 4;
            if(((c >> 16) & 0xff) < 0x20) err = "Can't define non-printing characters";
            else if(bits % 8) err = "Height x width not divisible by 8";
            else if(words == 0) err = "Not a font file";
            else if((font = GetMemoryNull((words + 1) * 4)) == NULL) err = "Not enough memory";
            else {
                dest = (uint32_t *)font;
                *dest++ = c;
            }
        } else if(words) {
            *dest++ = c;
            words--;
        }
    }
    FreeMemorySafe((void **)&text);
    if(err == NULL && font == NULL) err = "Not a font file";
    if(err) {
        if(font) FreeMemorySafe((void **)&font);
        error((char *)err);
    }
    TTFOff(LOADFONT_NBR);                                           // (a TrueType font that was #8)
    LoadedFontSet(font);
    LoadedFontRun = CurrentLinePtr != NULL;
}

/* OPTION PICOMITE: the PicoMite's LOAD file$ [, R] [, C], a program. Here the program in memory is always a file's, the
   last one that was run or edited, so LOAD makes the file that one, as RUN does, without starting it. With R it is
   RUN file$, at the prompt or in a program. C (leave the comments out) changes nothing. */
static void PicoLoad(void) {
    static char name[STRINGSIZE + 2];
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
static void PicoSave(void) {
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

void cmd_load(void) {
    char *p;

    p = checkstring(cmdline, "CONTEXT");                            // LOAD CONTEXT [KEEP]: the globals SAVE CONTEXT wrote
	if(p) {
        int keep = checkstring(p, "KEEP") != NULL;
        if(!keep) checkend(p);
        ThreadsNone();
        RestoreContext(keep);
        return;
    }
    p = checkstring(cmdline, "BMP");
	if(!p) p = checkstring(cmdline, "IMAGE");                       // (the PicoMite's name for it: file$ [, x, y])
	if(p) {
        LoadImage(p);
       return;
    }
    p = checkstring(cmdline, "JPG");
	if(p) {
		cmd_LoadJPGImage(p);
       return;
    }
    p = checkstring(cmdline, "GIF");
	if(p) {
        LoadGIF(p);
       return;
    }
    p = checkstring(cmdline, "PNG");
	if(p) {
        LoadPNG(p);
       return;
    }
    p = checkstring(cmdline, "FONT");
	if(p) {
        LoadFONT(p);
       return;
    }
	p = checkstring(cmdline, "DATA");
	if(p) {
	    int fnbr;
	    unsigned int nbr;
		static FILINFO fnod;
	    char *pp;
		getargs(&p,3,",");
		if(argc!=3)error("Syntax");
		if(!InitSDCard()) error((char *)FErrorMsg[20]);					// setup the SD card
		int pico = PicoFlavour() != PICO_NONE;                      // (the PicoMite's: the name and the address as given)
		uint32_t address = pico ? GetPokeAddr(argv[2]) : (GetPokeAddr(argv[2]) & 0b11111111111111111111111111111100);
		pp = getFstring(argv[0]);
		if(!pico && strchr(pp, '.') == NULL) strcat(pp, ".DAT");
		FSerror = f_stat(pp, &fnod);
		if(FSerror != FR_OK)error((char *)FErrorMsg[4]);
		if((fnod.fattrib & AM_DIR))error((char *)FErrorMsg[4]);
		uint32_t size=fnod.fsize;
		for(uint32_t i=address;i<address+size;i++)if(!POKERANGE(i)) error("Address");
	    fnbr = FindFreeFileNbr();
		if(!BasicFileOpen(pp, fnbr, FA_READ)) return;
		if(address & 3) nbr = FileDataOdd(fnbr, (char *)address, size, 0);
		else f_read(FileTable[fnbr].fptr,  (char *)address, size, &nbr);
		if(nbr!=size){ ForceFileClose(fnbr); error("File read error"); }
	    FileClose(fnbr);
	    return;
	}
	if(PicoFlavour() != PICO_NONE) {
		PicoLoad();
		return;
	}
	error("Syntax");
}



// search for a volume label, directory or file
// s$ = DIR$(fspec, DIR|FILE|ALL)       will return the first entry
// s$ = DIR$()                          will return the next
// If s$ is empty then no (more) files found
void fun_dir(void) {
    static DIR djd;
    char *p;
    static FILINFO fnod;
    static char pp[FF_MAX_LFN];
    static char drive = 'A';                                        // the drive listed: the SD card's state is A:'s only
    char q[FF_MAX_LFN]={0};
    int flag = -1;
    getargs(&ep, 3, ",");
    if(!(argc <= 3)) error("Syntax");

    if(argc == 3) {
        if(checkstring(argv[2], "DIR"))
            flag = AM_DIR;
        else if(checkstring(argv[2], "FILE"))
            flag = -1;
        else if(checkstring(argv[2], "ALL"))
            flag = 0;
        else
            error("Invalid flag specification");
    }


    if(argc != 0) {
        // this must be the first call eg:  DIR$("*.*", FILE)
        p = getFstring(argv[0]);
        dirflags = flag;                                            // (after it: a FUNCTION in it can use DIR$ too)
        SplitPath(p, q, pp);                                        // (checked: copied unchecked before, #22)
		if(pp[0]==0)strcpy(pp,"*");
		if(!InitSDCard()) error((char *)FErrorMsg[20]);					// setup the SD card
		fullpath(q);
		drive = toupper(fullpathname[1] == ':' ? fullpathname[0] : filepath[0]);
        if(pp[0]==0)strcpy(pp,"*");
        djd.pat = pp;
        if(!InitSDCard()) return;                                   // setup the SD card
        FSerror = f_opendir(&djd, fullpathname);
        ErrorCheck(0);
    }
        if(drive != 'C' && (disk_status(0) & STA_NOINIT)){           // (on C: it said "SD card not found" with no card)
           f_closedir(&djd);
            error("SD card not found");
        }
        if(dirflags == AM_DIR){
            for (;;) {
                FSerror = f_readdir(&djd, &fnod);		// Get a directory item
                if (FSerror != FR_OK || !fnod.fname[0]) break;	// Terminate if any error or end of directory
                if (pattern_matching(pp, fnod.fname, 0, 0) && (fnod.fattrib & AM_DIR) && !(fnod.fattrib & AM_SYS)) break;		// Test for the file name
            }
        }
        else if(dirflags == -1){
            for (;;) {
                FSerror = f_readdir(&djd, &fnod);		// Get a directory item
                if (FSerror != FR_OK || !fnod.fname[0]) break;	// Terminate if any error or end of directory
                if (pattern_matching(pp, fnod.fname, 0, 0) && !(fnod.fattrib & AM_DIR)&& !(fnod.fattrib & AM_SYS)) break;		// Test for the file name
            }
        }
        else {
            for (;;) {
                FSerror = f_readdir(&djd, &fnod);		// Get a directory item
                if (FSerror != FR_OK || !fnod.fname[0]) break;	// Terminate if any error or end of directory
                if (pattern_matching(pp, fnod.fname, 0, 0) && !(fnod.fattrib & AM_SYS)) break;		// Test for the file name
            }
        }

    if (FSerror != FR_OK || !fnod.fname[0])f_closedir(&djd);
    sret = GetTempStrMemory();                                    // this will last for the life of the command
    strcpy(sret, fnod.fname);
    CtoM(sret);                                                     // convert to a MMBasic style string
    targ = T_STR;
}
// q (FF_MAX_LFN) = the absolute path p names (MKDIR, RMDIR, COPY's destination...); "" if too long and errors do not
// abort. p was copied into q unchecked (Gerad's review C2, #22).
void getfullpath(char *p, char *q){
	int j;
    if(strlen(p) >= FF_MAX_LFN) { q[0] = 0; PathTooLong(0); return; }
    strcpy(q,p);
    for(j=0;j<strlen(q);j++)if(q[j]=='\\')q[j]='/';  //allow backslash for the DOS oldies
    if(!fullpath(q)) { q[0] = 0; return; }
    strcpy(q,fullpathname);
}

// a path as FatFs takes it, with its drive always given: the drive it names, or the current one ("C:/dir/name")
void DrivePath(char *out) {
    if(out[1] != ':') {
        memmove(out + 2, out, strlen(out) + 1);
        out[0] = filepath[0];
        out[1] = ':';
    }
}

// "dir/pattern" split (the directory is optional): the directory as FatFs's path, with its drive, and the pattern
static void SplitPattern(char *p, char *dir, char *pat) {
    char d[FF_MAX_LFN] = {0};
    char *s = strrchr(p, '/');
    if(s == NULL && p[0] && p[1] == ':') s = p + 1;                 // ("C:*.BAS")
    dir[0] = pat[0] = 0;
    if(s != NULL) {
        if(s - p >= FF_MAX_LFN - 1 || strlen(s + 1) >= FF_MAX_LFN) { PathTooLong(0); return; }   // (unchecked: #22)
        memcpy(d, p, s - p);
        if(d[0] == 0 || (d[1] == ':' && d[2] == 0)) strcat(d, "/"); // the root, of this drive or of the one named
        strcpy(pat, s + 1);
    } else {
        if(strlen(p) >= FF_MAX_LFN) { PathTooLong(1); return; }
        strcpy(pat, p);
    }
    getfullpath(d, dir);
    DrivePath(dir);
    if(pat[0] == 0) strcpy(pat, "*");
}

// is the FatFs path a directory (a root is)
static int IsDir(char *path) {
    DIR dj;
    if(f_opendir(&dj, path) != FR_OK) return false;
    f_closedir(&dj);
    return true;
}

// one file copied, through buff (len bytes)
static void CopyOneFile(char *from, char *to, char *buff, int len, DWORD *map) {
    unsigned int nbr = 0, bw;
    int fnbr1, fnbr2;
    fnbr1 = FindFreeFileNbr();
    if(!BasicFileOpen(from, fnbr1, FA_READ)) return;
    /* The source's cluster map (FatFs fast seek): its reads then need nothing from the FAT, and FatFs's one FAT window
       stays on the copy's own entries. Without it the window went back and forth at each cluster, writing the copy's
       FAT sector (in both FATs) and reading the source's (12 Dec 2026, the SDIO rig: 32 MB took 17.9 s). A file in
       more pieces than the map holds is read the usual way. */
    if(map) {
        FIL *f = FileTable[fnbr1].fptr;
        map[0] = 256;
        f->cltbl = map;
        if(f_lseek(f, CREATE_LINKMAP) != FR_OK) f->cltbl = NULL;
    }
    fnbr2 = FindFreeFileNbr();
    if(!BasicFileOpen(to, fnbr2, FA_WRITE | FA_CREATE_ALWAYS)) {
        FileClose(fnbr1);
        return;
    }
    while(!f_eof(FileTable[fnbr1].fptr)) {
        FSerror = f_read(FileTable[fnbr1].fptr, buff, len, &nbr);
        ErrorCheck(fnbr1);
        FSerror = f_write(FileTable[fnbr2].fptr, buff, nbr, &bw);
        ErrorCheck(fnbr2);
        routinechecks(1);
    }
    FileClose(fnbr1);
    FileClose(fnbr2);
}

// COPY from$ TO to$: from$ may hold wildcards (at the prompt), when to$ is a directory; to$ ending in / is a
// directory the file keeps its name in.  Either drive to either (the PicoMite's, both drives being FatFs here).
void cmd_copy(void){
	char ss[2];														// this will be used to split up the argument line
	char *fromfile, *tofile;
	ss[0] = tokenTO;
	ss[1] = 0;
	/* 32 KB from the heap when there is room, 4 KB if not: a card moves many sectors in one command far faster than
	   eight at a time (12 Dec 2026, card to card on the SDIO rig: 32 MB took 17.2 s in 4 KB pieces). */
	int blen = 32768;
	char *buff = GetTempMemoryNull(blen);
	if(buff == NULL) buff = GetTempMemory(blen = 4096);
	DWORD *map = GetTempMemoryNull(256 * sizeof(DWORD));           // (CopyOneFile: NULL does without)
	char a[FF_MAX_LFN] = {0}, b[FF_MAX_LFN] = {0};
	getargs(&cmdline,3,ss);
	if(argc!=3)error("Syntax");
	fromfile = getFstring(argv[0]);
	tofile = getFstring(argv[2]);
	for(char *t = fromfile; *t; t++) if(*t == '\\') *t = '/';
	for(char *t = tofile; *t; t++) if(*t == '\\') *t = '/';
	if(!InitSDCard()) error((char *)FErrorMsg[20]);
	if(strchr(fromfile, '*') || strchr(fromfile, '?')) {           // a bulk copy
		char dir[FF_MAX_LFN] = {0}, pat[FF_MAX_LFN] = {0}, todir[FF_MAX_LFN] = {0};
		DIR djd;
		FILINFO fnod;
		if(CurrentLinePtr) error("Invalid in a program");
		SplitPattern(fromfile, dir, pat);
		getfullpath(tofile, todir);
		DrivePath(todir);
		if(!IsDir(todir)) error("$ not a directory", tofile);
		if(strcasecmp(dir, todir) == 0) error("Source and destination are the same");
		mymemset(&djd, 0, sizeof(DIR));
		mymemset(&fnod, 0, sizeof(FILINFO));
		FSerror = f_findfirst(&djd, &fnod, dir, pat);
		ErrorCheck(0);
		while(FSerror == FR_OK && fnod.fname[0]) {
			if(!(fnod.fattrib & (AM_SYS | AM_HID | AM_DIR))) {
				MMPrintString("Copying ");
				MMPrintString(fnod.fname);
				PRet();
				if(JoinName(a, dir, fnod.fname) && JoinName(b, todir, fnod.fname))   // (unchecked: a deep folder's
					CopyOneFile(a, b, buff, blen, map);                             // long name overran them, #22)
			}
			FSerror = f_findnext(&djd, &fnod);
		}
		f_closedir(&djd);
		return;
	}
	if(tofile[0] && tofile[strlen(tofile) - 1] == '/') {           // into a directory, under its own name
		char *name = strrchr(fromfile, '/');
		name = (name != NULL) ? name + 1 : (fromfile[0] && fromfile[1] == ':') ? fromfile + 2 : fromfile;
		if(*name == 0) error("No filename specified");
		getfullpath(tofile, b);
		DrivePath(b);
		if(!IsDir(b)) error("$ not a directory", tofile);
		JoinName(b, b, name);                                       // (checked: the name was up to 255, #22)
	} else {
		getfullfilepath(tofile, b);
		DrivePath(b);
	}
	getfullfilepath(fromfile, a);
	DrivePath(a);
	if(strcasecmp(a, b) == 0) error("Source and destination are the same");
	CopyOneFile(fromfile, b, buff, blen, map);
}

void cmd_mkdir(void) {
    char *p;
    char q[FF_MAX_LFN]={0};
    p = getFstring(cmdline);                                        // get the directory name and convert to a standard C string
    getfullpath(p,q);
    if(!InitSDCard()) return;
    FSerror = f_mkdir(q);
    ErrorCheck(0);
}



void cmd_rmdir(void){
    char *p;
    char q[FF_MAX_LFN]={0};
    p = getFstring(cmdline);                                        // get the directory name and convert to a standard C string
    getfullpath(p,q);
    if(!InitSDCard()) return;
    FSerror = f_unlink(q);
    ErrorCheck(0);
}

void rmSubstr(char *str, const char *toRemove)
{
    size_t length = strlen(toRemove);
    char *found,
         *next = strstr(str, toRemove);

    for (size_t bytesRemoved = 0; (found = next); bytesRemoved += length)
    {
        char *rest = found + length;
        next = strstr(rest, toRemove);
        memmove(found - bytesRemoved,
                rest,
                next ? next - rest: strlen(rest) + 1);
    }
}
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <sys/stat.h>
int resolve_path(char *path,char *result,char *pos)
{
    if (*path == '/') {
	*result = '/';
	pos = result+1;
	path++;
    }
    *pos = 0;
    if (!*path) return 0;
    while (1) {
	char *slash;
	struct stat st;
	st.st_mode=0;
	slash = *path ? strchr(path,'/') : NULL;
	if (slash) *slash = 0;
	if (!path[0] || (path[0] == '.' &&
	  (!path[1] || (path[1] == '.' && !path[2])))) {
	    pos--;
	    if (pos != result && path[0] && path[1]) {
		/* "..": back to the '/' before, but never above a drive's root ("X:"): from "A:/" it ran below result,
		   and wrote to the first '/' it met there (CHDIR ".." at the root, OPEN "../x") */
		char *root = (result[0] && result[1] == ':') ? result + 2 : result;
		while (pos > root && *--pos != '/');
		if (pos < root) pos = root;
	    }
	}
	else {
	    strcpy(pos,path);
//	    if (lstat(result,&st) < 0) return -1;
	    if (S_ISLNK(st.st_mode)) {
		char buf[PATH_MAX];
//		if (readlink(result,buf,sizeof(buf)) < 0) return -1;
		*pos = 0;
		if (slash) {
		    *slash = '/';
		    strcat(buf,slash);
		}
		strcpy(path,buf);
		if (*path == '/') result[1] = 0;
		pos = strchr(result,0);
		continue;
	    }
	    pos = strchr(result,0);
	}
	if (slash) {
	    *pos++ = '/';
	    path = slash+1;
	}
	*pos = 0;
	if (!slash) break;
    }
    return 0;
}
// the drive a path names (A: the SD card, C: a USB flash drive; 0: and B: are A:), or else the current one (filepath's).
// B: is the PicoMite's name for its SD card (A: is its flash), so PicoMite programs reach the card by either (19 Oct).
char PathDrive(const char *p) {
    char d = filepath[0];
    if(p[0] && p[1] == ':') {
        d = toupper(p[0]);
        if(d == '0' || d == 'B') d = 'A';
        if(d != 'A' && d != 'C') error("Invalid drive");
    }
    return d;
}

// each drive's current directory while the other drive is current
static char DrivePaths[2][FF_MAX_LFN] = { "A:/", "C:/" };

// drive d's current directory, "A:/DIR" (A: or C:; FM's panels start there)
const char *DriveDir(char d) {
    return (d == filepath[0]) ? filepath : DrivePaths[d == 'C'];
}

/* The current drive's letter for MM.INFO(DRIVE), CWD$ and FILES' first line: with OPTION PICOMITE the one that DRIVE or
   CHDIR was given, as B: (a PicoMite's SD card) and A: (its flash) are one card here. */
static char DriveB;
char DriveShown(void) { return filepath[0] == 'A' && DriveB && PicoFlavour() != PICO_NONE ? 'B' : filepath[0]; }

// the current drive made d (A or C), with the directory it had (the PicoMite's DRIVE)
void SetDrive(char d) {
    char old[FF_MAX_LFN];
    if(d == 'A' || d == 'B') DriveB = d == 'B';
    if(d == 'B') d = 'A';                                           // (the PicoMite's name for the SD card)
    if(d != 'A' && d != 'C') error("Invalid drive");
    if(d == filepath[0]) return;
    if(d == 'C' && !usb_msc_is_mounted()) error((char *)FErrorMsg[21]);
    if(d == 'A' && !MDD_SDSPI_CardDetectState()) error((char *)FErrorMsg[20]);
    strcpy(old, filepath);
    strcpy(DrivePaths[old[0] == 'C'], old);
    strcpy(filepath, DrivePaths[d == 'C']);
    if(!InitSDCard()) {
        strcpy(filepath, old);
        DriveCurrent();
        return;
    }
    if(f_chdir(&filepath[2]) != FR_OK) {                            // (that directory has gone: the drive's root)
        filepath[3] = 0;
        f_chdir("/");
    }
}

// DRIVE "A:" | "B:" | "C:": the SD card (A: or B:) or a USB flash drive
void cmd_drive(void) {
    char *p = getFstring(cmdline);
    if(strlen(p) != 2 || p[1] != ':') error("Invalid drive");
    SetDrive(toupper(p[0]));
}

// FatFs's current drive back to filepath's (after a path on the other drive was looked at)
void DriveCurrent(void) {
    f_chdrive(filepath[0] == 'C' ? "C:" : "A:");
}

/* File names and paths. The path buffers are char[FF_MAX_LFN] (128 bytes), so a path, with its drive, may have
   FF_MAX_LFN - 1 = 127 characters, as a name may: FatFs gives back names of up to 127 (FF_LFN_BUF), and BASIC strings
   hold 255. Every split and join below checks before it copies. They did not (Gerad's review of the PicoMite's V7.00.00
   code, C1, C2, C3 and C11, and issue #22): a long name, or a long current directory and a relative name, ran over the
   stack or over filepath, fullpathname and the globals after them, and the buffers, of 127 bytes then, held a
   127-character name from a PC but not its zero. */
_Static_assert(FF_MAX_LFN == 128, "the messages below give 127 characters");

/* A name or path too long for the path buffers: a file error like FatFs's (ErrorThrow), so where file errors do not
   stop the program (TFTP, the file manager, FileTry) it is recorded and the caller gives up: 0 is returned. */
int PathTooLong(int name) {
    MMerrno = FileErrorNo(FR_INVALID_NAME);
    FSerror = FR_INVALID_NAME;
    MMErrMsg = name ? "Filename > 127 characters" : "Pathname > 127 characters";
    if(OptionFileErrorAbort) error(MMErrMsg);
    return 0;
}

/* The absolute path that p names, resolved (".." and "."), into rp (STRINGSIZE): "X:/dir/name", or "X:/" for a root.
   p has its drive taken off already: drv is the drive, and p is absolute ("/...") or relative to the current directory
   (filepath, on the current drive). p is taken apart. The current directory and p are checked against rp before they
   are joined, and the resolved path against the path buffers: 0 (PathTooLong) if either does not fit. For fullpath,
   CHDIR and MM.INFO(EXISTS DIR), which had the same unchecked 20 lines each. */
int PathResolve(char *p, char drv, char *rp) {
    int lead = (*p == '/') ? 2 : strlen(filepath) + 1;
    if(lead + strlen(p) >= STRINGSIZE) return PathTooLong(0);
    if(*p == '/') {                                                 // absolute
        rp[0] = drv; rp[1] = ':'; rp[2] = 0;
        strcat(rp, p);
    } else {                                                        // relative to the current directory
        strcpy(rp, filepath);
        if(rp[strlen(rp) - 1] != '/') strcat(rp, "/");
        strcat(rp, p);
    }
    char *t = GetTempStrMemory();                                   // (resolve_path takes its input apart)
    strcpy(t, rp);
    resolve_path(t, rp, rp);
    ClearSpecificTempMemory(t);
    if(rp[1] == ':' && rp[2] == 0) strcat(rp, "/");                 // a root
    if(strlen(rp) >= FF_MAX_LFN) return PathTooLong(0);             // (resolved first: ".." may make a long path fit)
    return 1;
}

/* fullpath with its two buffers (STRINGSIZE each) */
static int FullPathIn(char *q, char *p, char *rp){
	int i;
	if(strlen(q) >= STRINGSIZE) return PathTooLong(0);
	strcpy(p,q);
	mymemset(fullpathname,0,sizeof(fullpathname));
	strcpy(fullpathname,filepath);
    for(i=0;i<strlen(p);i++)if(p[i]=='\\')p[i]='/';  //allow backslash for the DOS oldies
    if(strcmp(p,".")==0 || strlen(p)==0){
    	memmove(fullpathname, &fullpathname[2],strlen(fullpathname));
    	return 1; //nothing to do
    }
    char drv = PathDrive(p);
    if(p[1]==':'){ //modify the requested path so that if the disk is specified the pathname is absolute and starts with /
    	if(p[2]=='/')p+=2;
    	else {
    		p[1]='/';
    		p++;
    	}
    }
    if(!PathResolve(p, drv, rp)) return 0;
	strcpy(fullpathname,rp); //store this back to the filepath variable
	if(fullpathname[0] == filepath[0])                              // on the current drive: FatFs's current drive (InitSDCard)
		memmove(fullpathname, &fullpathname[2],strlen(fullpathname));
	return 1;
}

/* fullpathname = the absolute path q names, without its drive when that is the current one. The path with its drive
   has at most FF_MAX_LFN - 1 characters, so DrivePath can put the drive back in a path buffer. 0 if too long.
   The buffers are given back here, and PathResolve's there, not left for the end of the command: a file that the TFTP
   server opens belongs to no command, and with the prompt idle each one kept 768 bytes. About 255 transfers used up
   the internal memory ("Not enough internal memory", Peter, 29 December 2026). */
int fullpath(char *q){
	char *p=GetTempStrMemory();
	char *rp=GetTempStrMemory();
	int ok = FullPathIn(q, p, rp);
	ClearSpecificTempMemory(rp);
	ClearSpecificTempMemory(p);
	return ok;
}

/* p split into its directory, into dir, and its name, into name, both FF_MAX_LFN buffers, "\" taken as "/": "name",
   "dir/name", "/name" (the root of the current drive) or "X:/dir/name". Both are checked before anything is copied:
   0 (PathTooLong) if either is too long. It was copied unchecked in DIR$, FILES, getfullfilepath, BasicFileOpen, three
   MM.INFO functions and the web server's names. */
int SplitPath(const char *p, char *dir, char *name) {
    int i = strlen(p) - 1;
    if(i < 0) i = 0;                                                // (an empty name: it read the byte before it)
    while(i > 0 && !(p[i] == 92 || p[i] == 47)) i--;
    dir[0] = 0;
    if(i > 0) {
        if(i >= FF_MAX_LFN) return PathTooLong(0);
        memcpy(dir, p, i);
        dir[i] = 0;
        for(int j = 0; j < i; j++) if(dir[j] == '\\') dir[j] = '/'; //allow backslash for the DOS oldies
        i++;
    }
    if(strlen(&p[i]) >= FF_MAX_LFN) return PathTooLong(1);
    strcpy(name, &p[i]);
    if((name[0] == 47 || name[0] == 92) && i == 0) {                // "/name": the current drive's root
        memmove(name, name + 1, strlen(name));
        dir[0] = filepath[0]; dir[1] = ':'; dir[2] = '/'; dir[3] = 0;
    }
    return 1;
}

/* out (FF_MAX_LFN) = dir + "/" + name, checked: 0 (PathTooLong) if it does not fit. dir has its drive, or is on the
   current drive and will have it added (DrivePath): two characters are kept for it. */
int JoinName(char *out, const char *dir, const char *name) {
    int n = strlen(dir), slash = (n == 0 || dir[n - 1] != '/');
    if((dir[0] && dir[1] == ':' ? 0 : 2) + n + slash + strlen(name) >= FF_MAX_LFN) return PathTooLong(0);
    if(out != dir) strcpy(out, dir);
    if(slash) strcat(out, "/");
    strcat(out, name);
    return 1;
}

// out (FF_MAX_LFN) = the whole path of name in directory dir (SplitPath's two): fullpath(dir) joined to name
int JoinPath(char *dir, const char *name, char *out) {
    if(!fullpath(dir)) return 0;
    return JoinName(out, fullpathname, name);
}
void cmd_chdir(void){
	int i;
    char *p;
    char rp[STRINGSIZE],oldfilepath[STRINGSIZE];
    p = strupr(getFstring(cmdline));  // get the directory name and convert to a standard C string
    for(i=0;i<strlen(p);i++)if(p[i]=='\\')p[i]='/';  //allow backslash for the DOS oldies
    if(strcmp(p,".")==0)return; //nothing to do
    if(strlen(p)==0)return;//nothing to do
    strcpy(oldfilepath,filepath); //save the path in case the change of directory fails
    char drv = PathDrive(p);                                        // (A: or C:)
    if(drv == 'C' && !usb_msc_is_mounted()) error((char *)FErrorMsg[21]);   // (before the path changes)
    if(p[1]==':'){ //modify the requested path so that if the disk is specified the pathname is absolute and starts with /
    	if(drv == 'A') DriveB = p[0] == 'B';                        // (DriveShown)
    	if(p[2]=='/')p+=2;
    	else {
    		p[1]='/';
    		p++;
    	}
    }
    // resolved and checked first: the unresolved path went into filepath unchecked, a long one over the next globals
    // (the tokeniser's pointer table among them), and the current path and p together overran rp (Gerad C3, #22)
    if(!PathResolve(p, drv, rp)) return;
	strcpy(filepath,rp); //store this back to the filepath variable
    if(!InitSDCard()) { //If no disk restore the old path and return
    	strcpy(filepath,oldfilepath);
    	DriveCurrent();
    	return;
    }
	FSerror = f_chdir(&filepath[2]); //finally change directory always using an absolute pathname
	if(FSerror) {                                                   // if it didn't work restore the original path
		strcpy(filepath,oldfilepath);
		DriveCurrent();
	} else if(filepath[0] != oldfilepath[0])                        // (another drive: the old one keeps its directory)
		strcpy(DrivePaths[oldfilepath[0] == 'C'], oldfilepath);
	ErrorCheck(0); // error if the pathname was invalid

}


void fun_cwd(void) {
    sret = GetTempStrMemory();                                    // this will last for the life of the command
	strcpy(sret,filepath);
    {   // the names as the card has them (f_getcwd), as the PicoMite gives them: CHDIR keeps filepath in capitals
        char b[STRINGSIZE];
        if(f_getcwd(b, sizeof(b)) == FR_OK && toupper(b[0]) == toupper(filepath[0]) && b[1] == ':' && strlen(b) <= MAXSTRLEN)
            strcpy(sret, b);
    }
    sret[0] = DriveShown();
    sret = CtoM(sret);
    targ = T_STR;
}

// q (FF_MAX_LFN) = the whole path of file p, checked (SplitPath, JoinPath); "" if too long and errors do not abort
void getfullfilepath(char *p, char *q){
    char pp[FF_MAX_LFN] = {0};
    if(!SplitPath(p, q, pp) || !JoinPath(q, pp, q)) q[0] = 0;
}

// KILL file$, or at the prompt KILL pattern$ [, ALL]: each file the pattern matches is deleted after a Y/N, or with
// ALL after one for them all (the PicoMite's)
void cmd_kill(void){
    char q[FF_MAX_LFN]={0};
    getargs(&cmdline, 3, ",");
    if(argc != 1 && argc != 3) error("Syntax");
    char *p = getFstring(argv[0]);
    for(char *t = p; *t; t++) if(*t == '\\') *t = '/';
    if(!InitSDCard()) error((char *)FErrorMsg[20]);
    if(strchr(p, '*') || strchr(p, '?')) {
        char dir[FF_MAX_LFN] = {0}, pat[FF_MAX_LFN] = {0};
        DIR djd;
        FILINFO fnod;
        int all = 0, k = 'Y';
        if(argc == 3) {
            if(!checkstring(argv[2], "ALL")) error("Syntax");
            all = 1;
        }
        if(CurrentLinePtr) error("Invalid in a program");
        SplitPattern(p, dir, pat);
        if(all) {
            MMPrintString("Deleting "); MMPrintString(pat); MMPrintString(" from "); MMPrintString(dir);
            MMPrintString("\r\nAre you sure ? (Y/N) ");
            do k = toupper(MMInkey()); while(k != 'Y' && k != 'N');
            putConsole(k);
            PRet();
            if(k == 'N') return;
        }
        mymemset(&djd, 0, sizeof(DIR));
        mymemset(&fnod, 0, sizeof(FILINFO));
        FSerror = f_findfirst(&djd, &fnod, dir, pat);
        ErrorCheck(0);
        while(FSerror == FR_OK && fnod.fname[0]) {
            if(!(fnod.fattrib & (AM_SYS | AM_HID | AM_DIR))) {
                MMPrintString("Deleting ");
                MMPrintString(fnod.fname);
                if(!all) {
                    MMPrintString(" ? (Y/N) ");
                    do k = toupper(MMInkey()); while(k != 'Y' && k != 'N');
                    putConsole(k);
                }
                PRet();
                if(k == 'Y' && JoinName(q, dir, fnod.fname)) {      // (checked: a deep folder's long name, #22)
                    FSerror = f_unlink(q);
                    if(FSerror) f_closedir(&djd);
                    ErrorCheck(0);
                }
            }
            FSerror = f_findnext(&djd, &fnod);
        }
        f_closedir(&djd);
        docheck=1;
        return;
    }
    getfullfilepath(p,q);
    FSerror = f_unlink(q);
    ErrorCheck(0);
    docheck=1;
}



void cmd_seek(void) {
    int fnbr, idx;
    getargs(&cmdline, 5, ",");
    if(argc != 3) error("Syntax");
    if(*argv[0] == '#') argv[0]++;
    fnbr = getinteger(argv[0]);
    if(fnbr < 1 || fnbr > MAXOPENFILES || FileTable[fnbr].com <= MAXCOMPORTS) error("File number");
    if(FileTable[fnbr].com == 0) error("File number #% is not open", fnbr);
    if(!InitSDCard()) return;
    idx = getint(argv[2],1,0x7FFFFFFF) - 1;
    if(idx < 0) idx = 0;
        FSerror = f_lseek(FileTable[fnbr].fptr,idx);
        ErrorCheck(fnbr);

}


void cmd_name(void) {
    char *old, *new, ss[2];
    ss[0] = tokenAS;                                                // this will be used to split up the argument line
    ss[1] = 0;
    char qold[FF_MAX_LFN]={0};
    char qnew[FF_MAX_LFN]={0};
    {                                                               // start a new block
        getargs(&cmdline, 3, ss);                                   // getargs macro must be the first executable stmt in a block
        if(argc != 3) error("Syntax");
        old = getFstring(argv[0]);                                  // get the old name
        getfullfilepath(old,qold);
        new = getFstring(argv[2]);                                  // get the new name
        getfullfilepath(new,qnew);
        DrivePath(qold);
        DrivePath(qnew);
        if(qold[0] != qnew[0]) error("Cannot rename across drives");    // (FatFs would rename on the old one's)
        if(!InitSDCard()) return;
        FSerror = f_rename(qold, qnew);
        ErrorCheck(0);
    }
}


int BMPfnbr;                                                        // the file LOAD BMP reads (BmpDecoder.c)
bool (*linecallback)(int *imagewidth, int *imageheight, uint32_t *linedata, int *linenumber) = NULL;
// LOAD BMP file$ [, x] [, y] [, mode] [, xoffset] [, yoffset]: the image with its top left at x, y, from xoffset,
// yoffset of it (the PicoMite's LOAD IMAGE arguments).  The PicoMite's mode chooses a dither for its few-colour
// displays; the CMM2 draws in the page's colour depth and does not dither, so mode is checked and not used.
void LoadImage(char *p) {
	int xOrigin = 0, yOrigin = 0, xRead = 0, yRead = 0;
	getargs(&p, 11, ",");                                           // this MUST be the first executable line in the function
	if(argc == 0) error("Argument count");
	if(!InitSDCard()) return;
	p = getFstring(argv[0]);                                        // get the file name
	int maxH=PageTable[WritePage].ymax;
	if(argc >= 3 && *argv[2]) xOrigin = getinteger(argv[2]);        // get the x origin (optional) argument
	if(argc >= 5 && *argv[4]) {
		yOrigin = getinteger(argv[4]);                              // get the y origin (optional) argument
		if(optiony) yOrigin=maxH-1-yOrigin;
	}
	if(argc >= 7 && *argv[6]) getint(argv[6], -1, 7);              // the PicoMite's dither mode
	if(argc >= 9 && *argv[8]) xRead = getint(argv[8], 0, 3839);
	if(argc >= 11 && *argv[10]) yRead = getint(argv[10], 0, 2159);
	// open the file
	if(strchr(p, '.') == NULL) strcat(p, ".BMP");
	BMPfnbr = FindFreeFileNbr();
	if(!BasicFileOpen(p, BMPfnbr, FA_READ)) return;
	int savey=optiony;
	optiony=0;
	ReadAndDisplayBMP(BMPfnbr, -1, xRead, yRead, xOrigin, yOrigin);
	optiony=savey;
	FileClose(BMPfnbr);
}
// LOAD PNG file$ [, x [, y [, t [, cutoff [, ximage [, yimage]]]]]]: decoded a row at a time (the PicoMite's streaming
// decoder) and drawn through DrawBuffer as RGBA, so the 12-bit pages get the alpha. t is the CMM2's: 0 opaque, 1 the
// default cut, 2-15 the cut t * 16 (pixels with less alpha are not drawn); cutoff, 1-254, sets the cut itself; ximage
// and yimage are the first column and row of the image shown (both the PicoMite's). The image is clipped to the page.
// With OPTION PICOMITE t and cutoff are the PicoMite's: a pixel whose alpha is cutoff (20) or less is drawn in colour t
// (0 to 15, the 4-bit depth's colours; 0 if left out), or with t -1 not drawn; the others are drawn opaque.
typedef struct {
	int x, y, x0, x1, yOffset, maxH, flags;
	int pico, cut, tcol;                                            // (OPTION PICOMITE's t and cutoff: tcol RGB, or -1)
	unsigned char *out;                                             // (its row, made from the decoder's)
} s_pngdraw;
static int pngdrawrow(void *v, unsigned y, const unsigned char *rgba)
{
	s_pngdraw *c = (s_pngdraw *)v;
	int sy = c->y + (int)y - c->yOffset;
	routinechecks(1);                                               // (keeps sound playing during a large image)
	if (sy >= c->maxH)
		return 0;                                                   // below the page: stop decoding
	if ((int)y < c->yOffset || sy < 0)
		return 1;
	rgba += c->x0 * 4;
	if(c->pico) {                                                   // (into a row of its own: the decoder reads this one again,
		unsigned char *o = c->out;                                  // for the next row's filter)
		for(int x = c->x0; x < c->x1; x++, rgba += 4, o += 4) {
			if(rgba[3] > c->cut) { o[0] = rgba[0]; o[1] = rgba[1]; o[2] = rgba[2]; o[3] = 255; }
			else if(c->tcol < 0) o[3] = 0;
			else { o[0] = c->tcol >> 16; o[1] = c->tcol >> 8; o[2] = c->tcol; o[3] = 255; }
		}
		rgba = c->out;
	}
	DrawBuffer(c->x, sy, c->x + c->x1 - c->x0 - 1, sy, (char *)rgba, c->flags);
	return 1;
}
void LoadPNG(char *p) {
	int xOrigin, yOrigin, w, h, transparent = 0, force = 0, xOffset = 0, yOffset = 0;
	int maxW = PageTable[WritePage].xmax;
	int maxH = PageTable[WritePage].ymax;
	upng_t *upng;
	s_pngdraw c;
	// get the command line arguments
	getargs(&p, 13, ",");                                           // this MUST be the first executable line in the function
	if(argc == 0) error("Argument count");
	if(!InitSDCard()) return;

	p = getFstring(argv[0]);                                        // get the file name

	xOrigin = yOrigin = 0;
	if(argc >= 3 && *argv[2]) xOrigin = getinteger(argv[2]);        // get the x origin (optional) argument
	if(argc >= 5 && *argv[4]){
		yOrigin = getinteger(argv[4]);                              // get the y origin (optional) argument
		if(optiony) yOrigin=maxH-1-yOrigin;
	}
	c.pico = PicoFlavour() != PICO_NONE;
	if(c.pico) {                                                    // OPTION PICOMITE: the PicoMite's t and cutoff (above); every
		int t = 0;                                                  // pixel is then opaque or alpha 0, which the cut leaves out
		if(argc >= 7 && *argv[6]) t = getint(argv[6], -1, 15);
		c.tcol = t < 0 ? -1 : (Rgb121Colours[t] & 0xFFFFFF);
		c.cut = (argc >= 9 && *argv[8]) ? getint(argv[8], 1, 254) : 20;
		transparent = 4;
		force = 0x80;
	} else {
		if(argc >= 7 && *argv[6]) transparent=getint(argv[6],0,15);
		if(transparent){
			force=transparent<<4;                                   // (t = 1 too: an alpha below 16 is cut; it cut nothing)
			transparent=4;
		}
		if(argc >= 9 && *argv[8]) { force = getint(argv[8], 1, 254) & 0xF0; transparent = 4; }   // the cut itself (DrawBuffer takes its top four bits)
	}
	if(argc >= 11 && *argv[10]) xOffset = getinteger(argv[10]);      // the first image column shown
	if(argc >= 13 && *argv[12]) yOffset = getinteger(argv[12]);      // the first image row shown
	if(xOffset < 0 || yOffset < 0) error("Offset below 0");
	// open the file
	if(strchr(p, '.') == NULL) strcat(p, ".PNG");
	upng = upng_new_from_file(p);
	if(upng == NULL) return;
	upng_header(upng);
	upng_error_check(upng);                                         // (frees the decoder and reports, as "Invalid format" did)
	w = upng_get_width(upng);
	h = upng_get_height(upng);
	if(xOffset >= w || yOffset >= h){
		upng_free(upng);
		error("Offset outside the image");
	}
	// the image columns that land on the page: from xOffset, or further right when x is negative
	c.x0 = xOffset + (xOrigin < 0 ? -xOrigin : 0);
	c.x1 = (xOrigin + w - xOffset > maxW) ? xOffset + maxW - xOrigin : w;
	c.x = xOrigin < 0 ? 0 : xOrigin;
	c.y = yOrigin;
	c.yOffset = yOffset;
	c.maxH = maxH;
	c.flags = 3 | transparent | force;
	c.out = c.pico ? GetTempMemory((c.x1 > c.x0 ? c.x1 - c.x0 : 1) * 4) : NULL;
	int savey=optiony;
	optiony=0;
	if(c.x1 > c.x0 && c.x < maxW) {
		upng_decode_rows(upng, pngdrawrow, &c);
		optiony=savey;
		upng_error_check(upng);
	}
	optiony=savey;
	upng_free(upng);
	clearrepeat();
}
#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif
static uint g_nInFileSize;
static uint g_nInFileOfs;
static int jpgfnbr;
// Dithering modes - bit layout: [method(bit2)][format(bits 1-0)]
// Bit 2: 0=Floyd-Steinberg, 1=Atkinson
// Bits 1-0: 00=RGB121, 01=RGB222, 10=RGB332, 11=reserved for RGB565
#define DITHER_NONE -1
#define DITHER_FS_RGB121 0       // 0b000
#define DITHER_FS_RGB222 1       // 0b001
#define DITHER_FS_RGB332 2       // 0b010
#define DITHER_ATKINSON_RGB121 4 // 0b100
#define DITHER_ATKINSON_RGB222 5 // 0b101
#define DITHER_ATKINSON_RGB332 6 // 0b110

// Extract mode components
#define DITHER_METHOD(mode) ((mode) >> 2)  // 0=Floyd-Steinberg, 1=Atkinson
#define DITHER_FORMAT(mode) ((mode) & 0x3) // 0=RGB121, 1=RGB222, 2=RGB332, 3=RGB565

// Format identifiers
#define FORMAT_RGB121 0
#define FORMAT_RGB222 1
#define FORMAT_RGB332 2
#define FORMAT_RGB565 3

// Convert RGB888 to RGB121 with dithering
uint8_t rgb888_to_rgb121_dither(int16_t r, int16_t g, int16_t b)
{
    r = (r < 0) ? 0 : (r > 255) ? 255
                                : r;
    g = (g < 0) ? 0 : (g > 255) ? 255
                                : g;
    b = (b < 0) ? 0 : (b > 255) ? 255
                                : b;
    uint8_t r1 = (r >= 128) ? 1 : 0;
    uint8_t g2 = (g * 3 + 127) / 255;
    uint8_t b1 = (b >= 128) ? 1 : 0;
    return (r1 << 3) | (g2 << 1) | b1;
}

// Convert RGB888 to RGB222 with dithering
uint8_t rgb888_to_rgb222_dither(int16_t r, int16_t g, int16_t b)
{
    r = (r < 0) ? 0 : (r > 255) ? 255
                                : r;
    g = (g < 0) ? 0 : (g > 255) ? 255
                                : g;
    b = (b < 0) ? 0 : (b > 255) ? 255
                                : b;
    uint8_t r2 = (r * 3 + 127) / 255;
    uint8_t g2 = (g * 3 + 127) / 255;
    uint8_t b2 = (b * 3 + 127) / 255;
    return (r2 << 4) | (g2 << 2) | b2;
}

// Convert RGB888 to RGB332 with dithering
uint8_t rgb888_to_rgb332_dither(int16_t r, int16_t g, int16_t b)
{
    r = (r < 0) ? 0 : (r > 255) ? 255
                                : r;
    g = (g < 0) ? 0 : (g > 255) ? 255
                                : g;
    b = (b < 0) ? 0 : (b > 255) ? 255
                                : b;
    uint8_t r3 = (r * 7 + 127) / 255;
    uint8_t g3 = (g * 7 + 127) / 255;
    uint8_t b2 = (b * 3 + 127) / 255;
    return (r3 << 5) | (g3 << 2) | b2;
}

// Convert quantized color back to RGB888
static inline void unpack_rgb121(uint8_t packed, uint8_t *r, uint8_t *g, uint8_t *b)
{
    uint8_t r1 = (packed >> 3) & 1;
    uint8_t g2 = (packed >> 1) & 3;
    uint8_t b1 = packed & 1;
    *r = r1 ? 255 : 0;
    *g = (g2 * 255) / 3;
    *b = b1 ? 255 : 0;
}

static inline void unpack_rgb222(uint8_t packed, uint8_t *r, uint8_t *g, uint8_t *b)
{
    uint8_t r2 = (packed >> 4) & 3;
    uint8_t g2 = (packed >> 2) & 3;
    uint8_t b2 = packed & 3;
    *r = (r2 * 255) / 3;
    *g = (g2 * 255) / 3;
    *b = (b2 * 255) / 3;
}

static inline void unpack_rgb332(uint8_t packed, uint8_t *r, uint8_t *g, uint8_t *b)
{
    uint8_t r3 = (packed >> 5) & 7;
    uint8_t g3 = (packed >> 2) & 7;
    uint8_t b2 = packed & 3;
    *r = (r3 * 255) / 7;
    *g = (g3 * 255) / 7;
    *b = (b2 * 255) / 3;
}

// Dither a complete image row (across all MCUs)
static void dither_image_row(uint8_t *row_buffer, int row_width,
                             int16_t *curr_error, int16_t *next_error, int mode)
{
    int method = DITHER_METHOD(mode); // 0=Floyd-Steinberg, 1=Atkinson
    int format = DITHER_FORMAT(mode); // 0=RGB121, 1=RGB222, 2=RGB332

    int is_fs = (method == 0);

    for (int x = 0; x < row_width; x++)
    {
        uint8_t *pDst = row_buffer + (x * 3);

        // Apply error
        int16_t old_r = pDst[2] + curr_error[x * 3 + 0];
        int16_t old_g = pDst[1] + curr_error[x * 3 + 1];
        int16_t old_b = pDst[0] + curr_error[x * 3 + 2];

        // Quantize based on format
        uint8_t packed, new_r, new_g, new_b;

        switch (format)
        {
        case FORMAT_RGB121:
            packed = rgb888_to_rgb121_dither(old_r, old_g, old_b);
            unpack_rgb121(packed, &new_r, &new_g, &new_b);
            break;
        case FORMAT_RGB222:
            packed = rgb888_to_rgb222_dither(old_r, old_g, old_b);
            unpack_rgb222(packed, &new_r, &new_g, &new_b);
            break;
        case FORMAT_RGB332:
            packed = rgb888_to_rgb332_dither(old_r, old_g, old_b);
            unpack_rgb332(packed, &new_r, &new_g, &new_b);
            break;
        default: // FORMAT_RGB565 - not yet implemented
            new_r = old_r;
            new_g = old_g;
            new_b = old_b;
            break;
        }

        // Clamp for error calculation
        if (old_r < 0)
            old_r = 0;
        if (old_r > 255)
            old_r = 255;
        if (old_g < 0)
            old_g = 0;
        if (old_g > 255)
            old_g = 255;
        if (old_b < 0)
            old_b = 0;
        if (old_b > 255)
            old_b = 255;

        // Calculate errors
        int16_t err_r = old_r - new_r;
        int16_t err_g = old_g - new_g;
        int16_t err_b = old_b - new_b;

        // Write result
        pDst[2] = new_r;
        pDst[1] = new_g;
        pDst[0] = new_b;

        // Distribute error
        if (is_fs)
        {
            // Floyd-Steinberg distribution
            if (x + 1 < row_width)
            {
                curr_error[(x + 1) * 3 + 0] += (err_r * 7) / 16;
                curr_error[(x + 1) * 3 + 1] += (err_g * 7) / 16;
                curr_error[(x + 1) * 3 + 2] += (err_b * 7) / 16;
            }

            if (x > 0)
            {
                next_error[(x - 1) * 3 + 0] += (err_r * 3) / 16;
                next_error[(x - 1) * 3 + 1] += (err_g * 3) / 16;
                next_error[(x - 1) * 3 + 2] += (err_b * 3) / 16;
            }

            next_error[x * 3 + 0] += (err_r * 5) / 16;
            next_error[x * 3 + 1] += (err_g * 5) / 16;
            next_error[x * 3 + 2] += (err_b * 5) / 16;

            if (x + 1 < row_width)
            {
                next_error[(x + 1) * 3 + 0] += (err_r * 1) / 16;
                next_error[(x + 1) * 3 + 1] += (err_g * 1) / 16;
                next_error[(x + 1) * 3 + 2] += (err_b * 1) / 16;
            }
        }
        else
        {
            // Atkinson distribution
            if (x + 1 < row_width)
            {
                curr_error[(x + 1) * 3 + 0] += err_r / 8;
                curr_error[(x + 1) * 3 + 1] += err_g / 8;
                curr_error[(x + 1) * 3 + 2] += err_b / 8;
            }

            if (x + 2 < row_width)
            {
                curr_error[(x + 2) * 3 + 0] += err_r / 8;
                curr_error[(x + 2) * 3 + 1] += err_g / 8;
                curr_error[(x + 2) * 3 + 2] += err_b / 8;
            }

            if (x > 0)
            {
                next_error[(x - 1) * 3 + 0] += err_r / 8;
                next_error[(x - 1) * 3 + 1] += err_g / 8;
                next_error[(x - 1) * 3 + 2] += err_b / 8;
            }

            next_error[x * 3 + 0] += err_r / 8;
            next_error[x * 3 + 1] += err_g / 8;
            next_error[x * 3 + 2] += err_b / 8;

            if (x + 1 < row_width)
            {
                next_error[(x + 1) * 3 + 0] += err_r / 8;
                next_error[(x + 1) * 3 + 1] += err_g / 8;
                next_error[(x + 1) * 3 + 2] += err_b / 8;
            }
        }
    }
}

unsigned char pjpeg_need_bytes_callback(unsigned char *pBuf, unsigned char buf_size, unsigned char *pBytes_actually_read, void *pCallback_data)
{
    uint n, n_read;
//    pCallback_data;

    routinechecks(1);                                               // (the sound kept going while a progressive file's scans
                                                                    // are all read, before the first MCU comes out)
    n = min(g_nInFileSize - g_nInFileOfs, buf_size);
    f_read(FileTable[jpgfnbr].fptr, pBuf, n, &n_read);
    if (n != n_read)
        return PJPG_STREAM_READ_ERROR;
    *pBytes_actually_read = (unsigned char)(n);
    g_nInFileOfs += n;
    return 0;
}
// a progressive JPEG's coefficient store (Inc/picojpeg.h): temporary, and NULL if the heap has no room for it, which
// is then reported with the file closed
static void *jpgstore(unsigned long size, void *data)
{
    (void)data;
    return GetTempMemoryNull(size);
}

// LOAD JPG file$ [, x [, y [, dither [, xoffset [, yoffset [, scale]]]]]]: the PicoMite's (decoded a row of MCUs at a time;
// xoffset and yoffset crop the source, scale 2, 4 or 8 averages blocks of pixels, dither 0-2 and 4-6 diffuse the error
// to RGB121, RGB222 or RGB332, Floyd-Steinberg or Atkinson; RGB332 suits the 8-bit modes). A progressive file (28 Nov
// 2026) is read whole first, into a store of its coefficients (3 bytes a pixel for 4:2:0, 6 for 4:4:4), then shown as
// a baseline file is.
void cmd_LoadJPGImage(char *p)
{
    pjpeg_image_info_t image_info;
    int mcu_x = 0;
    int mcu_y = 0;
    uint8_t status;
    int dither_mode = -1;

    int xOrigin, yOrigin;
    int xOffset, yOffset;
    int scale = 1; // pixel-binning factor: 1=full, 2=50%, 4=25%, 8=12.5%

    getargs(&p, 13, ",");
    if (argc == 0)
        StandardError(2);
    if (!InitSDCard())
        return;

    p = (char *)getFstring(argv[0]);

    xOrigin = yOrigin = 0;
    xOffset = yOffset = 0;

    if (argc >= 3 && *argv[2])
        xOrigin = getint(argv[2], 0, HRes - 1);
    if (argc >= 5 && *argv[4])
        yOrigin = getint(argv[4], 0, VRes - 1);
    if (argc >= 7 && *argv[6])
        dither_mode = getint(argv[6], -1, 7);
    if (dither_mode == 3 || dither_mode == 7)
        error("RGB565 dithering not yet supported");
    // the offsets and the scale are read before the file is opened, so an error in them leaves nothing open (the
    // PicoMite's read them after, with getint, whose error left the file open); their ranges are checked below
    if (argc >= 9 && *argv[8])
        xOffset = getinteger(argv[8]);
    if (argc >= 11 && *argv[10])
        yOffset = getinteger(argv[10]);
    if (argc >= 13 && *argv[12])
    {
        scale = getint(argv[12], 1, 8);
        if (scale != 1 && scale != 2 && scale != 4 && scale != 8)
            error("Scale must be 1, 2, 4 or 8");
    }

    // the decoder's buffers, after the arguments: a FUNCTION in them can show a JPG too
    gCoeffBuf = (int16_t *)GetTempMemory(8 * 8 * sizeof(int16_t));
    gMCUBufR = (uint8_t *)GetTempMemory(256);
    gMCUBufG = (uint8_t *)GetTempMemory(256);
    gMCUBufB = (uint8_t *)GetTempMemory(256);
    gQuant0 = (int16_t *)GetTempMemory(8 * 8 * sizeof(int16_t));
    gQuant1 = (int16_t *)GetTempMemory(8 * 8 * sizeof(int16_t));
    gHuffVal2 = (uint8_t *)GetTempMemory(256);
    gHuffVal3 = (uint8_t *)GetTempMemory(256);
    gInBuf = (uint8_t *)GetTempMemory(PJPG_MAX_IN_BUF_SIZE);
    g_nInFileSize = g_nInFileOfs = 0;

    if (strchr((char *)p, '.') == NULL)
        strcat((char *)p, ".jpg");
    jpgfnbr = FindFreeFileNbr();
    if (!BasicFileOpen((char *)p, jpgfnbr, FA_READ))
        return;
    g_nInFileSize = f_size(FileTable[jpgfnbr].fptr);
    pjpeg_alloc = jpgstore;
    status = pjpeg_decode_init(&image_info, pjpeg_need_bytes_callback, NULL, 0);

    if (status)
    {
        if (status == PJPG_UNSUPPORTED_MODE)
        {
            FileClose(jpgfnbr);
            error("Progressive JPEG files are not supported");
        }
        if (status == PJPG_NOTENOUGHMEM)
        {
            FileClose(jpgfnbr);
            error("Not enough memory for this progressive JPEG");
        }
        FileClose(jpgfnbr);
        error("pjpeg_decode_init() failed with status %", status);
    }

    if (xOffset < 0 || xOffset > image_info.m_width - 1)
    {
        FileClose(jpgfnbr);
        error("% is invalid (valid is 0 to %)", xOffset, image_info.m_width - 1);
    }
    if (yOffset < 0 || yOffset > image_info.m_height - 1)
    {
        FileClose(jpgfnbr);
        error("% is invalid (valid is 0 to %)", yOffset, image_info.m_height - 1);
    }

    int mcu_row_width = image_info.m_width * 3;                     // (R, G, B a pixel, grey too: picojpeg's copyY fills all
                                                                    // three. m_comps, 1 for grey, made each row a third of
                                                                    // its size: the rows overlapped and the copy ran past the
                                                                    // buffer, 28 Nov 2026, found by the PicoMite's port)
    int mcu_row_height = image_info.m_MCUHeight;
    unsigned char *mcu_row_buffer = GetTempMemory(mcu_row_height * mcu_row_width);

    // When binning, decoded source lines are averaged into this one output line.
    // MCU height is always a multiple of 8, so it divides evenly by 2, 4 or 8 and
    // a bin never straddles an MCU-row boundary.
    unsigned char *scaled_line_buffer = NULL;
    if (scale > 1)
        scaled_line_buffer = GetTempMemory((image_info.m_width / scale + 1) * 3);

    // Allocate error buffers for full image width
    int16_t *error_buffer_0 = NULL;
    int16_t *error_buffer_1 = NULL;

    if (dither_mode >= 0)
    {
        int err_size = image_info.m_width * 3 * sizeof(int16_t);
        error_buffer_0 = (int16_t *)GetTempMemory(err_size);
        error_buffer_1 = (int16_t *)GetTempMemory(err_size);

        for (int i = 0; i < image_info.m_width * 3; i++)
        {
            error_buffer_0[i] = 0;
            error_buffer_1[i] = 0;
        }
    }

    int16_t *curr_error = error_buffer_0;
    int16_t *next_error = error_buffer_1;

    // Process MCU row by MCU row
    for (mcu_y = 0; mcu_y < image_info.m_MCUSPerCol; mcu_y++)
    {
        // Calculate the actual Y position in the image for this MCU row
        int image_y = mcu_y * image_info.m_MCUHeight;

        // We can stop decoding if we're past the visible region
        // but we must decode all previous MCU rows sequentially.
        // With binning each screen row consumes "scale" source rows, so the
        // visible source height grows by the same factor.
        int src_visible_limit = yOffset + scale * (VRes - yOrigin);
        bool should_display = (image_y + image_info.m_MCUHeight > yOffset) &&
                              (image_y < src_visible_limit);

        if (image_y >= src_visible_limit)
            break;

        // Decode all MCUs in this row into the buffer
        // (must decode sequentially even if we won't display this row)
        for (mcu_x = 0; mcu_x < image_info.m_MCUSPerRow; mcu_x++)
        {
            routinechecks(1);
            status = pjpeg_decode_mcu();

            if (status)
            {
                if (status != PJPG_NO_MORE_BLOCKS)
                {
                    FileClose(jpgfnbr);
                    error("pjpeg_decode_mcu() failed with status %", status);
                }
                FileClose(jpgfnbr);
                return;
            }

            // Copy this MCU into the row buffer
            int mcu_x_offset = mcu_x * image_info.m_MCUWidth;

            for (int y = 0; y < image_info.m_MCUHeight; y += 8)
            {
                const int by_limit = min(8, image_info.m_height - (mcu_y * image_info.m_MCUHeight + y));
                for (int x = 0; x < image_info.m_MCUWidth; x += 8)
                {
                    uint src_ofs = (x * 8U) + (y * 16U);
                    const uint8_t *pSrcR = image_info.m_pMCUBufR + src_ofs;
                    const uint8_t *pSrcG = image_info.m_pMCUBufG + src_ofs;
                    const uint8_t *pSrcB = image_info.m_pMCUBufB + src_ofs;

                    const int bx_limit = min(8, image_info.m_width - (mcu_x * image_info.m_MCUWidth + x));

                    for (int by = 0; by < by_limit; by++)
                    {
                        uint8_t *pDst = mcu_row_buffer + (y + by) * mcu_row_width + (mcu_x_offset + x) * 3;

                        for (int bx = 0; bx < bx_limit; bx++)
                        {
                            pDst[2] = *pSrcR++;
                            pDst[1] = *pSrcG++;
                            pDst[0] = *pSrcB++;
                            pDst += 3;
                        }

                        pSrcR += (8 - bx_limit);
                        pSrcG += (8 - bx_limit);
                        pSrcB += (8 - bx_limit);
                    }
                }
            }
        }

        // Now dither this entire MCU row, one image row at a time
        // We MUST process ALL rows to maintain correct error diffusion state
        if (dither_mode >= 0)
        {
            for (int y = 0; y < mcu_row_height; y++)
            {
                int img_y = mcu_y * mcu_row_height + y;
                if (img_y >= image_info.m_height)
                    break;

                uint8_t *row_ptr = mcu_row_buffer + (y * mcu_row_width);
                routinechecks(1);
                dither_image_row(row_ptr, image_info.m_width, curr_error, next_error, dither_mode);

                // Swap buffers for next row
                int16_t *temp = curr_error;
                curr_error = next_error;
                next_error = temp;

                // Clear next buffer
                for (int i = 0; i < image_info.m_width * 3; i++)
                    next_error[i] = 0;
            }
        }

        // Display this MCU row line by line
        // Only display lines that are within the yOffset region
        if (should_display && scale == 1)
        {
            // Draw each line individually to prevent overflow
            for (int line = 0; line < image_info.m_MCUHeight; line++)
            {
                int image_line_y = image_y + line;

                // Check if this line is within the image bounds
                if (image_line_y >= image_info.m_height)
                    break;

                // Skip lines before yOffset
                if (image_line_y < yOffset)
                    continue;

                // Calculate screen Y position (relative to yOffset)
                int screen_y = yOrigin + (image_line_y - yOffset);

                // Check if this line is within vertical display bounds
                if (screen_y < 0 || screen_y >= VRes)
                    continue;

                // Calculate horizontal display parameters
                int screen_x = xOrigin;
                if (screen_x >= HRes)
                    continue;

                // Calculate how much of this line to display
                // We need to skip xOffset pixels from the start of the line
                int source_start_x = xOffset;
                int available_width = image_info.m_width - source_start_x;
                int display_width = min(available_width, HRes - screen_x);

                if (display_width <= 0)
                    continue;

                // Draw just this line from the buffer, starting at xOffset
                uint8_t *line_ptr = mcu_row_buffer + (line * mcu_row_width) + (source_start_x * 3);
                DrawBuffer(screen_x, screen_y, screen_x + display_width - 1, screen_y, (char *)line_ptr, 0);
                routinechecks(1);
            }
        }
        else if (should_display)
        {
            // Scaled output: bin each scale x scale block of source pixels into
            // a single averaged output pixel. Bins step "scale" source lines at
            // a time; MCU height is a multiple of scale so bins stay inside this
            // MCU row buffer.
            for (int line = 0; line < image_info.m_MCUHeight; line += scale)
            {
                int image_line_y = image_y + line; // top source row of this bin

                if (image_line_y >= image_info.m_height)
                    break;

                // Skip bins that start before yOffset
                if (image_line_y < yOffset)
                    continue;

                // Screen Y maps the cropped, binned source row
                int screen_y = yOrigin + (image_line_y - yOffset) / scale;
                if (screen_y < 0 || screen_y >= VRes)
                    continue;

                int screen_x = xOrigin;
                if (screen_x >= HRes)
                    continue;

                int source_start_x = xOffset;
                int available_out = (image_info.m_width - source_start_x) / scale;
                int display_width = min(available_out, HRes - screen_x);

                if (display_width <= 0)
                    continue;

                for (int ox = 0; ox < display_width; ox++)
                {
                    int sx0 = source_start_x + ox * scale;
                    uint32_t sumB = 0, sumG = 0, sumR = 0;
                    int count = 0;

                    for (int dy = 0; dy < scale; dy++)
                    {
                        if (image_y + line + dy >= image_info.m_height)
                            break;
                        uint8_t *sp = mcu_row_buffer + ((line + dy) * mcu_row_width) + sx0 * 3;
                        for (int dx = 0; dx < scale; dx++)
                        {
                            if (sx0 + dx >= image_info.m_width)
                                break;
                            sumB += sp[0];
                            sumG += sp[1];
                            sumR += sp[2];
                            sp += 3;
                            count++;
                        }
                    }

                    // Average the sub-area, rounding to nearest
                    uint8_t *op = scaled_line_buffer + ox * 3;
                    op[0] = (uint8_t)((sumB + count / 2) / count);
                    op[1] = (uint8_t)((sumG + count / 2) / count);
                    op[2] = (uint8_t)((sumR + count / 2) / count);
                }

                DrawBuffer(screen_x, screen_y, screen_x + display_width - 1, screen_y, (char *)scaled_line_buffer, 0);
                routinechecks(1);
            }
        }
    }

    FileClose(jpgfnbr);
    clearrepeat();
}




int strcicmp(char const *a, char const *b)
{
    for (;; a++, b++) {
        int d = tolower(*a) - tolower(*b);
        if (d != 0 || !*a)
            return d;
    }
}


//////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////// ERROR HANDLING ////////////////////////////////////////////


void ErrorThrow(int e) {
    MMerrno = e;
    FSerror = e;
    MMErrMsg = (char *)FErrorMsg[e];
    if(e && OptionFileErrorAbort) error(MMErrMsg);
    return;
}


// MMBasic's file error number (FErrorMsg) for FatFs's result fr: its "not ready" is the SD card's "SD Card not found",
// or "USB drive not present" when the drive that was not ready is the USB flash drive (MKDIR "C:" with none there)
extern BYTE NotReadyDrive;
int FileErrorNo(int fr) {
    return (fr == FR_NOT_READY && NotReadyDrive == 1) ? 21 : ErrorMap[fr];
}

void ErrorCheck(int fnbr) {                                         //checks for an error, if fnbr is specified frees up the filehandle before sending error
    int e;
    e = (int)FSerror;
    if(fnbr != 0 && e != 0) ForceFileClose(fnbr);
    if(e >= 1 && e <= 19) ErrorThrow(FileErrorNo(e));
    return;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////// GENERAL I/O ////////////////////////////////////////////


void FileOpen(char *fname, char *fmode, char *ffnbr) {
    int fnbr;
    BYTE mode = 0;
    if(str_equal(fmode, "OUTPUT"))
        mode = FA_WRITE | FA_CREATE_ALWAYS;
    else if(str_equal(fmode, "APPEND"))
        mode = FA_WRITE | FA_OPEN_APPEND;
    else if(str_equal(fmode, "INPUT"))
        mode = FA_READ;
    else if(str_equal(fmode, "RANDOM"))
        mode = FA_WRITE | FA_OPEN_APPEND | FA_READ;
    else
        error("File access mode");

    if(*ffnbr == '#') ffnbr++;
    fnbr = getinteger(ffnbr);
    BasicFileOpen(fname, fnbr, mode);
}


// this performs the basic duties of opening a file, all file opens in MMBasic should use this
// it will open the file, set the FileTable[] entry and populate the file descriptor
// it returns with true if successful or false if an error
int BasicFileOpen(char *fname, int fnbr, int mode) {
    char pp[FF_MAX_LFN] = {0};
    char q[FF_MAX_LFN]={0};
    if(fnbr < 1 || fnbr > MAXOPENFILES) error("File number");
    if(FileTable[fnbr].com != 0) error("File number already open");
    if(!InitSDCard()) return false;
        /* the name split and joined, checked, before the file number is taken: a long directory and name, or a long
           current directory and a relative name, ran over this frame's saved registers (OPEN, LOAD, RUN, and TFTP,
           whose client's name came in with file errors not aborting, so this returned through them: Gerad C1, #22) */
        if(!SplitPath(fname, q, pp) || !JoinPath(q, pp, q)) return false;
    	FileTable[fnbr].fptr = GetInternalMemory(sizeof(FIL));              // allocate the file descriptor
       	strcpy(fullfilepathname,q);
       	DrivePath(fullfilepathname);                                // (with its drive: the program's name line keeps it)
//       	MMPrintString(fullfilepathname);PRet();
        FSerror = f_open(FileTable[fnbr].fptr, q, mode);        // open it
        FileCharPos[fnbr] = 1;                                  // (PRINT's column in its line)
        ErrorCheck(fnbr);
        clearrepeat();

    if(FSerror) {
        ForceFileClose(fnbr);
        return false;
    } else
        return true;
}


//close the file and free up the file handle
// it will generate an error if needed
void FileClose(int fnbr) {
    ForceFileClose(fnbr);
    ErrorThrow(FSerror);
}


/* fn(arg) with MMBasic's errors caught, for C code that must not leave the editor, the file manager or a running
   program for one (Print Screen: Console.c), as the PicoMite's FileTry: 1 if it ran to its end with no file error, else
   0, with MM.ERRNO and MM.ERRMSG$ as the error left them. A file error is recorded, not thrown (OPTION FILE ERROR
   ABORT off), any other error comes back here on the ON ERROR SKIP path, and the files fn opened are closed. */
int FileTry(int (*fn)(void *), void *arg) {
    jmp_buf errnext;
    int wasopen[MAXOPENFILES + 1];
    int skip = OptionErrorSkip, abort = OptionFileErrorAbort;
    char *savecmdline = cmdline;
    extern uint32_t DefinedSubFunMem;
    uint32_t call = DefinedSubFunMem;                               // (a SUB call whose arguments are being read goes on)
    volatile int ok = 0;
    for(int i = 1; i <= MAXOPENFILES; i++) wasopen[i] = FileTable[i].com != 0;
    memcpy(errnext, ErrNext, sizeof(jmp_buf));
    MMerrno = 0;
    MMErrMsg = "";
    OptionFileErrorAbort = 0;
    OptionErrorSkip = 1;
    DefinedSubFunMem = 0;
    if(setjmp(ErrNext) == 0) ok = fn(arg) && MMerrno == 0;
    DefinedSubFunMem = call;
    for(int i = 1; i <= MAXOPENFILES; i++)
        if(!wasopen[i] && FileTable[i].com != 0) ForceFileClose(i);
    memcpy(ErrNext, errnext, sizeof(jmp_buf));
    OptionErrorSkip = skip;
    OptionFileErrorAbort = abort;
    cmdline = savecmdline;
    return ok;
}

//close the file and free up the file handle
// it will NOT generate an error
void ForceFileClose(int fnbr) {
    if(fnbr && FileTable[fnbr].fptr != NULL){
        { extern unsigned char WebPageFile[]; WebPageFile[fnbr] = 0; }   // (WEB TRANSMIT PAGE's: MMtcpserver.c)
        if(fnbr == LptFnbr) LptFnbr = 0;                            // (LPT1:'s: nothing is printed unless CLOSE does it)
        FSerror = f_close(FileTable[fnbr].fptr);
        FreeMemorySafe((void *)(char *)&FileTable[fnbr].fptr);
//        FreeMemorySafe((void *)&SDbuffer[fnbr]);
//        buffpointer[fnbr]=0;
//        lastfptr[fnbr]=-1;
//        bw[fnbr]=-1;
//        fmode[fnbr]=0;
    }
}



char FileGetChar(int fnbr) {
    char ch;
    unsigned int i;
    FSerror = f_read(FileTable[fnbr].fptr, &ch,1, &i);
    		ErrorCheck(fnbr);
    return ch;
}

void FilePutStr(int count, char *c, int fnbr){
    unsigned int bw;
    InitSDCard();
    FSerror = f_write(FileTable[fnbr].fptr, c, count, &bw);
    ErrorCheck(fnbr);
}


char FilePutChar(char c, int fnbr) {
    static char t;
    unsigned int bw;
    t = c;
    if(!InitSDCard()) return 0;
    FSerror = f_write(FileTable[fnbr].fptr, &t, 1, &bw);
    ErrorCheck(fnbr);
    return t;
}



// n bytes of file fnbr into buff; *read is how many came (the PicoMite's; LINPUT( and LONGSTRING LOAD use it)
int FileGetData(int fnbr, void *buff, int count, unsigned int *read) {
    if(!InitSDCard()) return FSerror;
    FSerror = f_read(FileTable[fnbr].fptr, buff, count, (UINT *)read);
    ErrorCheck(fnbr);
    return FSerror;
}
void FilePutData(char *c, int fnbr, int n) {
    unsigned int bw;
    if(!InitSDCard()) return;
    FSerror = f_write(FileTable[fnbr].fptr, c, n, &bw);
    ErrorCheck(fnbr);
}
int FileEOF(int fnbr) {
	return f_eof(FileTable[fnbr].fptr);
}

// the current drive's volume ready (filepath's drive: A: the SD card, C: a USB flash drive), and FatFs's current drive
// set to it; the other drive's volume is registered, so that a path naming it mounts it when it is used (the PicoMite's
// InitSDCard and InitUSBDrive)
static int InitUSBDrive(void) {
    int i;
    ErrorThrow(0);
    if(!usb_msc_is_mounted()) { ErrorThrow(21); return false; }
    if(!(USBDriveStat & STA_NOINIT)) { f_chdrive("C:"); return 1; }
    for(i = 0; i < MAXOPENFILES; i++)                               // only the files open on C: are stale
        if(FileTable[i].com > MAXCOMPORTS && FileTable[i].fptr != NULL && FileTable[i].fptr->obj.fs == &FatFs_USB)
            ForceFileClose(i);
    i = f_mount(&FatFs_USB, "C:", 1);
    if(i) { ErrorThrow(FileErrorNo(i)); return false; }
    f_mount(&FatFs, "A:", 0);
    f_chdrive("C:");
    return 2;
}

// the SD card's volume ready, whatever the current drive, which is left as it is (A:/.vars, the flash slots' A:/.flash):
// 1, or 2 if it was mounted now
int InitACard(void) {
    int i;
    ErrorThrow(0);    // reset mm.errno to zero
    if(!MDD_SDSPI_CardDetectState()) { ErrorThrow(20); return false; }  // error if the card is not present
    if(!(SDCardStat & STA_NOINIT)) return 1;                        // if the card is present and has been initialised we have nothing to do
    for(i = 0; i < MAXOPENFILES; i++)                               // only the files open on A: are stale
        if(FileTable[i].com > MAXCOMPORTS)
            if(FileTable[i].fptr != NULL && FileTable[i].fptr->obj.fs != &FatFs_USB)
                ForceFileClose(i);
    i = f_mount(&FatFs, "A:", 1);
    if(i) { ErrorThrow(FileErrorNo(i)); return false; }
    return 2;
}

int InitSDCard(void) {
    int r;
    if(filepath[0] == 'C') return InitUSBDrive();
    r = InitACard();
    if(r == 2) f_mount(&FatFs_USB, "C:", 0);
    if(r) f_chdrive("A:");
    return r;
}

// MM.INFO$(USBDRIVE): the C: drive's state, as MM.INFO$(SDCARD) gives the SD card's (Peter, 24 Oct 2026): 1 if a USB
// flash drive is there and its volume is mounted, mounting it now if it is not (the files open on C: before it was
// unplugged are stale, as InitUSBDrive closes them). Only C: is touched: InitUSBDrive's f_mount of A: would make the
// files open on the SD card invalid, and its f_chdrive change the current drive. MM.ERRNO is not set.
int USBDriveReady(void) {
    int i;
    if(!usb_msc_is_mounted()) return 0;
    if(!(USBDriveStat & STA_NOINIT)) return 1;
    for(i = 0; i < MAXOPENFILES; i++)
        if(FileTable[i].com > MAXCOMPORTS && FileTable[i].fptr != NULL && FileTable[i].fptr->obj.fs == &FatFs_USB)
            ForceFileClose(i);
    return f_mount(&FatFs_USB, "C:", 1) == FR_OK;
}



// finds the first available free file number.  Throws an error if no free file numbers
int FindFreeFileNbr(void) {
    int i;
    for(i = MAXOPENFILES; i > 0; i--)
        if(FileTable[i].com == 0) return i;
    error("Too many files open");
    return 0;
}


// check the SD card to see if it has been removed.  Also check WAV playback
// this is called from cmd_pause(), the main ExecuteProgram() loop and the console's MMgetchar()
extern volatile int audiofinished;
void CheckSDCard(void) {
	if(GifOn && GifTimer==0) GifTick();                             // an animated GIF's next frame (Gif.c), card or no card
	if(CurrentlyPlaying == P_NOTHING && CurrentLinePtr)return;
	if(!MDD_SDSPI_CardDetectState()) {
		if(!SDCardStat & STA_NOINIT){
			mymemset(&FatFs,0,sizeof(FATFS));
			SDCardStat = STA_NOINIT | STA_NODISK;
			if(filepath[0] == 'A') {                                // (a current C: is not the card's)
				mymemset(filepath,0,sizeof(filepath));
				strcpy(filepath,"A:/");
			}
		}
	} else {
		if(CurrentlyPlayinge == P_WAV || CurrentlyPlaying == P_WAV || CurrentlyPlaying == P_FLAC || CurrentlyPlaying == P_MP3 || CurrentlyPlaying == P_MOD || CurrentlyPlaying == P_ARRAY || CurrentlyPlaying == P_SAMPLE || CurrentlyPlaying == P_BBC || CurrentlyPlaying == P_OPL || audiofinished)
			checkWAVinput();
	}
}



