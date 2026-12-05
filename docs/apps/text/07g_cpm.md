# CP/M

CP/M 2.2, the operating system of most 8-bit business computers of the late 1970s and early 1980s, with thousands of programs written for it: WordStar, dBase II, SuperCalc, Turbo Pascal, Microsoft BASIC, assemblers, compilers and the Infocom games among them. The Colour Maximite 2 runs it with RunCPM, which emulates a Z80 processor and gives CP/M's programs what they ask of the system. The screen is an 80 x 24 terminal.

RunCPM's disks are folders on the SD card, not disk images: a CP/M program is a .COM file copied into a folder with a card reader, and a file a CP/M program writes can be read on a PC. It runs on every generation, with firmware 7.00.00RC6 or later.

## Installing It

Copy the cpm folder to the root of the SD card, so that the program is A:/cpm/cpm.app. The folder A:/cpm/A/0 inside it is drive A, with CP/M's own tools and a set of other programs (see below).

## Starting It

```
RUN "A:/cpm/cpm.app"
```

It works in its own folder wherever it is started from. The screen clears and CP/M's prompt appears:

```
A0>
```

The prompt is the drive, A, and the user number, 0. Type a program's name, without .COM, to run it:

```
A0>MBASIC
```

## Drives and Users

The folders beside cpm.app are the drives: A:/cpm/A is drive A, A:/cpm/B is drive B, and so on up to P. Each drive has a folder for each user number in use, 0 to 9 and A to F for users 10 to 15: A:/cpm/A/0 is drive A, user 0. To make drive B, make the folders A:/cpm/B and A:/cpm/B/0 (FORMAT B: does it from CP/M).

Programs and files go into those folders. CP/M's names are 8 letters and a 3-letter extension, in capitals: give files names of that kind on the card. Files written by CP/M show on the card at once, as they are written out every half second and whenever CP/M waits for a key.

A drive is shown as an 8MB disk with room for 1024 files, whatever the card holds.

## The CCP's Commands

The command line (the CCP) has these commands of its own:

{widths: 14,38}
| Command | What it does |
| DIR | Lists the files: DIR *.COM lists the programs |
| TYPE name | Shows a text file |
| LDIR | Lists the files with their sizes |
| ERA name, DEL name | Deletes files: ERA *.BAK |
| REN new=old | Renames a file |
| COPY old new | Copies a file: COPY TEST.TXT B:TEST.TXT |
| SAVE n name | Saves n pages (256 bytes each) of memory from 100H as a file |
| USER n | Changes to user n |
| B: | Changes to drive B |
| CLS | Clears the screen |
| PAGE n | Makes TYPE and LDIR stop after n lines, for a key (PAGE 0: no stops) |
| EXIT | Leaves CP/M, back to MMBasic |
| ? | Lists all of these, and the others RunCPM adds |

SUBMIT runs a file of commands (a .SUB file), as on a real CP/M machine.

## The Programs on Drive A

Drive A comes with CP/M 2.2's own programs, from Digital Research, and others collected with RunCPM:

{widths: 14,38}
| Program | What it is |
| STAT | The space left, and the files' sizes |
| PIP | Copies files: PIP B:=A:*.TXT |
| ED | CP/M's line editor |
| TE | A full-screen text editor |
| ASM, MAC, LOAD | Digital Research's 8080 assemblers, and LOAD, which makes a .COM from a .HEX |
| Z80ASM, SLRASM | SLR Systems' Z80 assemblers |
| DDT, ZSID | Debuggers, for the 8080 and the Z80 |
| DUMP | Shows a file in hexadecimal |
| SUBMIT, XSUB | Run a file of commands |
| MBASIC | Microsoft BASIC-85 5.29 |
| UNARC, UNCR, USQ, LU | Unpack the archives CP/M's software was passed round in |
| ZEXDOC, ZEXALL | Test the Z80's instructions, at length |
| INFO | Shows RunCPM's setup |

1STREAD.ME on drive A lists the programs with their authors (TYPE 1STREAD.ME).

## The Keyboard

Ctrl-C belongs to CP/M: it stops a program, as on a real machine.

The terminals of CP/M's day had no arrow keys, or none a program could count on, so CP/M's programs mostly move with control keys, as WordStar does. The arrow and editing keys send those:

{widths: 16,36}
| Key | Sends |
| Up, Down, Left, Right | Ctrl-E, Ctrl-X, Ctrl-S, Ctrl-D |
| Page Up, Page Down | Ctrl-R, Ctrl-C |
| Home, End | Ctrl-Q S, Ctrl-Q D |
| Insert | Ctrl-V |
| Delete | Ctrl-G |
| Backspace | Ctrl-H |

-keys vt100 makes them send a VT100's codes instead, for a program installed for one, and -keys adm3a an ADM-3A's (a Kaypro's), whose arrows were Ctrl-K, Ctrl-J, Ctrl-H and Ctrl-L.

F12 opens the app's own menu, from the keyboard or from a terminal on the serial console: Q leaves CP/M, W stops the program that is running and goes back to the CCP, and R resets the screen. Any other key goes back to CP/M. It is the way out of a program that has stopped answering.

## The Screen

The screen is a VT100 terminal, 80 characters by 24 lines, in the middle of a 1024 x 768 screen. Many CP/M programs have to be told which terminal they are on, by an install program (WordStar's INSTALL, Turbo Pascal's TINST) or a setting: choose VT100 or ANSI.

Some programs only came for one machine, and many were written for the Kaypro, whose screen was an ADM-3A's. For those, start it with -term adm3a. -term vt52 makes it a VT52.

What CP/M prints goes to the serial console as well, as it is, so CP/M can be used from a terminal program on a PC too. Keys typed there go to CP/M as the terminal sends them.

## Options

Options come after the program's name:

```
RUN "A:/cpm/cpm.app", -term adm3a -colour green
```

{widths: 16,36}
| Option | What it does |
| -mode n | The video mode (9, 1024 x 768, if not given) |
| -font n | The size of the characters: 0 to 5 for 5x8, 6x12, 8x14, 8x16, 12x24 and 16x32. If not given, the largest that fits |
| -cols n, -rows n | The terminal's size (80 x 24 if not given) |
| -term vt100, adm3a or vt52 | The terminal the screen is |
| -keys ws, vt100 or adm3a | What the arrows and editing keys send |
| -colour white, green or amber | The colour of the text |
| -serial 0 | Stops the copy to the serial console |
| -help | Lists the options |

The same options can go in a file cpm.cfg beside cpm.app, which is read first: one or more to a line.

## The Printer

What a program prints through CP/M's printer device, LST: (PIP LST:=FILE.TXT, say), goes to the file A:/cpm/A/0/LST.TXT, and what goes to the punch, PUN:, to PUN.TXT beside it. Each is started afresh when CP/M first prints to it. Microsoft BASIC's LPRINT prints nothing: it goes straight to the BIOS's printer routine, which RunCPM leaves empty.

## Speed

The Z80 runs as fast as it can: RunCPM puts it at about 70MHz, where a CP/M machine had 2 to 6MHz. CP/M had no clock of its own, so few programs mind, but a game timed by loops will run too fast.

## Leaving It

EXIT at the A0> prompt, or F12 then Q. What was written is on the card, and MMBasic's screen comes back.

## What It Does Not Do

- It is CP/M 2.2. Programs that need CP/M 3 (CP/M Plus) or MP/M will not run.
- It does not read disk images (.DSK, .IMD and the like). Files have to be taken out of an image first, on a PC (cpmtools does this) or with the emulator they came from.
- There is no emulated hardware beyond the console, the printer and the disks: a program written for one machine's ports, graphics or sound will not run.

## Licences

RunCPM is under the MIT licence. CP/M itself has been free to copy and pass on since 2022, by permission of DRDOS, Inc., which holds Digital Research's rights. The other programs on drive A belong to their authors, named in 1STREAD.ME, as RunCPM passes them on.
