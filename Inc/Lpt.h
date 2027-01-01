/* OPEN "LPT1:", the printer: Src/Lpt.c */
#ifndef LPT_HEADER
#define LPT_HEADER
extern int LptFnbr;                                 // LPT1:'s file number, or 0
extern void LptOpen(char *name, char *mode, char *ffnbr);   // OPEN's: the string "LPT1:...", the mode's word, the file number
extern void LptClose(void);                         // CLOSE's, for the file number LptFnbr
extern void LptListed(int fnbr, char *path);        // LIST ALL #fnbr's, once the file listed is open
extern void LptPut(char *s, int n);                 // what is written to LptFnbr: its tabs as OPTION TAB's spaces
#endif
