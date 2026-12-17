# The MSX Emulator

This is the MSX and the MSX2, the home computers that Sony, Philips, Panasonic, Toshiba and many others made to one standard from 1983. It is esp32msx, Robert Lucencic's emulator, made to run on the Colour Maximite 2. It has the Z80, the video chips of both machines with all their screens, the PSG sound chip, Konami's SCC in the cartridges that have one, two floppy disk drives, a hard disk, and cartridges of every common kind.

A free BIOS, C-BIOS, is built in, so MSX cartridge games run with nothing else on the card. MSX BASIC and the disks need an MSX's own BIOS, which you provide.

It runs at the MSX's own speed on every generation, with 40% to 85% of the processor to spare in the games it has been tried with.

## Starting It

Put the cartridges (.rom files) and disks (.dsk files) in A:/msx with the program, and name one to start with it:

```
CHDIR "A:/msx"
RUN "msx.app", game.rom
```

With nothing after the name it starts with no cartridge, and you choose one from the menu. Words after the comma choose the rest:

{widths: 16,36}
| Words | What they do |
| name.rom | That cartridge. Its kind is found from the program in it |
| name.dsk | That disk in drive A, and a second one in drive B |
| -msx1, -msx2 | The machine |
| -50, -60 | 50 Hz or 60 Hz video, in place of the BIOS's own |
| -joy | The arrow keys are joystick 1 (as F11) |
| -nodisk | No disk drives, which leaves an MSX with more memory for BASIC |
| -hd name | A hard disk image (needs nextor.rom) |
| -cbios | The built-in C-BIOS, even if your own BIOS is there |
| -stats | Its speed and its time to spare, printed on the serial console every five seconds |

Many games are free to download from their authors. www.msxdev.org has the entries of the MSXdev competitions, which are a good place to begin.

## Your Own BIOS

With C-BIOS there is no MSX BASIC: without a cartridge it says that none was found. For BASIC, and for nearly all disks, copy an MSX's own ROMs to A:/msx, with these names:

{widths: 14,38}
| File | What it is |
| msx.rom | An MSX's BIOS and BASIC, 32 KB |
| msx2.rom, msx2ext.rom | An MSX2's BIOS and BASIC, 32 KB, and its extension ROM, 16 KB. Both are needed |
| disk.rom | A disk drive's ROM, 16 KB, for an interface of the kind Philips and Sony made |
| nextor.rom | Nextor for the Sunrise IDE, 128 KB, for a hard disk. Nextor is free, at github.com/Konamiman/Nextor |

They are still copyright, and none comes with the emulator. roms.bas, in the root of the programs zip, fetches the first four for you, from the repository of the fMSX emulator (see The ROMs and Game Data That Are Not in the Zip).

If you have an MSX, its ROMs can be read out with the usual tools, and other MSX emulators use the same files. If you do not, the MSX archive at download.file-hunter.com has them by maker, under System ROMs, machines, which you download, with a web browser, and use at your own risk. These, from its philips folder, are of the kinds that the emulator takes, but they have not been tried here:

{widths: 30,22}
| From the site | Name in A:/msx |
| vg8020_basic-bios1.rom | msx.rom |
| nms8250_basic-bios2.rom | msx2.rom |
| nms8250_msx2sub.rom | msx2ext.rom |
| nms8250_disk.rom | disk.rom |

The emulator uses the MSX2's if they are there, otherwise the MSX's, otherwise C-BIOS as an MSX2. What an MSX does as it starts, its keyboard layout and 50 or 60 Hz, is the BIOS's.

### Other Versions of C-BIOS

The C-BIOS built in is version 0.34, for a US MSX at 60 Hz. Versions for European, Japanese and Brazilian machines, of the older C-BIOS 0.29, are free to download from the same archive:

https://download.file-hunter.com/System%20ROMs/machines/cbios/

They go in A:/msx under the same names as an MSX's own:

{widths: 30,22}
| From the site | Name in A:/msx |
| cbios_main_msx1_eu.rom (or _jp, _br) | msx.rom |
| cbios_main_msx2_eu.rom (or _jp, _br) | msx2.rom |
| cbios_sub.rom | msx2ext.rom, which goes with msx2.rom |

The European ones run at 50 Hz, as European games expect. These too start cartridges only: they have no MSX BASIC, and cbios_basic.rom from the same place is an unfinished experiment, not a BASIC you can use. Leave cbios_disk.rom out as well. With the files in place, -cbios starts the built-in one.

### Disks with C-BIOS

The built-in C-BIOS has a disk ROM of its own that starts MSX-DOS 1 disks. With no cartridge and no disk it first asks **Enter date (M-D-Y):**. Press Return to go on, or start with -nodisk. A disk whose program is in BASIC makes it start again and again: that disk needs your own BIOS.

## The Menu

**F12** opens the menu over the MSX's picture. The MSX stops, silent, until it is closed. The arrows move, Enter chooses, left and right change a value, and Esc goes back, or closes the menu from its first page.

{widths: 14,38}
| Entry | What it is for |
| Cartridge | A list of the .rom files. The one chosen goes in, and the MSX starts again with it |
| Drive A, Drive B | A list of the .dsk files; (empty the drive); or (a new blank disk), which makes DISK01.dsk (or the next free number), 720 KB and ready to use |
| Machine | The MSX2 or the MSX. Changing it starts the other one |
| Video | The BIOS's own, 50 Hz or 60 Hz |
| Arrow keys | The cursor keys, or joystick 1 |
| Reset | The MSX started again |
| Exit to MMBasic | Back to MMBasic |

In the lists, the names in < > are folders, and <..> goes back up.

What an MSX program writes to a disk goes into its file on the card a few seconds after it has finished, and when you open the menu or leave.

## The Keys

The keys type what is printed on them, following OPTION USBKEYBOARD. The MSX's own keys:

{widths: 18,34}
| On the MSX | On the Colour Maximite 2 |
| F1 to F5 | F1 to F5. F6 to F10 are F6 to F10 |
| STOP | End, or Pause. CTRL+STOP, which stops a BASIC program, is Ctrl with it |
| SELECT | Page Up |
| CLS/HOME, INS, DEL | Home, Insert, Delete |
| BS | Backspace |
| CAPS | Caps Lock |
| GRAPH | The left Alt |
| CODE | The right Alt |
| The arrows | The arrow keys |

F11 makes the arrow keys joystick 1, with the space bar and the left Alt its two buttons, and F11 again makes them the cursor keys. F12 is the menu, and Ctrl+Alt+End leaves.

Ctrl-C is an MSX key here, so it does not end the program.

## Joysticks

The first two USB gamepads are the MSX's joysticks 1 and 2. The d-pad or the left stick moves, circle and cross (or A and B) are the first button, triangle and square (or X and Y) the second. Start is the space bar, which starts most games, and Select is Esc. A DualShock 3 sends nothing until its PS button has been pressed.

## The Screen

Most of the MSX's screens are shown in MODE 7. The ones with 512 dots a line or 80 columns, SCREEN 6 and 7 and SCREEN 0 at WIDTH 80, are shown in MODE 8, so your monitor may take a moment to lock on when an MSX2 program changes to one of them. On a Generation 1 those three have 256 colours in place of the MSX2's 512, so some shades are a little different.

## The Serial Console

What is typed on the serial console is typed on the MSX. A few control characters are the program's own:

{widths: 16,36}
| Character | What it does |
| Ctrl-C | CTRL+STOP |
| Ctrl-^ (30) | The menu. In the menu, the arrows or Ctrl-P, Ctrl-N, Ctrl-B and Ctrl-F move, and Enter and Esc are as on the keyboard |
| Ctrl-\ (28) | Prints the MSX's text screen on the console, or the menu while it is open |
| Ctrl-T (20) | Saves the screen as msx.bmp |
| Ctrl-] (29) | Back to MMBasic |

## What Is Not There

Cassettes, the MSX2+ and the turbo R, and the FM music of MSX-MUSIC cartridges: a game with FM music plays its PSG sounds alone.

## What Has Been Tried

Worked from the serial console, with C-BIOS. On a Generation 1, C-BIOS 0.29 from the site above, for the MSX, the MSX2 and the European MSX2. On a Generation 1 and a Generation 3: the game Tales of Popolon, the MSX2's screens from SCREEN 5 to SCREEN 8, and 80 columns. On the Generation 3 alone: The Menace from Triton, the MSX2 game Lilly's Saga on its 1.2 MB MegaROM cartridge, the menu, and a new blank disk.

Not yet tried: an MSX's own BIOS, with its BASIC and disks, a USB keyboard, gamepads, cartridges with the SCC, and a hard disk.

## Leaving

Ctrl+Alt+End, or Exit to MMBasic on the menu. Either writes the disks back to the card.
