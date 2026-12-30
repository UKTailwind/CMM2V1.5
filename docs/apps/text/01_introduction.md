# Introduction

Your Colour Maximite 2 can run much more than MMBasic. This guide covers the programs that come with the firmware: games, emulators, a C compiler, MicroPython, Forth, a terminal, a word processor, a spreadsheet, a web browser, an internet radio that also plays podcasts, a band that plays your songs, a voice that reads out what you type, printing on a network printer, curl for fetching from the internet, zip, unzip, gzip and tar for archives, neural networks that recognise digits drawn on the screen and what is in a photograph, SQL databases, and GitHub, to keep your programs on the internet. It tells you how to install each one, start it, use it and leave it.

You do not need to be a programmer to use any of them, apart from the C compiler, MicroPython and zeptoforth. If you want to write programs of this kind yourself, that is what the companion manual *Colour Maximite 2 Loadable Programs* is for.

## What Is Here

{widths: 13,27,12}
| Program | What it does | Folder |
| MicroPython | Python, with the screen, sound and I/O pins | A:/ |
| Doom | The classic game, with the free Freedoom game data | A:/Doom |
| Heretic | Raven Software's game, with its shareware episode | A:/heretic |
| Hexen | Raven Software's Hexen: Beyond Heretic, with your own game data | A:/hexen |
| Quake | id Software's game, with its shareware episode | A:/quake |
| ScummVM | Classic adventure games from LucasArts, Sierra and others | A:/quest |
| NES | A Nintendo Entertainment System emulator, with two free games | A:/nes |
| Game Boy | The Game Boy and Game Boy Color emulator pico-gameboy, with your own games | A:/gameboy |
| ZX Spectrum | A 48K and 128K Spectrum emulator | A:/spectrum |
| ZX81 and ZX80 | The Sinclair ZX81 and ZX80 emulator picozx81, with your own ROM | A:/zx81 |
| Amstrad CPC | A 464, 664 and 6128 emulator | A:/cpc |
| Commodore 64 | A C64 emulator, with its 1541 disk drive | A:/c64 |
| Atari 8-bit | The Atari 400/800, XL/XE and 5200 emulator atari800 | A:/atari800 |
| Apple //e | An Apple //e emulator, with two Disk II drives | A:/apple2 |
| Amiga 500 | An Amiga 500 emulator, with your own Kickstart and disks | A:/amiga |
| Atari ST | An Atari ST emulator, with the free EmuTOS, or your own TOS | A:/atarist |
| TRS-80 | The TRS-80 Model I, III, 4 and 4P emulator sdltrs | A:/trs80 |
| BBC Micro | The BBC Model B and BBC Master 128 emulator B-em | A:/bbc |
| Jupiter Ace | The Jupiter Ace, which runs Forth, by the emulator pico-jupiter-ace | A:/ace |
| Dragon | The Dragon 32 and Dragon 64 emulator XRoar, with DragonDOS disks | A:/dragon |
| MSX | The MSX and MSX2 by the emulator esp32msx, with a free BIOS for cartridge games | A:/msx |
| Acorn Atom | Acorn's first home computer, of 1980, by the emulator Atomulator, with your own ROMs | A:/atom |
| Acorn Electron | The Electron emulator esp32electron, with your own ROMs | A:/electron |
| CP/M | CP/M 2.2 on RunCPM, with CP/M's tools, Microsoft BASIC and assemblers | A:/cpm |
| 386 PC | A PC that runs FreeDOS, MS-DOS, Windows 3.1 and Windows 95 | A:/pc386 |
| C compiler | Compiles C and MMBasic programs on the machine itself | A:/cc |
| VT100 terminal | Makes the Colour Maximite 2 the screen and keyboard of a PicoMite or other computer | A:/vt100 |
| zeptoforth | A Forth with tasks, double precision and a screen editor | A:/zeptoforth |
| WordGrinder | A word processor, with spelling on a Generation 2 | A:/wordgrinder |
| sc-im | A spreadsheet, worked from the keyboard as the vi editor is | A:/scim |
| curl | Fetches files and pages from the internet, and sends forms, over HTTP and HTTPS | A:/curl |
| zip, unzip, gzip, tar | Make and unpack .zip, .gz, .tar and .tar.gz archives | A:/zip |
| Web browser | Shows web pages from the internet, with their pictures, and follows links with the mouse | A:/browser |
| Internet Radio | Plays internet radio stations and podcasts through the Colour Maximite 2's own sound | A:/radio |
| The Maximite Orchestra | Plays your songs with a band: you touch the chords and choose a style | A:/orchestra |
| Text to speech | Says what you type, or a text file, in one of six voices, and gives PLAY TTS its voices | A:/tts |
| Printing | Prints listings, text files and pictures on a network printer, and what a program writes to LPT1: | A:/printer |
| TrueType fonts | The fonts, and the module that draws them, for the commands LOAD FONT, TEXT, FONT and PRINT. You can add fonts from your PC | A:/ttf |
| SQL databases | The SQLite database engine, for the SQL command, and a program that runs SQL statements at the command prompt | A:/sql |
| Neural networks | Recognises a digit you draw and what is in a photograph, and shows a network learning | A:/nn |
| GitHub | Keeps a folder of the SD card in step with a repository on GitHub (the GIT command) | A:/git |

All of them run on both the Generation 1 and the Generation 2, from the same files, except zeptoforth, which has a file for each, and Quake, the Amiga, the Atari ST and the web browser, which need a Generation 2. curl, the web browser and the internet radio need the Wi-Fi module: curl firmware 8.00.00b2 or later, the web browser and the internet radio 8.00.00b7 or later. The internet radio has been run on a Generation 2 and a Generation 3, text to speech on all three generations, and the Jupiter Ace, the Dragon, the MSX and the Electron on a Generation 1 and a Generation 3. The Acorn Atom has been run on a Generation 1 alone. The ZX81 has been run on all three, but only briefly on a Generation 1 and a Generation 2. The Game Boy has been run on all three, and needs firmware 8.00.00RC7 or later. The Maximite Orchestra has been run on a Generation 1 and a Generation 3. The Atari ST needs firmware 8.00.00b1 or later, and has been run on a Generation 3 alone. The neural networks run on every generation, and need firmware 8.00.00RC3 or later for the NN command. GitHub's GIT command needs the Wi-Fi and firmware 8.00.00RC4 or later, and runs on every generation. A Generation 3 runs them as a Generation 2 does, with the picture and the sound through HDMI.

## Installing the Programs

The programs are in the file CMM2_Programs_8.00.00RC8.zip, which is posted with the firmware.

1. Update the firmware first. Some of these programs need the firmware of the same release.

2. Unzip the file on a PC.

3. Copy everything in it to the root of the SD card, keeping the folders. Use a card reader: some of the files are tens of megabytes, which would take many minutes over the serial console.

4. Start roms.bas, in the root of the card, if the Wi-Fi is set up (see below):

```
RUN "A:/roms.bas"
```

You need only copy the folders you want. If you do not want Doom, leave out the Doom folder. Keep the licences folder with the programs if you pass them on to anyone else.

## The ROMs and Game Data That Are Not in the Zip

Some of the emulators need files that cannot come with them, as they are still copyright. The program roms.bas, in the root of the zip, fetches them with curl, from the places that each emulator's chapter names, and puts each in its folder. It needs the Wi-Fi module and OPTION WIFI. It says which files are there and which are not, so it can be run again at any time, and asks first whether you may have them: use it at your own risk.

{widths: 16,36}
| For | What it fetches |
| Dragon 32 and 64 | The BASIC ROMs and DragonDOS |
| Acorn Atom | ramrom.rom and dosrom.rom |
| Acorn Electron | The operating system, BASIC, both disc systems, the Plus 1 and the Welcome disc |
| TRS-80 | The Model I and Model III ROMs, and the LDOS and LS-DOS system disks, which may be copied freely |
| Hexen | The game data of its demo, with four levels |
| MSX | The BIOS and BASIC of an MSX and of an MSX2, and a disk ROM. The emulator then starts in MSX BASIC |
| Sinclair ZX81 and ZX80 | The ROMs of the ZX81 and the ZX80, and the "Big Bang" ROM, a ZX81 whose BASIC is faster |
| Atari 8-bit | Atari's own operating systems and BASIC, which the emulator uses in place of Altirra's |

An emulator whose folder is not on the card is left out. It does not fetch the Amiga's Kickstart, which is still sold, or the Atari ST's TOS, which the ST can start without: their chapters say where to get them.

## Starting a Program

A program is a file ending .app, and MMBasic runs it with RUN. Change to its folder first, as most of them look there for their files and keep their settings there:

```
CHDIR "A:/nes"
RUN "nes.app"
```

Words after a comma are passed to the program:

```
RUN "scummvm.app", dott
```

Do not put them in quotes. Each chapter of this guide says what its program accepts.

A BASIC program can start one too. MMBasic carries on with the next statement when it ends, with the program's variables as they were.

## Starting a Program at Switch-On

The Colour Maximite 2 can start one of these programs by itself every time it is switched on or restarted, and become an internet radio, say, or a Commodore 64. When OPTION AUTORUN is on, MMBasic runs the BASIC program AUTORUN.BAS from the SD card as it starts, and that program starts the one you want.

1. At the command prompt, type:

```
EDIT "A:/AUTORUN.BAS"
```

2. Type the commands you would use to start the program yourself. For the internet radio they are:

```
CHDIR "A:/radio"
RUN "radio.app"
```

3. Press F1, which saves them and leaves the editor.

4. Type this, and wait for the prompt to come back:

```
OPTION AUTORUN ON
```

5. Type this to try it:

```
CPU RESTART
```

The Colour Maximite 2 restarts and starts the program. When you leave the program you are at the command prompt, and can use MMBasic as usual.

**With Wi-Fi.** If OPTION WIFI is set, the Colour Maximite 2 joins your network as it starts. From 8.00.00RC6 it does not wait for that: the program starts at once, and it goes on trying to join in the background for as long as it takes. A program that needs the network waits for it where it first asks, for up to half a minute, so the programs in this guide need nothing added. The exception is a clock that has lost its time, with OPTION TIMEZONE set: the program then starts once the clock has been set from the network, or after half a minute. With 8.00.00RC5 and older it joins first, which takes a few seconds, or longer if the network cannot be found, and then starts the program.

Anything the program accepts after its name can be there too. This one plays a station as soon as the Colour Maximite 2 is switched on:

```
RUN "A:/radio/radio.app", http://stream.example.com/live.mp3
```

- **To turn it off**, type OPTION AUTORUN OFF. NEW turns it off too, and so does a firmware update.
- **To start a different program**, type EDIT "A:/AUTORUN.BAS" again and change it.
- **If the program crashes**, the Colour Maximite 2 restarts, says so, and turns OPTION AUTORUN off, so that you are at the command prompt. If nobody will be there to start it again, use OPTION AUTORUN ON, NORESET instead: the program is then started again after a crash.
- **If you cannot leave the program**, or it hangs, switch off, take out the SD card and switch on again. With no card there is nothing to run, so you are at the command prompt: type OPTION AUTORUN OFF and put the card back. If you use a serial console, pressing Ctrl-C there several times as the Colour Maximite 2 starts also stops it: the program is then not started. With 8.00.00RC5 and older, and Wi-Fi, there is also the time while it is connecting to the WiFi to do it in.
- **To start it again whenever it is left**, put DO on the line before RUN and LOOP on the line after. Ctrl-C still goes back to the command prompt, in a program that can be left with it.

If you have used a PicoMite, its way works as well: the same commands in a program of any name, then FLASH SAVE 1 and OPTION AUTORUN 1, which runs the program in flash slot 1 (FLASH OVERWRITE 1 changes what is in it). The Colour Maximite 2 keeps its flash slots on the SD card, so taking the card out stops this too.

## Leaving a Program

Programs differ in how you leave them, as an emulator has to pass most keys on to the machine it is emulating:

{widths: 16,36}
| Program | How to leave it |
| MicroPython | machine.reset() at its prompt |
| Doom, Heretic, Hexen, Quake | Ctrl-C |
| ScummVM | Ctrl-C. In a game, Ctrl+Alt+Del goes back to the list of games |
| NES | Ctrl+Alt+End, or Ctrl-C |
| Game Boy | F12, LEAVE TO MMBASIC in its menu (Esc), or Ctrl+Alt+End. Ctrl-C does not end it |
| ZX Spectrum, Amstrad CPC, Commodore 64, Atari 8-bit, Apple //e, BBC Micro, Jupiter Ace, MSX, Atom, Electron | Ctrl+Alt+End (F9 too on the Atari 8-bit). Ctrl-C is a key of the emulated machine |
| Amiga 500, Atari ST | F12, or Ctrl+Alt+End. Ctrl-C is a key of the emulated machine |
| ZX81 and ZX80 | F8 or F12 and then Enter, or Ctrl+Alt+End at once. Ctrl-C does not end it |
| Dragon | Ctrl+Alt+End, Ctrl+Q or the menu. Ctrl-C does nothing |
| TRS-80 | Ctrl+Alt+End, or F8, which asks first. Ctrl-C is a key of the TRS-80 |
| CP/M | EXIT at its prompt, or F12 then Q. Ctrl-C is CP/M's |
| 386 PC | Ctrl+Alt+End. See its chapter first, as this switches the PC off |
| zeptoforth | bye at its prompt. Ctrl-C starts Forth again |
| VT100 terminal | Shift-F12, then Quit. Ctrl-C goes to the computer at the other end |
| WordGrinder | Ctrl+Q, which asks first if anything is not saved. Ctrl-C copies |
| sc-im | :q and Enter, which refuses if the sheet is not saved (:q! leaves without saving). Ctrl-C does nothing |
| curl | It ends when it has finished. Ctrl-C stops a transfer |
| zip, unzip, gzip, tar | They end when they have finished. Ctrl-C stops them, leaving nothing half written |
| Web browser | Ctrl-C, or the button at the right of its bar |
| Internet Radio | Q, or Ctrl-C |
| The Maximite Orchestra | Its Quit button, which asks first if anything is not saved, or Ctrl-C, which does not |
| Text to speech | Esc when nothing is being said, or /quit. Ctrl-C ends it at any time |
| Printing, SQL databases (sql.app) | They end when they have finished. Ctrl-C stops them |
| GitHub (GIT) | Each GIT command ends when it has finished. Ctrl-C stops one part way |

When a program ends, MMBasic tidies up after it: its files are closed, its sound is stopped, its I/O pins are released, and the video mode, font, colours and palette are put back.

## What the Programs Use

**The keyboard and mouse.** All the programs use a USB keyboard. Those that use a mouse take a USB mouse, or a PS/2 mouse set up with OPTION MOUSE.

**A USB touch screen.** From firmware 8.00.00RC2 MMBasic gives a program the touch screen as well as the keyboard and the mouse: where the screen is touched, in the pixels of the video mode the program is using, and whether it is touched now. It is the USB touch screen that MMBasic itself uses for TOUCH(), the GUI controls and its on-screen keyboard (see USB Touch Screen in the chapter Keyboard, Mouse and Gamepad of the User Manual): a touch monitor, or a touch panel with a USB controller, used as soon as it is plugged in, with no option to set. The internet radio (see With a Touch Screen in its chapter) and The Maximite Orchestra use it, and can be worked with no keyboard at all; the other programs take no notice of one. With firmware before 8.00.00RC2 no program sees the touch screen. A touch monitor that is also the display may drop its touch for a moment when a program changes the video mode, and finds it again by itself.

**USB gamepads.** The NES, Game Boy, Spectrum, ZX81, CPC, C64, Atari 8-bit, Apple //e, Amiga, Atari ST, TRS-80, BBC Micro, MSX, Atom and Electron emulators use them. A DualShock 3 sends nothing until its PS button has been pressed. A generic pad is usually a low speed device, and has to go straight into the Colour Maximite 2, not through a hub.

**The screen.** A program sets the video mode it needs, and MMBasic puts yours back when it ends. Your monitor may take a moment to lock on each time.

**Memory.** A Generation 2 keeps 8MB of its memory for these programs. A Generation 1 lends a program the largest free part of MMBasic's memory while it runs, and some programs borrow the display memory too, so on a Generation 1 the screen can change as a program starts.

## If a Program Will Not Start

{widths: 18,34}
| Message | What it means |
| Needs a newer firmware | The program needs a later version of the firmware than you have. Update it. |
| Not a loadable program | The file is not a program, or is not the one you meant. |
| This program is for the PicoMite, not the CMM2 | The file is the PicoMite's copy of the program, as when an SD card is moved from one to the other. Use the copy from the Colour Maximite 2's programs zip. A module, such as sql.mod, is refused in the same way. Firmware 8.00.00RC6 and earlier said "Not a loadable program". |
| The program file is damaged | Copy it to the card again. |
| Needs a G2 | The program needs a Generation 2. Of the programs in this guide, Quake, the Amiga, the Atari ST and the web browser do. |
| Needs n KB, n KB free in one block | There is not enough memory. Restart the Colour Maximite 2 and try it from the command prompt, not from inside a BASIC program. |

If a program cannot find its files, you have probably started it from the wrong folder. CHDIR to its folder and try again.
