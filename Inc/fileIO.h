/***************************************************************************
CMM2 MMBasic
FileIO.h

Supporting header file for FileIO.c which does all the SD Card related file I/O in MMBasic.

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

//** SD CARD INCLUDES ***********************************************************
#include "ff.h"
#include "diskio.h"




#if !defined(INCLUDE_COMMAND_TABLE) && !defined(INCLUDE_TOKEN_TABLE)
#ifndef FILEIO_DECLARATIONS                         // (once per file: Hardware_Includes.h has it as fileIO.h,
#define FILEIO_DECLARATIONS                         // and the PicoMite's network code includes FileIO.h again)
    extern void GetSdFileDescriptor(int fnbr);
    extern void FileOpen(char *fname, char *fmode, char *ffnbr);
    extern int BasicFileOpen(char *fname, int fnbr, int mode);
    extern void FileClose(int fnbr);
    extern void ForceFileClose(int fnbr);
    extern char FileGetChar(int fnbr);
    extern char FilePutChar(char c, int fnbr);
    extern void FilePutStr(int count, char *c, int fnbr);
    extern int  FileEOF(int fnbr);
    extern int  FileGetData(int fnbr, void *buff, int count, unsigned int *read);
    // the BMP decoder (BmpDecoder.c): each decoded line, as 0x00RRGGBB, goes to linecallback
#include <stdbool.h>
    typedef struct {
        int width;
        int height;
        int bitsPerPixel;
        int linesProcessed;
        bool success;
        char errorMsg[256];
    } BMP_Result;
    extern int BMPfnbr;
    extern bool (*linecallback)(int *imagewidth, int *imageheight, uint32_t *linedata, int *linenumber);
    extern BMP_Result decodeBMP(bool topdown);
    extern void decodeBMPheader(int *width, int *height);
    extern int ReadAndDisplayBMP(int fnbr, int dither_mode, int img_x_offset, int img_y_offset, int x_display, int y_display);
    extern void FilePutData(char *c, int fnbr, int n);
    extern int FileTry(int (*fn)(void *), void *arg);               // fn(arg) with MMBasic's errors caught (FileIO.c)
    // SAVE PNG (PngEncoder.c): the file's start, each row (3 bytes a pixel, blue, green, red, as ReadBuffer gives them),
    // and its end
    extern void PngBegin(int fnbr, int width, int height);
    extern void PngRow(const uint8_t *bgr);
    extern void PngEnd(void);
#include "PrintScreen.h"                                            // (Print Screen and Ctrl-\: Console.c)
    extern char *ChangeToDir(char *p);
    extern int InitSDCard(void);
    extern int USBDriveReady(void);                                  // MM.INFO$(USBDRIVE): the C: drive mounted (FileIO.c)
    extern int InitACard(void);
    extern char *ProgramFileImage(char *fname, int *len);
    extern void ErrorCheck(int fnbr);
    extern void ErrorThrow(int e);
    extern int FileErrorNo(int fr);                       // FErrorMsg's number for a FatFs result (FileIO.c)
    extern void CheckSDCard(void);
    extern int FileLoadProgram(char *fname,int mode);
#define PICO_UNTITLED "A:/untitled.bas"         // OPTION PICOMITE: AUTOSAVE's and XMODEM RECEIVE's file when none is given
    extern char DriveShown(void);               // the current drive's letter as DRIVE was given it (FileIO.c)
    extern void ProgramLineUpper(char *s, int len, int data);   // a line in capitals but its strings, DATA and RUN's text
    extern int FindFreeFileNbr(void);

    extern const int ErrorMap[21];
    extern int SDCardPresent;
    extern volatile int tickspersample;
    extern void checkWAVinput(void);
    extern char *WAVInterrupt;
    extern char *EFFECTInterrupt;
    extern volatile int EFFECTcomplete;
    extern volatile int WAVcomplete;
    extern int WAV_fnbr;
    extern FRESULT FSerror;

    #define WAV_BUFFER_SIZE 8192
	#define EFFECT_BUFFER_SIZE 4096
    extern int OptionFileErrorAbort;
    extern const char *FErrorMsg[];
    extern char *GetCWD(void);
    extern int strcicmp(char const *a, char const *b);
    extern char filepath[FF_MAX_LFN];
    extern char fullpathname[FF_MAX_LFN];
    extern void InitFileIO(void);
    extern int fullpath(char *q);                       // 0 if the path is too long (PathTooLong: FileIO.c)
    extern void getfullfilepath(char *p, char *q);
    extern int PathTooLong(int name);                   // a file error for a name or path over FF_MAX_LFN - 1 characters
    extern int SplitPath(const char *p, char *dir, char *name);  // the checked split and joins (FileIO.c, #22)
    extern int JoinPath(char *dir, const char *name, char *out);
    extern int JoinName(char *out, const char *dir, const char *name);
    extern int PathResolve(char *p, char drv, char *rp);    // the absolute path, resolved and checked (CHDIR's)
    extern int LineCount;
#define MAXFILES 2048
typedef struct ss_flist {
    char fn[FF_MAX_LFN + 1];                            // ('D' or 'F' and a name of up to FF_MAX_LFN - 1: #22)
    int fs; //file size
    int fd; //file date
    int ft; //file time
} s_flist;

extern int OptionLogging;                       // OPTION LOGGING ON: error() adds each message to A:/log.txt
void LogError(const char *msg);
#endif
#endif
