/* TTF.h: TrueType fonts (Src/TTF.c) */
#ifndef TTF_H
#define TTF_H

extern unsigned char *FontTable[];
// font i + 1 is a TrueType one: its entry in the table is a header (its cell: "0"'s width, the lines' height) with no characters
// after it. The functions below say 0, and do nothing, if it is someone's DEFINEFONT of no characters
#define TTFONT(i) (FontTable[i] != NULL && FontTable[i][3] == 0)

extern int TTFLoad(char *name, int argc, char **argv);              // LOAD FONT: 0 if name is for the .FNT loader (FileIO.c)
extern int FontArg(char *p);                                        // a font's number where a command takes one, or its name
extern int TTFSize(int font, char *p);                              // TEXT's size, p its argument or NULL: in pixels
extern int TTFDraw(int x, int y, int font, int px, int jh, int jv, int jo, int fc, int bc, char *s);   // TEXT
extern int TTFString(int x, int y, int fnt, int jh, int jv, int jo, int fc, int bc, char *s);          // GUIPrintString
extern int TTFSelect(int font, char *p);                            // FONT's size: 0 if font is not one
extern int TTFClose(char *cmd);                                     // FONT CLOSE: 0 if cmd is not that
extern int TTFPut(char c);                                          // DisplayPutC, in the current font
extern int TTFPrint(const char *s, int n);                          // PRINT, in it: the screen and the other consoles
extern int TTFTyping(int was);                                      // the prompt's font for INPUT's typing, and back
extern void TTFOff(int n);                                          // font n closed, if it is one (LoadFONT)
extern void TTFBack(void);                                          // the font table was made again: they go back in it
extern void TTFDrop(void);                                          // every one gone, and the module (LoaderModuleForget)

#endif
