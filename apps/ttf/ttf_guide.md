# TrueType fonts

*Colour Maximite 2, all three generations, MMBasic 8.00.00RC8 or later*

MMBasic can write with TrueType fonts, the .ttf files that a PC uses: any size from 6 to 250 pixels, with smooth edges, in any colour and over any picture. LOAD FONT, TEXT, FONT and PRINT do it; there are no new commands to learn but FONT CLOSE.

    LOAD FONT "DejaVuSans"
    TEXT 400, 100, "Hello", "CM", 8, 60, RGB(yellow), -1

## What it needs

The folder `ttf` of the programs zip, copied to the SD card as `A:/ttf`. It holds the module `ttf.mod`, which draws the letters, and four free fonts:

| File | What it is |
|---|---|
| `DejaVuSans.ttf` | Plain letters, each of its own width |
| `DejaVuSans-Bold.ttf` | The same, bold |
| `DejaVuSerif.ttf` | Letters with serifs, each of its own width |
| `DejaVuSansMono.ttf` | Letters all of one width |

Other .ttf files can be put there too, if their licence lets you. OpenType fonts whose files end in .otf cannot be used.

`RUN "A:/ttf/ttfdemo.bas"` shows what can be done.

## Loading a font

    LOAD FONT file$ [, [#]font [, size [, smooth]]]

- `file$`: a name with no folder is looked for in the current folder, then in `A:/ttf`, then in `A:/browser/fonts`. The `.ttf` can be left out.
- `font`: its number, 2 to 5 or 8 to 16. It is 8 if none is given. A built-in font with that number comes back when the TrueType one is closed.
- `size`: the height of its lines in pixels, 6 to 250. It is 20 if none is given.
- `smooth`: 1 (the default) for smooth edges, 0 for sharp ones.

A font file in MMBasic's own form (.FNT) still loads into font 8 with `LOAD FONT file$`, in place of the one loaded there before.

A font stays loaded until the next RUN or NEW, or FONT CLOSE (for a TrueType one). That is the same for one loaded in a program and one loaded at the command prompt.

**Fixed or proportional letters.** There is no setting for this: it is how the font is made. Load `DejaVuSansMono` for letters that are all of one width, or one of the others for letters that each have their own.

## Writing with it

    TEXT x, y, text$ [, align$] [, font] [, size] [, colour] [, background]
    FONT [#]font [, size]

- `font` can be the font's name in quotes in place of its number: `TEXT 400, 20, t$, "CT", "DejaVuSerif", 48`. If the font is not loaded yet, this loads it, as the first free number from 10 to 16.
- `size` from 1 to 5 multiplies the size that the font was loaded with, and 6 to 250 is the height in pixels. Left out, it is the size it was loaded with (in TEXT, the size that FONT gave if it is the current font).
- `background` of -1 draws only the letters, over what is on the page, their edges mixed with it.
- The alignments and turns of TEXT (`"CM"`, `"LTU"` and so on) work as they do with the built-in fonts.

After FONT, PRINT writes with the font too, and so do the GUI controls that are made after it:

- A comma goes to the next stop. The stops are eight widths of "0" apart, so columns line up.
- TAB(n) and spaces do not make columns with a proportional font, as they count characters. Use commas, PRINT @ or DejaVuSansMono.
- A line that is too long goes on to the next one, before the character that does not fit.
- What is typed to INPUT and LINE INPUT appears in the prompt's font.

FONT at the command prompt takes built-in fonts only. TEXT works there with any.

## How wide is it?

    MM.INFO(TEXT WIDTH text$ [, font [, size]])
    MM.INFO(TEXT FIT text$, pixels [, font [, size]])

The first is the width of the text in pixels. The second is how many of its characters go into that many pixels, up to the end of a word if there is one. They work with the built-in fonts too. This sets a paragraph:

    DO WHILE t$ <> ""
      n = MM.INFO(TEXT FIT t$, 300, 8, 24)
      TEXT 20, y, LEFT$(t$, n), "LT", 8, 24, RGB(white), -1
      t$ = MID$(t$, n + 1)
      y = y + 24
    LOOP

## Accents and other letters

MMBasic keeps only the plain characters of a program's own text, so é or ° between quotes in a program does not arrive as it was typed. Give its number instead, with CHR$ or, after OPTION ESCAPE, with a backslash and three figures:

    TEXT 10, 10, "21.5" + CHR$(176) + "C", "LT", 8
    OPTION ESCAPE
    TEXT 10, 50, "21.5\176C, 4.50 \128, caf\233", "LT", 8

| | | | | | |
|---|---|---|---|---|---|
| ° 176 | € 128 | £ 163 | © 169 | ± 177 | µ 181 |
| é 233 | è 232 | ê 234 | à 224 | ç 231 | ñ 241 |
| ä 228 | ö 246 | ü 252 | ß 223 | å 229 | ø 248 |
| ½ 189 | ² 178 | × 215 | ÷ 247 | – 150 | • 149 |

These are the numbers of Windows-1252. Text that a program reads from a file or gets from the network may be in UTF-8 too: a string whose bytes are all valid UTF-8 is shown as that, with every letter that the font has.

## If something is wrong

- *TrueType fonts need A:/ttf/ttf.mod*: the `ttf` folder of the programs zip is not on the card.
- *Font 8 is the prompt's*: 8 is the font of the command prompt (FONT 8 there, or OPTION DEFAULT MODE's). Give the TrueType font another number.

## Closing a font

    FONT CLOSE [#]font | name$ | ALL

This gives its memory back. All are closed by the next RUN or NEW.

## Memory

A font takes the size of its file (340 to 760 KB for the four here), and the same file loaded under two numbers takes it once. The module takes about 200 KB of the memory that loadable modules use, and 256 KB of the program's. On a Generation 1, whose memory is smaller (3.2 MB for BASIC in 8 bits), load only the fonts that you need: LOAD FONT ends in the error "Not enough memory" if one does not fit.

## Colour depths

It works in every colour depth. The more colours a mode has, the smoother the edges: in 1 bit and 4 bits they are sharp, in 8 bits a little smooth, and in 12, 16 and 32 bits smooth. In 12 bits, a page that CLS has cleared with no colour is transparent, and the edges of the letters stay partly transparent over it: for smooth letters in a picture saved from such a page, clear it with a colour first, `CLS RGB(black)`.

## Speed

The time to write a line of 56 letters, 16 pixels high, in milliseconds (a Generation 3 at 480 MHz, 800 x 600):

| Colour depth | TrueType, on a colour | Over a picture (-1) | Built-in font 4 |
|---|---|---|---|
| 8 bits | 0.29 | 0.44 | 0.45 |
| 12 bits | 0.85 | 1.78 | 0.68 |
| 16 bits | 0.42 | 0.65 | 0.50 |
| 32 bits | 0.91 | 2.56 | 0.91 |

A Generation 1 takes about 0.34 in 8 bits, 0.50 in 16 and 1.19 in 12. The first use of each letter at a size takes longer. Letters over 64 pixels high are drawn afresh each time, and one letter at a time is slower than in a built-in font.

## Thanks

The letters are drawn by FreeType 2.15.0 (www.freetype.org), under the FreeType License. The DejaVu fonts are by the DejaVu Fonts team, from Bitstream Vera, and are free to use and pass on. Their licences are in `A:/ttf`.
