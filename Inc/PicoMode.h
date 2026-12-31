/* PicoMode.h - OPTION PICOMITE: the PicoMite's MODE and RESOLUTION on the CMM2 (PicoMode.c) */
#ifndef PICOMODE_H
#define PICOMODE_H

#define PICO_NONE 0
#define PICO_VGA  1
#define PICO_HDMI 2
#define PICORES_AUTO 0xFF                       // Option.PicoRes: none given, OPTION DEFAULT MODE's (PicoMode.c)

extern int PicoActive;                          // a PicoMite mode is on the display (MODE under OPTION PICOMITE, or RUN)
extern int PicoModeNow;                         // its number, 1 to 5
extern int PicoResNow;                          // the PicoMite resolution the modes map from (RESOLUTION changes it)

extern int ModeReqW, ModeReqH, ModeReqFont;     // a display size (and font) for the next setmode (ltdc.c)
extern int ModeReqHs, ModeReqVs;                // and the pixel clock's divider and the rows' repeat for it
extern int ModeReqMerge;                        // and (8 and 16-bit) the PicoMite's pages, each row once, shown by the merge
extern int ModeHs, ModeVs, DisplayMerged;       // the current ones; the LTDC shows the merge's display
int ModeRowScale(int mode);                     // how many times the display shows each row
int ModeXres(int mode);                         // the display's size: the mode's, or OPTION PICOMITE's (ltdc.c)
int ModeYres(int mode);
int PicoFlavour(void);                          // OPTION PICOMITE: PICO_NONE, PICO_VGA or PICO_HDMI
const char *PicoDeviceName(void);               // and the PicoMite's MM.DEVICE$ it names (NULL: NONE)
int PicoColour(int c);                          // a colour's number as a PicoMite has it: 24 bits (RGB(), MM.INFO)
uint32_t PicoShown(uint32_t c);                 // and as its PIXEL() gives a pixel's in MODES 4 and 5
extern const int PicoCMM1[16];                  // its 16 colours for MAP MAXIMITE and OPTION LEGACY
int PicoIsPC3(void);                            // the name is a PicoMitePC3
int PicoOptionTaken(char *p);                   // OPTION names of its hardware, which do nothing here
int PicoInfo(char *p);                          // its other MM.INFO items: 1 if p is one (iret, sret and targ set)
int PicoCommand(char *p);                       // its commands that are none here (RTC): 1 if p is one, and done
void PicoLoad(void);                            // LOAD and SAVE of a program (cmdline)
void PicoSave(void);
unsigned int FileDataOdd(int fnbr, char *address, unsigned int size, int wr);   // LOAD DATA and SAVE DATA at an odd address
void PicoBlit332(char *p);                      // BLIT MEMORY332
int PicoMaxGP(void);                            // and its MM.INFO(MAX GP)
void PicoModeSet(int mode);
void PicoModeEnd(void);
void PicoOption(char *tp);
void PicoTempEnd(void);                         // a program's OPTION PICOMITE gone (the prompt)
void PicoOptionList(void);
void PicoOptionResolution(char *tp);            // OPTION RESOLUTION
void PicoCurrentList(void);                     // OPTION LIST's CURRENT lines for it
#endif
