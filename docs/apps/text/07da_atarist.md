# The Atari ST Emulator

This is an Atari ST with 1 MB of memory (or up to 4 MB), its Shifter graphics and its YM2149 sound chip. It is esp32ste, Robert Lucencic's emulator, with Karl Stenerud's Musashi 68000, made to run on the Colour Maximite 2. It runs at the ST's own speed, with its sound, in all the programs it has been tried with.

It has a colour and a black and white monitor, two floppy disk drives, a folder of the SD card as a hard disk, the mouse and two joysticks.

It needs a Generation 2 or a Generation 3, and firmware 8.00.00b1 or later. It has been tried with 8.00.00RC6. A Generation 1 says "Needs a G2", and older firmware "Needs a newer firmware".

## What You Need

- **TOS**, the ST's operating system. The free EmuTOS comes with the emulator, so it starts as it is. Atari's own TOS is better for games, as some disks start by themselves only with that, and you provide it (see TOS, below).
- **Disk images** of the programs you want to run (see Finding Software, below).

## TOS

### EmuTOS, Which Is Included

EmuTOS 1.4 is a free replacement for Atari's TOS. The British version, etos192uk.img, is in A:/atarist, and the emulator uses it if there is no TOS of Atari's there. It gives you the ST's desktop, and some games run with it. It does not start a disk's program by itself when the disk asks the desktop to: open the program from the desktop.

EmuTOS in 18 other languages, American English among them, is free from https://sourceforge.net/projects/emutos/files/emutos/1.4/ in the file emutos-192k-1.4.zip. Copy the one you want to A:/atarist as tos.img: etos192us.img is the American one and etos192de.img the German.

### Atari's TOS 1.04

The version to use is **TOS 1.04, the British version, of 1989**, also called Rainbow TOS. Everything under What Has Been Tried, below, was tried with this one. It is a file of exactly 192 KB:

{widths: 16,36}
| About the file | What it must be |
| Version | TOS 1.04 (1989), GB (UK), for the ST and Mega ST |
| Size | 196,608 bytes |
| CRC-32 | A50D1D43 |
| MD5 | 036c5ae4f885cbf62c9bed651c6c58a8 |
| Name on the card | A:/atarist/tos.img |

It is still copyright, so it does not come with the emulator, and roms.bas does not fetch it. If you have an ST, you can save its own TOS to a file with the usual ST tools. If you do not, a copy is in the list at:

https://www.planetemu.net/en/roms/atari-st-operating-systems-img

It is the one named **TOS v1.04 (1989)(Atari)(Mega ST)(GB)[Rainbow TOS]**. You download it, with a web browser on a PC, and use it at your own risk.

1. Take the .img file out of the .zip file.

2. Rename it to tos.img.

3. Copy it to A:/atarist.

To check that you have the right file, type this in a command window on the PC, in the file's folder, and compare the answer with the MD5 above:

```
certutil -hashfile tos.img MD5
```

There are others that you may meet:

- **TOS 1.04 for other countries** has the same size and should work, with that country's keyboard and messages. None has been tried.
- **TOS 1.00 and 1.02**, for the ST, are of the same size too. They have not been tried.
- **TOS 1.06, 1.62 and 2.06** are for later machines, the STE and the Mega STE. Do not use them here.
- **TOS on a floppy disk** (a .st file) is not what the emulator needs. It needs the ROM's own contents.

## Finding Software

These are given away by their authors, and all have been tried here:

{widths: 22,30}
| Program | Where it is |
| Ballpark, Flipped, Square Off | https://aoakley.com/atarist |
| Rumble | https://hewco.itch.io/rumble |
| Exchange Puzzle | https://rainbow-bytes.itch.io/exchange-puzzle |
| Randominer | https://anarcholab.itch.io/randominer |
| Miracle Boy in Dragon Land | https://samsoft.itch.io/miracle-boy-in-dragon-land |
| Whack A Virus (black and white only) | https://sweyc.itch.io/whack-a-virus |
| Cosmos Chronicles (in French) | https://gamopat-studio.itch.io/cosmos-chronicles-atari-st |

More new games for the ST are listed at https://itch.io/c/3472250/atari-st-games. Some are free and some are sold. Those made for the STE do not run here.

Large collections of the ST's games, applications and magazine disks are at:

https://www.planetemu.net/en/machine/atari-st

The commercial ones are still copyright, and the site shows no permission for them: you download and use them at your own risk. Take the sets marked [ST], [STX] or [DIM]. The emulator does not read those marked [IPF], [SCP], [HFE], [RAW] or [STT].

If a program comes in a .zip file, take the disk image out of it first. The emulator does not look inside a .zip.

### The Kinds of File

{widths: 12,26,14}
| File | What it is | Can the ST write to it? |
| .st, .img | A disk's sectors in order | Yes |
| .msa | The same, packed | Yes |
| .stx | A copy of an original disk, with its copy protection | Yes, but what it writes is kept in a second file (below) |
| .dim | A disk copied with FastCopy Pro | Yes, if it holds the whole disk. If it holds only the sectors in use, no |
| .prg, .tos | A program, not a disk | Put it in a folder used as drive C: (below) |

What the ST writes to a .stx disk goes in a file beside it with a dot before its name, so for game.stx it is .game.stx.st. Copy both if you move the disk to another card.

Disks as .ipf files are not supported. For a game with copy protection, look for a .stx.

An .img file of exactly 192, 256, 512 or 1024 KB is taken as a TOS, not as a disk.

## Starting It

```
CHDIR "A:/atarist"
RUN "atarist.app"
```

The disk menu comes up, with the disks in A:/atarist. Choose one with the arrow keys and Enter, then **Start the ST again with it in A:**. To go to the ST's desktop with no disk, press Esc.

To start with a disk, name it after the comma, without quotes, with its folder if it is in one. A second disk goes in drive B:

```
RUN "atarist.app", games/ballpark.st
```

A name with spaces in it cannot be typed as it is: choose that disk from the menu, or rename its file.

A disk made to start by itself does so. For others the desktop comes up: open drive A: and then the program, a file ending .PRG or .TOS, with a double click.

### The Disk Menu

Press **F11** at any time, in the middle of a game too. The ST stops while the menu is up. The menu lists the disk images and the folders in a folder of the card.

{widths: 18,34}
| Keys | What they do |
| Up, Down, Page Up, Page Down, Home, End | Move through the list |
| A letter or digit | The next name that starts with it |
| Enter | Open the folder, or choose the disk |
| Backspace, Left | The folder above |
| Esc, F11 | Back to the ST as it was |
| F12 | Back to MMBasic |

A disk chosen offers these:

- **Start the ST again with it in A:** restarts the ST with that disk. Use this to change to another game.
- **Put it in A: (a disk change)** changes the disk, as by hand. Use this when a game asks for its next disk. If the disk is in A: already, this takes it out.
- **Put it in B:, the second drive** does the same for drive B:.
- **Leave it** goes back to the list.

Two more lines are in every list:

- **[ A new blank disk, made here ]** makes an empty 720 KB disk in the folder shown, blank1.st, then blank2.st and so on. The menu then offers to put it in a drive.
- **[ This folder as drive C:, and start the ST again ]** makes the folder shown the ST's hard disk (see Drive C:, below). In the folder that is drive C: already, the line is **[ No drive C:, and start the ST again ]**.

A gamepad works the menu too: up and down move, a face button chooses, and left goes to the folder above.

### Choices

Add any of these after the disks, or in place of them:

{widths: 14,38}
| Choice | What it does |
| file.img | Another TOS in place of tos.img, such as etos192uk.img |
| -c folder | That folder of the card as drive C: |
| -mono | The black and white monitor |
| -60 | The colour monitor in 640 x 480 at 60 Hz (see The Display) |
| -ram 2048 | An ST with 2 MB, for a program that asks for more than 1 MB. It can be 512, 1024, 2048 or 4096 (KB) |
| -mouse 50 | The mouse at half its speed. Any percentage will do |
| -nosound | No sound |
| -stats | Its speed and its time to spare, printed on the serial console every 1,000 of the ST's frames (20 seconds) |

For example, to try a game with EmuTOS though tos.img is there:

```
RUN "atarist.app", games/ballpark.st etos192uk.img
```

## Drive C: a Folder of the SD Card

A folder of the card can be the ST's hard disk, drive C:. Its files are used where they are, so you can copy a program into it on a PC, and find on the PC what the ST has saved.

```
RUN "atarist.app", -c c
```

This uses the folder A:/atarist/c, which you make first. The disk menu can do it too. The ST starts from C: if there is no disk in A:, with its AUTO folder and its saved desktop.

- ST file names have up to 8 letters, a dot and 3 more. Longer names on the card are cut short.
- A game that reads its disk by the sector, or has copy protection, cannot run from C:. Use its disk image.
- The sound can stop for a moment, up to a quarter of a second, while a large file is loaded from C:. A floppy disk never does this, as its image is held in memory.
- A folder with hundreds of files is slow to open on the desktop: 3 seconds for 300 files.
- Give the ST a folder of its own. An ST program can delete anything in the folder it is given, and in the folders inside it.

## The Display

The colour monitor is shown in 720 x 576 at 50 Hz, the standard 576p picture. The ST's low resolution (320 x 200 in 16 colours) is doubled, and its medium resolution (640 x 200 in 4 colours) has its lines doubled. Round them is the ST's border, with whatever a program shows in it.

Most European games run the ST at 50 frames a second. Each of those is one frame of the monitor, so movement is smooth. Most monitors take this mode. If yours shows it off to one side, try its auto-adjust button.

With -60 the screen is 640 x 480 at 60 Hz, with less of the border. Use it if your monitor does not take 50 Hz, or for a program that sets the ST to 60 Hz. A 50 Hz game keeps its right speed there, and so does its music, but smooth scrolling judders slightly.

The black and white monitor, -mono, is the ST's high resolution, 640 x 400, in a 720 x 400 screen at 70 Hz. A real ST has one monitor or the other, and most games are for colour: a program started with the wrong one usually says so.

## The Keys

The keys are taken by their place on the keyboard, as on the ST's. With the British TOS or EmuTOS, the symbols are where a British keyboard shows them.

{widths: 18,34}
| Keys | What they do |
| F1 to F10 | The ST's F1 to F10 |
| F11 | The disk menu |
| F12, or Ctrl+Alt+End | Back to MMBasic |
| Ctrl+Alt+Del | The ST started again |
| Page Up | Help |
| Page Down | Undo |
| Home | Clr Home |
| Alt | Alternate |
| Ctrl-P | A picture of the screen, saved on the card |
| The arrows, Insert, keypad | The ST's |

Ctrl-C is the ST's Control and C here, so it does not end the program.

Ctrl-P saves the ST's screen as atarist1.bmp, then atarist2.bmp and so on, in the folder the program was started in. It takes about 2 seconds, while the ST goes on, and a line at the foot of the screen then gives the file's name.

On the serial console, Ctrl-D is the disk menu, Ctrl-P a picture, and Ctrl-] goes back to MMBasic.

## The Mouse and Joysticks

A USB mouse is the ST's mouse. Plug it into the Colour Maximite 2 itself, not into a hub, if it is not found.

The first USB gamepad is the joystick in port 1, where nearly all games look, and the second is the joystick in port 0, which the ST shares with the mouse. The d-pad or the left stick steers, and any of the four face buttons fires.

## Saving Your Work

What the ST writes to a disk goes into its file on the SD card, a moment after the ST stops writing, so saved games, high scores and your own work last. This is also done when you leave with F12. Do not switch off in the second or two after something is saved.

A disk whose file is read-only (set on a PC) is a write-protected disk: the ST says so if it tries to write to it. Some games stop if they cannot write to their disk.

For your own files, make a blank disk with the menu and put it in B:, or use a folder as drive C:.

## Leaving It

Press **F12** or **Ctrl+Alt+End** to go back to MMBasic, in the disk menu too.

## What Has Been Tried

All on a Generation 3 with firmware 8.00.00RC6 and the British TOS 1.04, with the sound on, for a minute or more each. Popeye 2, Rumble, Randominer, Miracle Boy and Cosmos Chronicles have been run both at 50 Hz and with -60, the others with 60 Hz alone. A Generation 2 has the same processor and memory, but has not been tried.

- **From .st disks:** Ballpark, Flipped, Square Off (two versions), Rumble, Exchange Puzzle, Randominer and Miracle Boy in Dragon Land in colour, and Whack A Virus in black and white. All ran at full speed with no break in the sound.
- **From an .msa disk:** a small demonstration, the same.
- **From a .dim disk:** Popeye 2, its first level played with a gamepad, the same.
- **From .stx disks:** Atari's own demonstration for shops, the Discovery Pack, and 'Nam 1965-1975 (Domark), which has Rob Northen's Copylock protection. It passed its check, and a mission was started with the mouse.
- **From drive C:** Cosmos Chronicles and Miracle Boy.
- **The keyboard, the mouse and two gamepads**, at once, by hand.
- **Saving:** disks written by the ST were read back and compared, .st and .msa.
- **More memory:** Rumble with 2 MB, Randominer with 4 MB.

The games were not played through. Disks that hold only their used sectors (.dim) have been tried only with ones made for the purpose, and copy protection that uses fuzzy bits has not been tried with a real game. Programs for the STE, the TT and the Falcon do not run.

## Licences

esp32ste and Musashi are under the MIT licence. EmuTOS is under the GNU GPL version 2, and its source is at https://sourceforge.net/projects/emutos/files/emutos/1.4/. Atari's TOS and the games are the property of their owners and do not come with the emulator.
