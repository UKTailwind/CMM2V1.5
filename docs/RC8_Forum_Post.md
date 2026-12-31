# Colour Maximite 2: MMBasic 8.00.00RC8, the eighth release candidate of version 8

*DRAFT: not released yet, not to be posted.*

**https://github.com/UKTailwind/CMM2V1.5/releases/tag/v8.00.00RC8**

The eighth release candidate of version 8 of MMBasic for the Colour Maximite 2 is on GitHub. It is the latest release, and takes over from 8.00.00RC7. One firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

## What is new since 8.00.00RC7

- **Your programs can print.** Open "LPT1:" as you would a file, and what you write to it comes out of a printer on your network when you close it.
- **printer.app prints by itself too:** listings, text files, and JPG, PNG and BMP pictures, on A4 or US letter paper.
- **TrueType fonts.** TEXT, FONT, PRINT and the GUI controls can write with the .ttf files that a PC uses, at any size from 6 to 250 pixels, with smooth edges. Four free fonts come with the programs zip, in its **ttf** folder, which goes on the card as A:/ttf. The App User Guide says how to add fonts from your PC for your own use.
- **More listings can go to a file or the printer.** LIST VARIABLES, OPTIONS, PAGES, TYPE, COMMANDS, FUNCTIONS and COLLISIONS, and MEMORY, now take a file number, as LIST PINS #1 did already.
- **HELP has every command.** It is now made from the User Manual. The old list was typed by hand, and lacked many, such as LIBRARY, FLASH, TILEMAP, CHAIN and TRIM$.
- **The WiFi joins again by itself** when the network has been away, after a router restarts for example. Your program and its web server run on meanwhile. Before, a program could wait for the network for ever.
- **A ZX81 and ZX80 emulator** is in the programs zip. It is Ian Jordan's picozx81, at the ZX81's full speed.
- **The Game Boy and Game Boy Color emulator** that I posted by itself is now in the programs zip too. It is DnCraptor's pico-gameboy. Add your own games.

This prints a reading and the state of the I/O pins:

```
OPEN "LPT1:" FOR OUTPUT AS #1
PRINT #1, "Temperature: "; t
LIST PINS #1
CLOSE #1
```

## Fixed

Nearly all of these faults are in earlier versions too.

- **The picture slipping sideways in the large video modes,** 1280x720 above all, while a program copied pages on a Generation 2 or 3. Each line was drawn a little further to the right than the one above it.
- **An array with the same name as a command.** If your program has an array called cc%(), the line cc%(1) = 5 was taken as the CC command and gave "Syntax". So a program that used to run could stop when a later version added a command. An array now works whatever commands there are, as long as you use it with its type letter: %, ! or $. A few names, such as TIMER and DATA, stay reserved. Without the letter, cc(1) = 5 is still the CC command: add the letter, or write LET cc(1) = 5.
- **LOAD CONTEXT and SAVE CONTEXT CLEAR inside a loop** could end the loop early or never, or spoil another variable.
- **LOAD FONT with a .FNT file** had four faults. The main one: a font loaded at the prompt was lost at the next line typed.
- **The editor drew the screen shifted sideways** after End on a long line and then some other keys, and a mouse click in Tera Term then put the cursor on the wrong character. Thank you to Frank N. Furter for reporting the first.
- **Sending many files by TFTP** to a Colour Maximite 2 waiting at its prompt used up its internal memory: after about 250 files one failed with "Not enough internal memory".
- **Wrong results when an argument is worked out with a function, joined strings or a FUNCTION of your own.** FORMAT$(LEN(STR$(12345)),"%g") gave 12345, not 5. I had all of MMBasic searched for more of the same kind and more than 30 are corrected, in FORMAT$, BIN2STR$, DATETIME$, DAY$, JSON$, INSTR, ABS, EVAL, CALL( and others: the release notes list them.
- **A FUNCTION in an argument was called twice** by READ, MID$(...) =, DIM, TIME$ =, PAUSE (when an interrupt came) and drawing commands such as BOX and PIXEL. With NextOne() adding 1 to a counter and returning it, READ a(NextOne()) filled a(2), and now fills a(1).
- **A string that a FUNCTION changes in the same statement** gave its new text. If s$ is "old", and Change$() sets s$ to "new" and returns "-end", then PRINT s$ + Change$() printed new-end. It now prints old-end, as it always has with numbers.
- **READ of a text too long for its string** wrote over whatever came after the string, and could restart the computer. ARRAY SET did the same with a text too long for the array. Both are now only errors.
- **CIRCLE with a tiny radius, a thick line and no fill** could restart the computer: CIRCLE 300, 200, 1, 100 did, and so could a circle that grows from a radius of 0 with a thick line.
- **Text printed just before CHAIN or RUN** was partly lost on a serial console.
- **PAUSE between THEN and ELSE on one line,** as in IF a = 1 THEN PAUSE 300 ELSE PRINT "no", stopped the program with "Invalid character" if an interrupt such as SETTICK's came during the pause.
- **SQL(SELECT ...) into an array of structures** ran out of memory before the 80th row.
- **ON ERROR SKIP before a SUB call with an argument that fails** could make the SUB you were in return twice, and clear the program's variables.
- **A web server program** no longer stops with "No response to request" when it is slow to answer: that is only a warning now. Large pages through the USB Wi-Fi adapter are no longer cut short.
- **More than 80 smaller faults,** a list I had kept of all those known and not yet corrected. Among them:
  - DIM s AS STRING LENGTH 10 ignored the LENGTH.
  - CONTINUE did nothing after LIST or FILES.
  - A SUB given an element of an array could write past the array's end.
  - PLAY TTS with an interrupt could wait for ever.
  - WS2812 with one LED, GAMEPAD COLOUR and COLOUR MAP refused RGB(red).
  - BOX one pixel wide or high drew nothing.
  - TFTP refused new transfers for a time after a lost packet.
  - A second telnet client could leave you with no console.

  The release notes have the rest, and the problems that are still there.

## Setting up a printer

Copy the **printer** folder of the new programs zip to the root of the SD card. Then tell the program once what your printer is, with your printer's own address in place of the one here. Use one of these three lines.

An Epson inkjet that takes ESC/P-R:

```
RUN "A:/printer/printer.app", "-a 192.168.1.20"
```

Any make that has AirPrint or IPP Everywhere, as most sold since about 2012 have:

```
RUN "A:/printer/printer.app", "-a ipp:192.168.1.20"
```

A laser printer that takes PCL:

```
RUN "A:/printer/printer.app", "-p pcl -a 192.168.1.20"
```

It has printed so far on an Epson PX720WD, ET-7700 and XP-3100, an HP Color LaserJet Pro M252n and ENVY 6400, a Canon TS8351a and a Lexmark C431adw. Thank you to Gerald, Romeo, Jim, Joachim and Tom for trying it on theirs. If yours is not one of these, please tell me how it goes. The App User Guide has a chapter on it, Printing, with the rest.

## What to watch for

- **Generation 2 owners, please read this one.** The main memory of a Generation 2 or 3 is now read with a faster timing. It is within what the memory chip is specified for, and ran for 30 minutes under load on a Generation 2 and on a Generation 3 without an error. That is still only a few boards. If yours restarts, stops, or shows wrong pixels where RC7 did not, please tell me, and go back to RC7.
- **CLOSE of LPT1:** waits until the printer has everything, and stops any sound that is playing. If a program ends without CLOSE, nothing is printed.
- **LPT1: takes only text.** To print the screen, save it with SAVE IMAGE and give the file to printer.app.
- **ERASE and REDIM are now errors inside a FUNCTION,** because the statement that called it may still be using the array, and its value could go into memory that had been given back. They work in a SUB as before, except on an array that the SUB was given as an argument. An interrupt that comes while a FUNCTION is running counts as inside it. If a FUNCTION of yours uses them, move them into a SUB and call that first. SAVE CONTEXT CLEAR and LOAD CONTEXT follow the same rule.
- **EXIT FOR, EXIT DO, CONTINUE FOR and CONTINUE DO inside a SUB** now work only on a loop in that same SUB. They used to end the loop of the program that called it, and that is now an error. If a SUB of yours relies on it, let it set a flag, and test the flag in the loop.
- **A variable that something still uses in the background,** such as PLAY ARRAY, MATH PID, IR or the ADC, can no longer be erased: "A is in use by PID". Stop it first.
- **Circles drawn from arrays** are one pixel larger in radius, which is now the radius you give. **STEPPER GCODE G92** had its sign the wrong way round. If a program of yours made up for either, take that out.
- **A Generation 1** can still show the slipping picture in its largest modes. The cure made copying much slower in one of them, so it is left as it was.

## The programs zip

New: **printer**, **ttf**, **zx81** and **gameboy**. If you already have gameboy from Game_Boy_Emulator.zip, it is the same program. The ZX81's ROMs are still copyright and are not in the zip, but **roms.bas** now fetches them. RC7's zip was replaced twice on 27 December. If yours is older than that, **atarist** (the screen after you leave the Atari ST emulator) and **quest** (Full Throttle's pictures after a video) are corrected too. Nothing else has changed.

## The USB Wi-Fi adapter: new firmware, 0.8

If you use a Pico W or a Pico 2 W as the USB Wi-Fi adapter, please load version 0.8 on it. With the older ones a web server on the Colour Maximite 2 could be out of reach for up to two minutes after a restart. Hold down the adapter's BOOTSEL button while you plug it into a PC, and copy **usbwifi_adapter_picow_v0.8.uf2** or **usbwifi_adapter_pico2w_v0.8.uf2** to the drive that appears.

## Before you update

Save the options first, and the program in memory to the SD card:

```
OPTION DISK SAVE "A:/myoptions"
```

Write the firmware, then:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved under RC7 loads into RC8 as it is, and the flash library comes back with it. The console runs at 115200 baud until the options are loaded. Coming from version 7, read "Before you update" in 8.00.00b1's notes (in Release_Notes_8.00.00RC8_full.md) first.

## Tested

The conformance suite passed on a Generation 1, a Generation 2 and a Generation 3, with no failures: 2,522 checks passed on each. Printing from BASIC, the TrueType fonts and the editor's corrections were tried on all three as well. The cure for the slipping picture was measured on a Generation 3. The ZX81 has been run on a Generation 3 and, briefly, on the other two. The Game Boy ran at full speed on all three. Both were worked from the serial console, so I would like to hear how they do with a USB keyboard or a gamepad.

The full release notes are in the next post and on GitHub, with how each change was tested and the known problems. Please report problems here, or as an issue at https://github.com/UKTailwind/CMM2V1.5/issues.
