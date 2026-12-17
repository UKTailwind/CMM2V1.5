# The Acorn Atom Emulator

This is Atomulator, Tom Walker's emulator of the Acorn Atom, which David Banks (hoglet67) now looks after. The Atom, of 1980, was Acorn's first home computer, and the BBC Micro followed it. It has a 6502 processor at 1 MHz, a screen of 32 by 16 characters with graphics up to 256 x 192, and a BASIC of its own, small and fast, with a 6502 assembler built in.

The emulator has tapes, two disc drives, and two boards that many Atoms have today: AtoMMC, which gives the Atom an SD card, and the RAM and ROM board that goes with it. On the Colour Maximite 2 the Atom's SD card is a folder, so a program copied there is a program the Atom can load.

It runs at the Atom's own speed, 59.9 fields a second, with every field drawn. A Generation 1 at 400 MHz has about 70% of its time to spare. Its sound is the Atom's loudspeaker's, and some games have none.

## What You Need

The atom folder joined the programs zip of 8.00.00RC4 on 16 December 2026. If you downloaded the zip before then, download it again and copy that folder to the root of the SD card, so that the program is A:/atom/atom.app.

No Acorn ROM comes with the emulator, as they are still copyright. It needs two files, which you download and use at your own risk. Put them in A:/atom/roms, or beside the program:

{widths: 11,41}
| ROM file | What it is for |
| ramrom.rom | The Atom's BASIC, its operating system, AtoMMC and the BBC BASIC mode, 128 KB in one file. Needed |
| dosrom.rom | AtomDOS, 4 KB. Only for disc images |

Both are in Atomulator's own repository:

roms.bas, in the root of the programs zip, fetches these files for you (see The ROMs and Game Data That Are Not in the Zip). To do it by hand:

1. On a PC, download github.com/hoglet67/Atomulator/raw/master/roms/ramrom.rom and github.com/hoglet67/Atomulator/raw/master/roms/dosrom.rom

2. Copy them to the atom/roms folder of the SD card, keeping their names, with a card reader.

An Atom with no such board needs akernel.rom and abasic.rom in place of ramrom.rom, with afloat.rom for its floating point. They are in the same place. They give the tape and disc machine alone.

Without its ROMs the program says which files it needs, and goes back to MMBasic.

## Starting It

```
CHDIR "A:/atom"
RUN "atom.app"
```

The Atom says **ACORN ATOM + ATOMMC2**, and is ready at its > prompt. Try **PRINT 6*7**, or **PRINT $7**, which beeps.

To load and run a tape as it starts, or to put a disc in drive 0 and list it, name the file after the comma:

```
RUN "atom.app", chuckie.uef
```

Words after the comma choose the rest. Do not put them in quotes:

{widths: 11,41}
| Words | What they do |
| name | A tape (.uef or .csw) or a disc (.ssd, .dsd, .dsk or .40t). The name must have no spaces in it here. The menu takes any name |
| -disc | Start as the tape and disc machine |
| -bbc | Start in the BBC BASIC mode |
| -real | Tapes play at the Atom's own speed |
| -place | The keys by place (see The Keys, below) |
| -mono | An Atom with no colour board |
| -pad keys | A gamepad is the keyboard's joystick, not AtoMMC's |
| -stats | Its speed and its time to spare, printed on the serial console every 5 seconds |

## The Three Machines

The menu's Machine row chooses which Atom you have. Changing it switches the Atom off and on, so save your program first.

{widths: 15,37}
| Machine | What it is |
| SD card, AtoMMC | The one it starts as. **LOAD "NAME"** and **SAVE "NAME"** use the files in A:/atom/mmc |
| Tape and disc | The Atom as it was sold. **LOAD "NAME"** reads the cassette, and ***DOS** starts the disc system |
| BBC BASIC | The RAM and ROM board's other mode: a BBC-like operating system with BBC BASIC |

## Programs on the SD Card

The folder A:/atom/mmc is the Atom's SD card. File names there must be short: 8 characters, with no extension or one of up to 3. ***CAT** lists them, ***CWD NAME** goes into a folder, and ***CWD ..** comes back out.

There are two kinds of program, and they start differently:

{widths: 16,16,21}
| Kind | To start it | If you get it wrong |
| Machine code | ***NAME** | |
| BASIC | **LOAD "NAME"**, then RUN | ***NAME** gives **ERROR 85**, or does nothing useful |

For a BASIC program use **LOAD "NAME"**, not ***LOAD NAME**. ***LOAD** does not tell BASIC where the program ends, and a program that then assembles machine code writes it over itself and stops with **ERROR 174**. **NOT FOUND** and **ERROR 161** mean there is no file of that name in the folder you are in. A real Atom does the same. Its own manual, **Atomic Theory and Practice**, teaches its BASIC and its assembler from the first line: archive.org/details/atomic_theory_and_practice

**SAVE "NAME"** saves your own program there, ready to be copied off the card on a PC.

## The Atom Software Archive

Almost everything written for the Atom is in the Atom Software Archive, which hoglet67 looks after. It has over a thousand titles, laid out for AtoMMC, with a menu of its own:

1. On a PC, open github.com/hoglet67/AtomSoftwareArchive/releases and download the zip whose name ends with the version and nothing more, such as AtomSoftwareArchive_20250717_1734_V13.01.zip, the one tried here (17 MB).

2. Unzip it into the atom/mmc folder of the SD card, so that its MENU file is A:/atom/mmc/MENU. It is nearly 6,000 small files, so use a card reader.

3. Start the Atom, and type ***MENU**

{widths: 12,40}
| Key in its menu | What it does |
| A to G | On the first page, chooses a list: commercial programs, modern ones, utilities, or all of them |
| A to M | In a list, starts that program. Enter starts the one under the bar |
| . and , | The next page, and the one before |
| Ctrl and Shift | Move the bar down and up |
| / | Shows its other keys, with a search |

To come back from a program, press BREAK and type ***MENU** again. A few of the programs need hardware this Atom does not have, such as the SID sound chip.

## Tapes

Tapes are .uef files, compressed or not, or .csw files (version 2). Put them in A:/atom, or in A:/atom/tapes. When you run one, from the menu or after the comma, the Atom is switched to the tape and disc machine, the name of the tape's first file is typed for you, and the program is run when it has loaded.

A tape chosen on the menu's Tape row is only put in the recorder. Type **LOAD "NAME"** and, at **PLAY TAPE**, press the space bar. An Atom needs the name: **LOAD ""** does not mean the next file.

While the Atom reads a tape the emulator runs as fast as it can, with no sound: about 5 times as fast on a Generation 1. -real, or Tape speed in the menu, plays tapes at the Atom's own speed. The emulator cannot save on tape: save to the SD card or a disc.

## Discs

Disc images are .ssd, .dsd, .dsk and .40t files, in A:/atom or A:/atom/discs. They need dosrom.rom and the tape and disc machine. As on a real Atom, the disc system waits to be started:

```
*DOS
*CAT
LOAD "NAME"
RUN
```

When you run a disc from the menu or after the comma, ***DOS** and ***CAT** are typed for you. **SAVE "NAME"** saves on the disc, and ***DRIVE 1** goes to the other drive. The menu makes a new, empty disc of 100 KB, already formatted. What the Atom writes goes into the disc's file within a second. A disc file that is read only is write protected.

## The Menu

**F12**, or Alt+M, opens the menu over the Atom's picture. The Atom stops, silent, until it is closed. The arrows move, Enter chooses, left and right change a value, and Esc goes back, or closes the menu from its first page.

{widths: 17,35}
| Entry | What it is for |
| Run a tape or disc | A list of those in A:/atom, and in its tapes and discs folders: the one chosen is run |
| Tape | The tape in the cassette recorder |
| Rewind it, Take it out | That tape back to its start, or out of the recorder |
| Tape speed | Fast, or the Atom's own |
| Drive 0, Drive 1 | The disc in each drive, from a list; none; or a new one, DISC01.dsk (or the next free number) |
| Machine | Which of the three Atoms it is. Changing it switches the Atom off and on |
| Screen | Colour, or mono: an Atom with no colour board |
| Keys | As printed, or by place (see The Keys, below) |
| Gamepad | AtoMMC's joystick, or the keyboard's |
| Press BREAK | The Atom's BREAK key |
| Switch off and on | The Atom started again from cold |
| Exit to MMBasic | Back to MMBasic, with what was written to discs saved |

The settings are not kept: each time it starts they are as the words after the comma have them.

## The Keys

The keys type what is printed on them, following OPTION USBKEYBOARD. Letters are capitals without Shift, as BASIC wants them, and Shift with a letter types it in inverse.

For a game that cares where keys are rather than what is on them, choose **by place** on the menu's Keys row, or start with -place: ' is then the Atom's : key, = its @ key, and the key left of 1 its ^ key.

{widths: 21,31}
| On the Atom | On the Colour Maximite 2 |
| REPT | Alt, or Tab |
| COPY | End, or Insert |
| DELETE | Backspace, or Delete |
| LOCK | Caps Lock |
| BREAK | F11, or Pause |
| ESC, CTRL, SHIFT, RETURN | Esc, Ctrl, Shift, Enter |
| The arrows | The arrow keys |
| The menu | F12, or Alt+M |
| Leave the program | Ctrl+Alt+End |

REPT repeats the key held with it, and many games fire with it. Acornsoft's Space Invaders, for one, moves with Ctrl and Shift and fires with REPT.

Ctrl-C is a key of the Atom here, so it does not end the program.

## The Assembler

Atom BASIC assembles 6502 code written between [ and ] in a program. This one prints a message. It is assembled twice, as its first line uses the label LL3 before it is reached:

```
10 DIM LL(3);FOR I=0 TO 3;LL(I)=#FFFF;NEXT
20 FOR N=1 TO 2;DIM P(-1);IF N=1 PRINT $21
30 [
40 :LL0 LDX @0
50 :LL1 LDA LL3,X;BEQ LL2
60 JSR #FFF4;INX;BNE LL1
70 :LL2 RTS
80 :LL3
90 ]
100 PRINT $6;NEXT N
110 $LL3="ASSEMBLED";?(LL3+9)=0
120 LINK LL0;PRINT'
130 END
```

@ marks a number, where other assemblers have #, and # marks hexadecimal, where BBC BASIC has &. **PRINT $21** turns the listing off and **PRINT $6** turns it on again.

## A Gamepad

The first USB gamepad is the joystick of AtoMMC, for the programs that read one. The menu's Gamepad row, or -pad keys, makes it the joystick that some programs read on the keyboard instead.

## The Serial Console

What is typed on the serial console is typed on the Atom, with small letters as capitals. Long text typed or pasted there goes in faster than the Atom's own speed, and each line waits until the Atom is ready for it. A few control characters are the program's own:

{widths: 18,34}
| Character | What it does |
| Ctrl-^ (RS, 30) | The menu. In the menu, the arrows or Ctrl-P, Ctrl-N, Ctrl-B and Ctrl-F move, and Enter and Esc as on the keyboard |
| Ctrl-_ (US, 31) | BREAK |
| Ctrl-\ (FS, 28) | Prints the text on the Atom's screen on the console, or the menu while it is open |
| Ctrl-T (DC4, 20) | Saves the screen as atom00.png, atom01.png and so on in the program's folder |
| Ctrl-] (GS, 29) | Back to MMBasic, with what was written to discs saved |

## What It Does Not Do

It does not save on tape, and it has no printer and no SID sound chip, which some recent Atom programs use. The border round the picture is always black, where a real Atom's is green or buff in its graphics modes.

## What Has Been Tried

On a Generation 1, worked from the serial console: Klaus Dormann's test of the 6502's instructions; every display mode in both sets of colours, compared pixel for pixel with a drawing made from its video chip's rules; the assembler; tapes; a new disc, written and read back; AtoMMC; and Space Invaders, Galaxian, Snapper, Chuckie Egg and Pinball. On a PicoCalc, with the same program built for it: its keyboard and its sound by hand, the Software Archive's menu and the BBC BASIC mode. Not yet tried: a USB keyboard, gamepads, and a Generation 2 or 3.
