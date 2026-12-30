# TrueType Fonts

The folder ttf lets MMBasic write with TrueType fonts, the .ttf files that a PC uses, at any size from 6 to 250 pixels and with smooth edges. It has the module ttf.mod, which draws the letters, and four free fonts: DejaVuSans, DejaVuSans-Bold, DejaVuSerif and DejaVuSansMono.

This chapter is about putting it on the card, and adding fonts of your own from a PC. The commands (LOAD FONT, TEXT, FONT and PRINT) are described in the User Manual, under TrueType Fonts in the chapter Graphics Functions.

It needs firmware 8.00.00RC8 or later.

## Installing It

Copy the folder ttf of the programs zip to the root of the SD card, so that the card has A:/ttf/ttf.mod. This shows what it can do, a key at a time:

```
RUN "A:/ttf/ttfdemo.bas"
```

## Adding Fonts from Your PC

There is nothing to convert or install. Copy the font's file to the folder A:/ttf of the SD card, and MMBasic finds it there by its name.

On Windows:

1. Put the SD card in the PC and open its ttf folder.

2. In another File Explorer window, type C:\Windows\Fonts in the address bar and press Enter. Fonts that you installed only for yourself are in %LOCALAPPDATA%\Microsoft\Windows\Fonts.

3. Choose a font, and copy and paste it into the ttf folder. Windows shows a font by its full name, such as Georgia. The file that arrives has a shorter one, such as georgia.ttf, and a family of fonts brings a file for each of its styles. You can delete those you do not want.

You can also copy one file by its name in a Command Prompt window. This is for a card that the PC calls E:

```
copy C:\Windows\Fonts\georgia.ttf E:\ttf
```

On a Mac, look in /System/Library/Fonts/Supplemental and /Library/Fonts, and on Linux in /usr/share/fonts.

These fonts of Windows have been tried on a Colour Maximite 2:

{widths: 18,14,12,14}
| Font | File | Size | Its bold |
| Arial | arial.ttf | 1,021 KB | arialbd.ttf |
| Comic Sans MS | comic.ttf | 266 KB | comicbd.ttf |
| Consolas (letters all of one width) | consola.ttf | 442 KB | consolab.ttf |
| Courier New (letters all of one width) | cour.ttf | 798 KB | courbd.ttf |
| Georgia | georgia.ttf | 215 KB | georgiab.ttf |
| Segoe Script | segoesc.ttf | 583 KB | segoescb.ttf |
| Times New Roman | times.ttf | 1,163 KB | timesbd.ttf |
| Verdana | verdana.ttf | 238 KB | verdanab.ttf |

The size matters, as a font takes that much of MMBasic's memory while it is loaded. It may be different in your version of Windows. On a Generation 1 load only the fonts you need, and let one go with FONT CLOSE before you load another.

## Whose Font Is It?

A font belongs to whoever made it, and its licence says what you may do with it. **Keep the fonts of your PC to yourself.** Microsoft does not let the fonts that come with Windows be passed on, and many fonts that you buy or download are the same. Do not put their files in a zip with your program, on a web site, or on a card that you give away. The licence may also say which computers you can use a font on: Windows' own are licensed for use with Windows, so look at the terms before you copy one, and decide for yourself.

If you want to share a program that uses a font, use one that may be passed on:

- **The four DejaVu fonts** of the ttf folder. Whoever runs your program has them already.
- **A free font,** such as those at fonts.google.com, most of which are under the SIL Open Font License. Send its licence file with it.

## Using a Font That You Have Added

Give the file's name, without its .ttf:

```
LOAD FONT "georgia", 10, 32
TEXT 400, 100, "Hello from Georgia", "CM", 10
TEXT 400, 200, "And larger", "CM", 10, 72, RGB(yellow), -1
```

10 is the number the font gets, and 32 the height of its lines in pixels. A bold or an italic font is a file and a font of its own: MMBasic does not make them from the plain one.

This writes with a font by its name, and loads it if need be:

```
TEXT 400, 300, "Hello", "CM", "comic", 48
```

A font can be in another folder too. Give its whole path: LOAD FONT "A:/myfonts/georgia.ttf", 10, 32

## Which Files Can Be Used?

{widths: 12,40}
| File | Can it be used? |
| .ttf | Yes |
| .ttc | Yes. It holds several fonts, and the first is used. Give its whole name: LOAD FONT "cambria.ttc", 10 |
| .otf | No |
| .fon | No. These are Windows' old bitmap fonts |
| .woff, .woff2 | No. These are for web pages. The font's own site often has a .ttf of it |

Symbols and scripts such as Greek or Cyrillic can be written if the font has them. The User Manual says how to put accented letters and symbols in a string.

## If It Does Not Work

{widths: 24,30}
| Message | What to do |
| TrueType fonts need A:/ttf/ttf.mod | Copy the ttf folder of the programs zip to the card. The fonts alone are not enough |
| Cannot find the font, or Cannot find | The file is not in A:/ttf or has another name. FILES "A:/ttf/*" shows the names. Use the file's name, not the one that Windows shows |
| is an OpenType font: only TrueType ones can be used | The file is an .otf, or an .otf that was renamed. Look for a .ttf of it |
| is not a TrueType font | The file is of another kind, such as a .fon or a .woff |
| Not enough memory | Close other fonts with FONT CLOSE ALL, or use a font with a smaller file |
