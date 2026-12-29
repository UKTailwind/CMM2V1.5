# TrueType fonts for the CMM2, coming in 8.00.00RC8

The next release candidate lets MMBasic write with TrueType fonts, the .ttf files that a PC uses, at any size from 6 to 250 pixels and with smooth edges. There is almost nothing new to learn: LOAD FONT loads one, and TEXT, FONT, PRINT and the GUI controls use it.

```
LOAD FONT "DejaVuSerif", 10
TEXT 400, 150, "Colour Maximite 2", "CM", 10, 88, RGB(white), -1
```

These pictures were all drawn by MMBasic on a CMM2 and saved with SAVE PNG:

[picture 1: title]

A background colour of -1 draws only the letters, with their edges mixed into whatever is on the page.

[picture 2: sizes]

One font file gives every size. Four free fonts come with the release: DejaVu Sans, Sans Bold, Serif and Sans Mono. You can add your own .ttf files.

[picture 3: widths]

Whether the letters are all of one width or each have their own is up to the font that you load. Commas in PRINT line up with either.

[picture 4: words]

MM.INFO(TEXT WIDTH t$, font, size) says how wide some text will be, and MM.INFO(TEXT FIT t$, pixels, font, size) how many of its characters go into a width, up to the end of a word. Both work for the built-in fonts too.

[picture 5: weather]

[picture 6: controls]

It works in every colour depth, and has been tested so far on a Generation 1 and a Generation 3. More colours give smoother edges:

[picture 7: depths]

How it works: the fonts are drawn by FreeType, in a module of 90 KB that is loaded from the SD card by the first LOAD FONT, so programs that do not use it lose nothing. You need the ttf folder from the programs zip on the card. A whole line of text takes about as long as in a built-in font: 0.29 ms for 56 letters in 8-bit colour on a Generation 3, where built-in font 4 takes 0.45 ms, and 0.85 ms against 0.68 ms in 12-bit colour.

A few limits: OpenType fonts in .otf files cannot be used, the command prompt and the editor stay in the built-in fonts, and what you type to INPUT appears in the prompt's font.
