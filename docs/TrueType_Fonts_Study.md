# TrueType fonts for MMBasic on the Colour Maximite 2: a design study

*29 December 2026. A study of what TEXT and PRINT could look like when they draw with a TrueType font. Nothing is in the
firmware. The facts were checked against `v8-dev` at 1722580 and its Release build of 29 December. The pictures were drawn on
the PC. The speed and memory were measured on a G3 with a trial module; no other board has run it.*

Peter, 29 Dec 2026:

> I would like to create a new ttf app for the cmm2 (we can consider the Picomite later) that will allow a Basic user to
> write ttf fonts to the display. RGB332 will allow some level of anti-aliasing, RGB444 more, RGB565 and RGB8888 good
> output. Do a design study for what the Basic TEXT and/or PRINT command might look like to call an app that can output
> using a ttf font.

## Summary

- **TEXT and PRINT keep the syntax they have.** LOAD FONT learns to read a `.ttf` file into a font number, and that number
  then works in TEXT, FONT and PRINT:

  ```basic
  LOAD FONT "A:/ttf/DejaVuSerif-Bold.ttf", 11, 48
  TEXT 400, 20, "Colour Maximite 2", "CT", 11, , RGB(YELLOW)
  FONT 11 : PRINT "PRINT works with it too."
  ```

- **As a second step, a font's name can stand where its number does:** `TEXT 400, 20, t$, "CT", "DejaVuSerif-Bold", 48`.
- **The "app" is a module, `A:/ttf/ttf.mod`,** as `tts.mod` is for PLAY TTS. A `.app` would be read from the card again for
  every line of text.
- **The engine is FreeType,** which the web browser already uses. The trial module is 98 KB.
- **The colour depths come out as you expected.** RGB332 is much better than no smoothing, but greys take a slight tint.
  RGB444 is already good.
- **It fits a G1** as well as a G2 and a G3.
- **It is fast enough on a G3.** A line of text drawn before takes 0.6 ms in 8 bits and 2 ms in 12 or 32, against 0.35 to 0.7 for a
  built-in font. The first time takes 5 to 16 ms. FreeType needs about 80 KB, and 126 KB at most in the test.

## What it would look like

```basic
OPTION EXPLICIT
OPTION DEFAULT INTEGER
CONST t$ = "Colour Maximite 2"
DIM w

MODE 1, 16
CLS
LOAD FONT "A:/ttf/DejaVuSans.ttf", 10, 20
LOAD FONT "A:/ttf/DejaVuSerif-Bold.ttf", 11, 48

TEXT 400, 20, t$, "CT", 11, , RGB(YELLOW)
w = MM.INFO(TEXT WIDTH t$, 11)
LINE 400 - w \ 2, 72, 400 + w \ 2, 72, 2, RGB(YELLOW)

FONT 10
PRINT @(0, 100) "PRINT works with it too."
PRINT "Mode", "Bits", "Shades"
PRINT 1, 8, 10
PRINT 1, 16, 88

LOAD PNG "A:/picture.png", 420, 200
TEXT 600, 255, "Over a picture", "CM", 10, 34, RGB(WHITE), -1
```

![What the example would show, drawn on the PC](TrueType_Fonts_Study_example.png)

## The ways it could be done

| | Form | For | Against |
|---|---|---|---|
| **A** | `LOAD FONT file$, 11, 48`, then `TEXT ..., 11`, `FONT 11`, `PRINT` | Nothing new to learn in TEXT and PRINT. An existing program changes its look by loading a font under a number it already uses. GUI controls get it too | The font has to be loaded first, and the program keeps track of the numbers |
| **B** | `TEXT ..., "DejaVuSerif-Bold", 48` and `FONT "DejaVuSans", 20` | The shortest to write and the easiest to read | The first use stops to read the file. It needs A underneath |
| **C** | A new command: `TTF OPEN`, `TTF TEXT`, `TTF PRINT` | Leaves TEXT and PRINT alone, as SQL and NN do | A second set of commands that do what TEXT and PRINT do. No GUI controls |
| **D** | `USER LOAD "ttf"`, then `USER TEXT ...` | Works with today's firmware | Not a finished form, and it takes the USER slot |
| **E** | `RUN "A:/ttf/ttf.app", ...` for each text | No firmware change | Reads the program and the font (330 to 760 KB) from the card every time. RUN does not evaluate its arguments, so variables cannot be used |

**Recommended: A, then B on top of it.** B only turns a name into a number: it finds the font already loaded, or loads it
under the first free number from 10 to 16. D is the way to try it before the firmware is touched. C and E are not worth
building.

## The syntax in full

### LOAD FONT

```
LOAD FONT file$ [, [#]font [, size [, smooth]]]
```

- **file$:** the firmware tells a TrueType file from a `.FNT` by its first four bytes. A name with no path is looked for in
  the current folder, then `A:/ttf`, then `A:/browser/fonts`.
- **font:** 2 to 5 or 8 to 16, as for DEFINEFONT; 8 if not given, as now.
- **size:** the line height in pixels, 20 if not given. At size 24, lines are 24 pixels apart and MM.INFO(FONTHEIGHT) is
  24, as with a built-in font.
- **smooth:** 1 (if not given) for smooth edges, 0 for sharp ones. Text that will be used as a sprite or a BLIT with a
  transparent colour wants 0, or it gets a dark rim.
- `LOAD FONT file$` with a `.FNT` file works as it does today. More than one argument is an error now, so no working
  program changes.
- The same file under two numbers is kept in memory once.
- `FONT CLOSE font` and `FONT CLOSE ALL` give the memory back. RUN, NEW and CHAIN do too, as for any loaded font.

### TEXT

```
TEXT x, y, text$ [, align$] [, font] [, size] [, c] [, bc]
```

These are the arguments it has now. For a TrueType font:

- **size** is where the scale is. Existing programs often write a scale of 1 there, so 1 to 5 multiply the size the font was
  loaded with, and 6 or more is a height in pixels.
- **align$** is as now, with the text's real width used for C and R. The turned directions (I, U and D) work.
- **bc** not given, or a colour: the text's box is filled first, as now. **bc of -1:** the edges are blended into whatever is
  on the page.
- The print position is left at the end of the text, as now, so a line can go on in another font or colour.

### FONT and PRINT

```
FONT [#]font [, size]
PRINT ...
PRINT @(x, y [, mode]) ...
```

| | With a built-in font | With a TrueType font |
|---|---|---|
| Each character's width | All the same | Its own, with kerning |
| A comma in PRINT | To the next 8th column | To the next stop, 8 widths of "0" apart, so columns still line up |
| TAB(n) | Lines up | Does not line up, as it counts characters. Use commas, PRINT @ or a monospaced font |
| The right-hand edge | A new line | A new line, before the character that does not fit |
| MM.INFO(FONTWIDTH) | The width | The width of "0" |
| The serial and telnet consoles | The text | The same text |
| PRINT @'s modes | 0 to 7 | The same |

Two limits:

- **INPUT and LINE INPUT** show the typing in the prompt's font. The line editor steps back one fixed width at a time
  (`Src/main.c`, from line 4803), which is wrong for letters of different widths.
- **FONT with a TrueType number at the command prompt** is an error, for the same reason. TEXT works there.

### How wide a text is

A program can no longer multiply LEN() by the font's width, so it needs to ask:

```
MM.INFO(TEXT WIDTH text$ [, font [, size]])          the width in pixels
MM.INFO(TEXT FIT text$, pixels [, font [, size]])    how many characters fit, ending after a space if it can
```

Both work for the built-in fonts too. They need no new function token, of which only 0xFE is left. TEXT FIT is all that
word wrap takes:

```basic
SUB Para(t$, x, y, w, fnt, h)
  LOCAL s$ = t$, n, y1 = y
  DO WHILE LEN(s$) > 0
    n = MAX(1, MM.INFO(TEXT FIT s$, w, fnt))
    TEXT x, y1, LEFT$(s$, n), "LT", fnt
    s$ = MID$(s$, n + 1)
    INC y1, h
  LOOP
END SUB
```

### Accents and symbols

A string that is valid UTF-8 is read as UTF-8, which is what a web page, JSON or a text file gives. Anything else is read as
Windows-1252, so `CHR$(233)` is é and `CHR$(176)` is the degree sign. PLAY TTS reads the same two for its text files.
A character the font does not have shows as the font's empty box.

## The colour depths

![The same text in each colour depth, three times its size](TrueType_Fonts_Study_depths.png)

Counted on the PC with FreeType's 256 levels of coverage, put through each depth's own pixel format:

| Depth | White on black | Yellow on blue | Result |
|---|---|---|---|
| 1 and 4 bits | 2 shades | 2 shades | Drawn sharp. The 16 colours have no greys, so blending would give green edges |
| 8 bits, RGB332 | 10 | 8 | Clearly smoother. Greys take a slight blue or yellow tint, as blue has 4 levels and red and green have 8 |
| 12 bits, RGB444 | 16 | 16 | Good, with no tint on greys |
| 16 bits, RGB565 | 88 | 88 | Hard to tell from 32 bits |
| 32 bits (not on a G1) | 256 | 256 | The best there is |

Three things the drawing must do:

- **Round to the nearest colour, not cut.** DrawPixel8 cuts off the low bits. For blended edges that makes the largest
  error 63 of 255; rounding makes it 42.
- **In 12 bits, and only there, use the pixel's own transparency.** Text with bc of -1 on a clear part of page 1 should store its edges as
  part-transparent, so that the display blends them over page 0. Blending them with black would give a dark rim.
- **In 8 bits, assume the standard colours.** A program that has changed them with MAP should load its font with smooth 0.

## The module

- **`A:/ttf/ttf.mod`** holds FreeType and the drawing. The first `LOAD FONT` of a TrueType file loads it, and it goes with
  the heap, as `tts.mod` does.
- **The firmware reads the font file** into BASIC's heap and gives the module its address. The module opens no files.
- **It must run on its own stack, as PLAY TTS's does.** FreeType's rasteriser puts a 16 KB buffer on the stack, and
  BASIC's stack is 18 KB. So it cannot be called as a USER, NN or GIT module is.
- **Drawn letters are kept,** by font, size and letter, so that each is worked out once.
- **The interface is a small header, `ttfmod.h`,** with nothing of the CMM2 in it: open, close, measure, draw. That is how
  `ttsmod.h` came to serve both machines, and it leaves the PicoMite open.

### Memory

| | Size |
|---|---|
| Trial module, TrueType only | 97,660 bytes |
| Trial module, TrueType and OpenType (`.otf`) | 163,140 bytes |
| DejaVu fonts, each | 332 to 757 KB of the heap while loaded |
| The heap | 4 MB on a G1 (3 MB with OPTION COMPILE ON), 15 MB on a G2 |

Modules run from a 512 KB window that they share, and each also takes its stack and 64 KB for alignment:

- TrueType only needs about 190 KB there and PLAY TTS 266 KB, so both fit.
- With `.otf` it needs about 252 KB, and then it does **not** fit beside PLAY TTS. Hence TrueType only at first.
- Even without it, those two leave no room for NN, GIT or a USER module at the same time.

### What changes in the firmware

Flash is tight: 2,488 bytes are free in bank 1, 312 in `.bank2` and 14,944 in `.net` (6,136 and 808 in the first two with the keyboard tables in smaller types, 29 December 2026). So the code goes in a new
`Src/TTF.c` in `.net`, beside `TTS.c`, and bank 1 gets only a test and a call in each of these places:

| Where | What |
|---|---|
| `LoadFONT` (`FileIO.c`) | The new arguments, and TrueType files |
| `cmd_text` (`Draw.c`) | A TrueType font's text goes to the module |
| `cmd_font` (`Draw.c`) | The size, and FONT CLOSE |
| `GUIPrintString` (`Draw.c`) | The same for GUI controls and loadable programs |
| `DisplayPutC` (`SPI-LCD.c`) | PRINT's characters |
| `WebInfo` (`WebMite_cmm2.c`, already in `.net`) | TEXT WIDTH and TEXT FIT |
| `LOADER_MODS` (`Loader.h`) | A slot for the module, beside those of SQL, USER, NN, GIT and TTS, so that a program can have its own USER module too |
| `LoaderModuleForget` (`Loader.c`) | The fonts forgotten with the heap |

- `FontTable[n]` keeps a small valid header with the font's cell size. Code that reads a width from the table then goes on
  working, and draws spaces at worst.
- The size is kept with the font number, as `gui_font` has only four bits for a scale. Threads that use the same number
  therefore share its size.
- PRINT sends one character at a time and fills the background behind each. The last letter's overhang (an italic f) has
  to be drawn again after the next one's background.

### Fonts and licences

The browser's eight DejaVu files are already in the programs zip and free to give away. `A:/ttf` could have four of them:
Sans, Sans Bold, Sans Mono and Serif. FreeType's and DejaVu's licences are in the zip too. Windows' own fonts would work
from a user's card, but we cannot supply them.

## Measured on a G3

29 December 2026, with the trial module (a USER module, so no firmware change; it is not kept in the repository) on a G3 at 480 MHz, 800x600,
DejaVu fonts. Times in milliseconds. "First" is a size not used before, no letter of it kept, one
draw, by the module's own clock. "Again" is the mean of 20 whole statements.

| | 8 bits | 12 bits | 16 bits | 32 bits |
|---|---|---|---|---|
| 43 characters 20 high, first | 4.9 | 15.8 | 6.7 | 13.5 |
| The same, again | 0.56 | 2.1 | 0.85 | 2.0 |
| The same with bc -1, again | 0.80 | 3.0 | 1.4 | 3.4 |
| A built-in font (4), 43 characters | 0.35 | 0.53 | 0.36 | 0.70 |
| "Colour Maximite 2", 48 high, first | 3.9 | 13.3 | 5.7 | 12.4 |
| The same, again | 0.93 | 3.8 | 1.6 | 3.8 |
| A screen of text (30 lines, 2,550 characters), first | 31 | 117 | 49 | 111 |
| The same, again | 26 | 101 | 43 | 100 |
| The same in built-in font 4 | 19 | 29 | 20 | 38 |

- **It is quick enough.** In 8 and 16 bits a line that has been drawn before takes about twice a built-in font's time, and in 12 and
  32 bits three to four times.
- **12 and 32 bits are slower throughout,** FreeType's own work too (4.3 ms in 8 bits, 13.4 in 12). The likely reason is that the
  display then reads four bytes a pixel from the SDRAM, where the module's code, stack and heap are. Not proven. Its inner loops
  and stack in internal RAM might win much of it back; that has not been tried.
- **PRINT must not go letter by letter.** One kept letter takes 0.044 ms in the module (a built-in font's whole statement 0.016), so
  a screen of 2,550 would take 112 ms against 26 as lines. PRINT's text should go to the module in runs.
- **Hinting is over half of a first draw:** 28 letters at 20 high take 4.4 ms with it and 1.9 without.
- **Loading a font takes 0.24 to 0.53 s,** nearly all of it reading the card.

| Memory | |
|---|---|
| FreeType with one to four fonts open | 72 to 80 KB, and up to 126 KB while it draws at 150 high |
| Its stack | 17.8 KB, so BASIC's 18 KB would not have done |
| The 95 ASCII letters kept, by height | 20: 11 to 14 KB. 48: 50 to 67 KB. 100: 209 to 276 KB. 150: 465 to 616 KB |
| The trial's part of the 512 KB window | 214 KB, with a 40 KB stack. 24 KB would do, and then 198 KB |

- **Large letters must not all be kept:** 95 letters at 200 high did not fit the trial's 1 MB heap. If letters over about 64 high are
  drawn afresh each time, a heap of 256 KB should be enough. That is worked out, not tried.
- **It fits beside PLAY TTS** (266 KB) in the window by these sizes. The two have not been loaded together.

**The drawing is right.** A test page of nine texts drawn on the G3 was the same as the PC's in all four depths, every pixel of
480,000. That found one mistake, since put right and checked on the PC only: in 32 bits the display ignores a pixel's transparency, which
CLS leaves at 0, so edges must be blended there as if the page were solid.

**One limit in 12 bits:** SAVE IMAGE in a program leaves out a pixel's transparency, so text with bc of -1 on a page cleared by CLS is
smooth on the screen and jagged in the file. Blending over the background colour on page 0 would cure it.

**Not measured:** a G1 and a G2, FONT and PRINT, and any mode but 800x600.

## As built (29 December 2026, for RC8)

Peter decided on 29 December that the fonts go into RC8. The firmware's part is `Src/TTF.c` (with a line or two in LOAD FONT, TEXT,
FONT, PRINT, GUIPrintString, DisplayPutC, MM.INFO, INPUT and the loader), the module is `apps/ttf/ttf_mod.c`, and the table between
them is `Inc/ttfmod.h`. The syntax is as above. The user's guide is `apps/ttf/ttf_guide.md`.

One line of 56 characters 16 high, its letters kept already, as whole BASIC statements in 800x600, in milliseconds:

| | 8 bits | 12 bits | 16 bits | 32 bits |
|---|---|---|---|---|
| G3, on a colour | 0.29 | 0.85 | 0.42 | 0.91 |
| G3, over the page (bc -1) | 0.44 | 1.78 | 0.65 | 2.56 |
| G3, built-in font 4 | 0.45 | 0.68 | 0.50 | 0.91 |
| G1, on a colour | 0.34 | 1.19 | 0.50 | none |
| G1, over the page | 0.51 | 3.39 | 1.13 | none |
| G1, built-in font 4 | 0.54 | 1.41 | 0.57 | none |

The module makes each row of the whole line and copies it to the page once. (The trial's table above is of another line and size, so
the two cannot be compared number by number.)

- **The module** is 92 KB on the card. It takes 203 KB of the 512 KB window and 256 KB of BASIC's heap, and runs beside PLAY TTS.
- **Flash:** 6.5 KB of the network's part of bank 2, and next to nothing of bank 1.
- **What was found on the way:** MMBasic clears bit 7 of a program's text as it loads it, so accented letters between quotes in a
  program do not work in any font: CHR$ or OPTION ESCAPE gives them. And the font table is made again for every line typed at the
  prompt, so a font loaded there is put back in it each time (`TTFBack`).
- **Tested** on a G3 (1, 4, 8, 12, 16 and 32 bits) and a G1 (1, 8, 12 and 16) with `apps/ttf/test`, and on a PC with
  `python apps/ttf/make.py test` (23,450 checks). **Not tested: a G2.**

## Peter's decisions

Peter agreed to all five recommendations on 29 December 2026.

| | Question | Decided |
|---|---|---|
| **Q1** | Font numbers (A), names (B), or both? | Both, numbers first |
| **Q2** | Is the size the line height, or the point size a PC uses? At a PC's 24, DejaVu's lines are 28 apart | The line height, as built-in fonts are described |
| **Q3** | TEXT's scale argument: 1 to 5 multiply, 6 or more is pixels? | Yes. The other way is pixels only, and then a program that writes 1 there gets an error |
| **Q4** | Leave out `.otf` at first? | Yes, for the room beside PLAY TTS |
| **Q5** | INPUT and the prompt stay in built-in fonts? | Yes |

## Steps

1. **A trial with no firmware change.** *Done on the G3, 29 December 2026 (above).*
2. **LOAD FONT, TEXT and MM.INFO** in the firmware, with tests in the conformance suite (`cap/ttf.bas`). *Done.*
3. **FONT and PRINT.** *Done.*
4. **Names in place of numbers.** *Done.*
5. **HELP, the manual, the App User Guide and the programs zip.** *HELP and the zip's README are done, and the guide's text is in
   `apps/ttf/ttf_guide.md`. The manual and the App User Guide are to be done with the release.*

## Left for later

- **The PicoMite.** Its TEXT has the same arguments, but it has no LOAD FONT, so that would be new there.
- **An alignment by the baseline,** for different sizes on one line.
- **A LONGSTRING in TEXT.**
- **`.otf` fonts,** if the loader's 64 KB for alignment can be cut down.
- **Kerning from newer fonts.** FreeType reads the older `kern` table as built now, which DejaVu Sans and Serif have. Many
  newer fonts have only the `GPOS` one, which is a build option.
