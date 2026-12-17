# The Dragon 32 and Dragon 64 Emulator

This is XRoar, Ciaran Anscomb's emulator of the Dragon 32 and Dragon 64, the Welsh home computers that Dragon Data made in 1982 and 1983, made to run on the Colour Maximite 2. Each has a Motorola 6809 at 0.89 MHz, the 6847 video chip with its green text screen and its graphics up to 256 x 192, Microsoft's Extended BASIC and a cassette port. The Dragon 64 has 64 KB of memory, with a second BASIC that uses all of it, and a serial port. XRoar emulates them cycle by cycle, with the DragonDOS disk controller, tapes, disks and the Dragon's sound, and the program has a menu for its tapes, disks and settings.

It shows the Dragon's 256 x 192 screen in MODE 7, in the middle of a 320 x 240 picture with the Dragon's own border around it. It runs at the Dragon's full speed with every frame drawn on every generation: a Generation 2 or 3 has between a quarter and a third of the processor to spare, and a Generation 1 about a tenth with the busiest graphics.

## What You Need

No Dragon ROM comes with the emulator, as they are still copyright: Dragon Data's, with Microsoft's BASIC. It needs these files in A:/dragon, beside the program:

{widths: 16,36}
| Machine | ROM files |
| Dragon 64 | d64rom1.rom (its 32K BASIC) and d64rom2.rom (its 64K BASIC) |
| Dragon 32 | d32.rom |
| DragonDOS, for disks | ddos10.rom (DragonDOS 1.0). It also takes ddos12a.rom, ddos12.rom, ddos40.rom or ddos15.rom |

If you have a Dragon, its ROMs can be read out with the usual tools, and other Dragon emulators use the same files. If you do not, the Color Computer Archive has copies in its folder for XRoar, which you download and use at your own risk:

roms.bas, in the root of the programs zip, fetches these files for you (see The ROMs and Game Data That Are Not in the Zip). To do it by hand:

1. From colorcomputerarchive.com/repo/ROMs/XRoar/Dragon/BASIC_OS/ download d64rom1.rom, d64rom2.rom and d32.rom.

2. From colorcomputerarchive.com/repo/ROMs/XRoar/Dragon/DOS/ download ddos10.rom.

3. Copy the four files to the dragon folder of the SD card, keeping their names.

XRoar also knows the names other Dragon emulators use, such as d64_1.rom and d64_2.rom, so ROMs with those names need not be renamed. Without its BASIC ROM the program says which files it needs, and goes back to MMBasic. Without DragonDOS the Dragon starts as well, with no disk drives.

## Starting It

```
CHDIR "A:/dragon"
RUN "dragon.app"
```

Start it from its folder: it looks for the ROMs in the current folder, and finds tapes and disks there. It starts as a Dragon 64 with DragonDOS, at BASIC's OK prompt. EXEC 48000 restarts a Dragon 64 in its 64K mode.

Words after a comma choose the rest. These are the ones most used. XRoar has many more, which its manual at www.6809.org.uk/xroar describes, and most of them work here too:

{widths: 18,34}
| Words | What they do |
| -machine dragon32 | A Dragon 32 in place of the Dragon 64 |
| name | A tape (.cas or .wav), a disk (.vdk, .dsk, .dmk or .jvc), a program (.bin or .hex), a snapshot (.sna) or a cartridge (.rom), loaded as it starts and run |
| -load name | The same, loaded but not run |
| -load-fd0 name to -load-fd3 name | That disk in DragonDOS's drive 1 to 4 |
| -tape-write name.cas | The tape file that CSAVE writes to |
| -no-tape-fast | Tapes load as slowly as from a real cassette |
| -nodos | No DragonDOS |
| -kbd-translate | The keys type what is printed on them (see The Keys) |
| -joy-right kjoy0 | The arrow keys are the right joystick, with the left Alt its button |
| -stats | Its speed, the frames drawn and its time to spare, printed on the serial console every five seconds |

So, to start a Dragon 32 and run a tape:

```
RUN "dragon.app", -machine dragon32 game.cas
```

## The Menu

**F1**, or Alt+M, opens the menu over the Dragon's picture. The Dragon stops, silent, until it is closed. The arrows move, Enter chooses, left and right change a value, and Esc goes back, or closes the menu from its first page. F1 closes it too.

{widths: 16,36}
| Entry | What it is for |
| Run a tape, disk or program | A list of the tapes, disks and programs in the folder: the one chosen is loaded and run, as if named after RUN's comma |
| CLOAD tape | The tape that CLOAD and CLOADM read, from a list of the .cas and .wav files |
| Rewind it, Take it out | That tape back to its start, or out of the cassette player |
| CSAVE tape | The tape that CSAVE writes to: a .cas file, to which it adds, or (a new tape), which makes TAPE01.cas (or the next free number), or (none) |
| Drive 1 to Drive 4 | The disk in each of DragonDOS's drives, from a list of the .vdk, .dsk, .dmk and .jvc files; (empty the drive); or (a new blank disk), which makes DISK01.vdk (or the next free number) for DSKINIT to format |
| Machine | The Dragon 64 or the Dragon 32. Changing it restarts the Dragon as the other machine, if its ROM is in the folder |
| Keys | By place, or as printed (see The Keys) |
| Joystick | None, or the arrow keys as the right or the left joystick, with the left Alt its button |
| Reset | The Dragon's reset button |
| Switch off and on | The Dragon started again from cold |
| Exit to MMBasic | Back to MMBasic, with the disks written back |

A tape can be read or written, not both at once: choosing the CSAVE tape as the CLOAD tape, or the other way round, takes it from the other side first, as a real tape comes out of the recorder. The row at the bottom says what has happened, such as *CLOAD reads it*.

## Tapes

A tape named after the comma is run as the Dragon starts: XRoar types CLOAD and RUN, or CLOADM and EXEC, for you. With -load it is only put in the cassette player, and CLOAD or CLOADM loads it. Tapes load fast unless -no-tape-fast is given.

CSAVE writes to the file that -tape-write names, or the menu's CSAVE tape, adding to it. Without either, what CSAVE writes is not kept. The menu's CLOAD tape puts a tape in the cassette player, and rewinds it.

## Disks

DragonDOS's drives 1 to 4 are -load-fd0 to -load-fd3. A disk named alone after the comma goes in drive 1, and XRoar types BOOT for you: a disk with no program to start that way answers ?BT ERROR, and DIR then lists it. DragonDOS's own commands work as on a real Dragon: DIR, LOAD "name", SAVE "name", RUN "name" and DSKINIT among them.

What the Dragon writes to a disk goes back into its file on the card when you leave the program with Ctrl+Alt+End or the menu. XRoar keeps the file as it was as name.vdk.bak. Switching off or restarting the Colour Maximite 2 loses what was written since the program started.

For a disk of your own, choose (a new blank disk) for a drive in the menu, or copy blank.vdk, which comes with the program, to a name of your choice. Either is a blank single-sided 40-track disk. Put it in a drive, and DSKINIT formats it:

```
RUN "dragon.app", -load-fd0 mydisk.vdk
DSKINIT 1
```

DSKINIT takes about a minute, as the drive runs at a real one's speed.

## The Keys

The keys are mapped by their place on the keyboard, as XRoar does on a PC: the letters and the numbers are as printed, but some symbols are where the Dragon has them, not where a PC does. With -kbd-translate, or the menu's Keys, the keys type what is printed on them instead; XRoar's manual says that this works in BASIC, not in every program.

{widths: 20,32}
| On the Dragon | On the Colour Maximite 2 |
| BREAK | Esc |
| CLEAR | Home |
| The arrows | The arrow keys |
| ENTER | Enter |
| The menu | F1, or Alt+M |
| Leave the program | Ctrl+Alt+End |

The Dragon has no Ctrl key. Ctrl with a key is one of XRoar's own commands, as on a PC, and Ctrl-C does nothing:

{widths: 16,36}
| Keys | What they do |
| Ctrl+R | Reset. Shift+Ctrl+R: switch off and on |
| Ctrl+Z | The keys by place, or as printed |
| Ctrl+J | The arrow keys as the right joystick, then the left, then neither |
| Shift+Ctrl+H | Pause, until pressed again |
| Ctrl+Q | Back to MMBasic, with the disks written back |

## The Serial Console

What is typed on the serial console is typed on the Dragon. This works in BASIC on the Dragon 32 and in the Dragon 64's 32K mode, but not in its 64K mode after EXEC 48000: use the keyboard there. A few control characters are the program's own:

{widths: 16,36}
| Character | What it does |
| Esc (27) | The Dragon's BREAK |
| Ctrl-^ (30) | The menu. In the menu, Ctrl-P, Ctrl-N, Ctrl-B and Ctrl-F are the arrows, and Enter and Esc as on the keyboard |
| Ctrl-\ (28) | Prints the Dragon's text screen on the console, or the menu while it is open |
| Ctrl-T (20) | Saves the screen as dragon.bmp in the program's folder |
| Ctrl-] (29) | Back to MMBasic, with the disks written back |

XRoar's own messages, such as the ROMs it found, go to the serial console as it starts.

## What Has Been Tried

On a Generation 1 and a Generation 3, worked from the serial console: the Dragon 64 and the Dragon 32 with their ROMs and DragonDOS 1.0, BASIC, graphics with sound, a tape saved with CSAVE and run again from the command line, a blank disk formatted with DSKINIT, a program saved to it, and loaded after leaving the emulator and starting it again, and the message when the ROMs are missing. On the Generation 3 alone: the 64K mode starting, and the menu's tapes, disks and change of machine.

Not yet tried on the Colour Maximite 2: a USB keyboard, the joysticks, XRoar's Ctrl keys, .wav tapes, cartridges and snapshots.

## Leaving

Ctrl+Alt+End, or Exit to MMBasic on the menu. Either writes the disks back to the card and closes the tapes.
