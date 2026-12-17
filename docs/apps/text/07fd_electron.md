# The Acorn Electron Emulator

This is the Acorn Electron of 1983, the BBC Micro's smaller relative, with 32 KB of memory and BBC BASIC. It is esp32electron, Robert Lucencic's emulator, made to run on the Colour Maximite 2. It has the Electron's seven screen modes, its sound, its cassette recorder, the Plus 1 with its two cartridge sockets and its joysticks, and two disc drives, by Acorn's ADFS or by the ACP DFS.

It runs at the Electron's own speed on every generation, with about three quarters of the processor to spare.

## The Electron's ROMs

The Electron's own ROMs are still copyright and do not come with the emulator. Copy them to A:/electron, beside the program, with these names:

{widths: 20,32}
| File | What it is |
| os and basic.rom | The operating system and BBC BASIC, 16 KB each. Or both in one file of 32 KB, os_basic.ic2 |
| adfs.rom | Acorn's disc system, the Plus 3's, 16 KB. For .adf, .adl and .adm discs |
| dfs.rom | The ACP DFS, 16 KB. For .ssd and .dsd discs |
| plus1.rom | The Plus 1's ROM, 4 KB. For its joysticks |

The first row is needed. The others are for what they name. roms.bas, in the root of the programs zip, fetches them all for you (see The ROMs and Game Data That Are Not in the Zip). If you have an Electron, its ROMs can be read out with the usual tools, and other Electron emulators use the same files. If you do not, the Elkulator emulator's version 1.0 for Linux has all five in it, which you download and use at your own risk: elkulator.acornelectron.co.uk/ElkulatorV1.0Linux.tar.gz. Its roms folder has os, basic.rom, adfs.rom, dfs.rom and plus1.rom, and its discs folder has WelcomeDisc.adf, Acorn's introduction to the Electron, as a first disc to try.

## Starting It

Put your tapes (.uef), discs and cartridges (.rom) in A:/electron too, and name one to start with it:

```
CHDIR "A:/electron"
RUN "electron.app", game.uef
```

A tape is loaded and run, a disc is started as SHIFT and BREAK start it, and a cartridge is put in before the Electron is switched on. With nothing after the name you are in BASIC. Words after the comma choose the rest:

{widths: 16,36}
| Words | What they do |
| name | That tape, disc or cartridge |
| -adfs, -dfs | The disc system fitted as it starts, with no disc |
| -real | Tapes play at the Electron's own speed |
| -place | The keys by their place on the keyboard, not by what is printed on them |
| -pad cursor | A gamepad is the cursor keys |
| -pad plus1 | A gamepad is the Plus 1's joystick |
| -stats | Its speed and its time to spare, printed on the serial console every five seconds |

## The Menu

**F12**, or Alt+M, opens the menu over the Electron's picture. The Electron stops, silent, until it is closed. The arrows move, Enter chooses, left and right change a value, and Esc goes back, or closes the menu from its first page.

{widths: 20,32}
| Entry | What it is for |
| Run a tape, disc or cartridge | A list of them all. The one chosen is started, as it is from the command line |
| Tape | A tape for the recorder, for LOAD and CHAIN to read |
| Rewind it, Take it out | What they say |
| A new tape, to record on | Makes TAPE01.rec.uef (or the next free number), for SAVE |
| Tape speed | Fast, or the Electron's own |
| Drive 0, Drive 1 | A disc for that drive, an empty drive, or a new disc: ADFS, 640 KB, or DFS, 200 KB |
| Disc system | None, Acorn's ADFS or the ACP DFS |
| Cartridge 1, Cartridge 2 | The Plus 1's two sockets |
| Keys | As printed, or by place |
| Gamepad | What a gamepad is to the Electron (see Joysticks, below) |
| Press BREAK | The Electron's BREAK key |
| Switch off and on | The Electron started afresh |
| Exit to MMBasic | Back to MMBasic |

Changing the disc system or a cartridge switches the Electron off and on, so save your program first. A disc system is fitted by itself when you choose a disc that needs it.

## Tapes

A tape is loaded about five times as fast as a real Electron's, and the picture jumps while it is. When a tape is run, the Electron is started with no disc system, because a disc system takes some of the memory that a tape's program may need.

To save a program on tape, make a new one with the menu, type **SAVE "NAME"**, and press Return at **RECORD then RETURN**. To load it again, choose **Rewind it** on the menu and type **CHAIN ""**.

## Discs

***CAT** lists a disc, and **SAVE** and **CHAIN** use it, as on a real Electron. On a new ADFS disc, type ***MOUNT** first. What the Electron writes goes into the disc's file on the card a second after it has finished, and when you leave.

## The Keys

The keys type what is printed on them, following OPTION USBKEYBOARD. Many games use keys for where they are. For those, choose **Keys: by place** on the menu, or start with -place. The Electron's own keys:

{widths: 18,34}
| On the Electron | On the Colour Maximite 2 |
| BREAK | F11, or Pause |
| CAPS LK/FUNC | Tab. Caps Lock is CAPS LK |
| f1 to f9, f0 | F1 to F10 |
| COPY | End, or Insert |
| DELETE | Backspace, or Delete |
| ESCAPE | Esc |
| The arrows | The arrow keys |

SHIFT and BREAK together start the disc in drive 0. Ctrl+Alt+End leaves.

Ctrl-C is an Electron key here, so it does not end the program.

## Joysticks

The Electron had no joystick port of its own, so most games are played with keys. The first USB gamepad presses them: the d-pad or the left stick is **Z**, **X**, **:** and **/**, the keys many games use for left, right, up and down, with Return and the space bar on its buttons. **Gamepad** on the menu makes it the cursor keys instead, or the Plus 1's joystick, for the games that could use one (this needs plus1.rom). A DualShock 3 sends nothing until its PS button has been pressed.

## The Screen

The picture is in the middle of MODE 1's 800 x 600, with each of the Electron's 256 lines shown as two.

## The Serial Console

What is typed on the serial console is typed on the Electron. A few control characters are the program's own:

{widths: 16,36}
| Character | What it does |
| Ctrl-_ (31) | BREAK |
| Ctrl-^ (30) | The menu. In the menu, the arrows or Ctrl-P, Ctrl-N, Ctrl-B and Ctrl-F move, and Enter and Esc are as on the keyboard |
| Ctrl-\ (28) | Prints the text on the Electron's screen on the console, or the menu while it is open |
| Ctrl-T (20) | Saves the screen as electron.bmp |
| Ctrl-] (29) | Back to MMBasic |

## What Has Been Tried

Worked from the serial console. On a Generation 1 and a Generation 3: BBC BASIC, modes 0, 2 and 6, the Welcome disc, and tapes, gzipped ones included. On the Generation 3 alone: modes 1, 4 and 5, the menu, BREAK, and a new disc (DFS) and a new tape, each written and read back.

Not yet tried: a USB keyboard, gamepads, cartridges, a new ADFS disc, and commercial games.

## Leaving

Ctrl+Alt+End, or Exit to MMBasic on the menu. Either writes the discs and the tape back to the card.
