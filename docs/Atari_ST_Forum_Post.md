# An Atari ST for the Colour Maximite 2

The Colour Maximite 2 can now be an Atari ST. The new emulator, **atarist.app**, runs the ST's games and programs at their own speed, with sound. It is in a new copy of the programs zip for 8.00.00RC6.

https://github.com/UKTailwind/CMM2V1.5/releases/tag/v8.00.00RC6

**It needs a Generation 2 or a Generation 3.** A Generation 1 does not have the memory for it.

## What it does

- An Atari ST with 1 MB (or 512 KB), its Shifter graphics and its YM2149 sound, with a colour or a black and white monitor.
- Two floppy disk drives. It reads .st, .msa, .stx, .dim and .img disks. The .stx files are copies of original disks with their copy protection. It does not read .ipf.
- A folder of the SD card can be the ST's hard disk, drive C:.
- A USB keyboard, a mouse and two gamepads as joysticks.
- F11 is the disk menu, at any time. F12 goes back to MMBasic. Ctrl-P saves a picture of the screen.
- Saved games and high scores go into the disk's file on the card.

## To install it

The firmware has not changed. Download **CMM2_Programs_8.00.00RC6.zip** again and copy its **atarist** folder to the root of your SD card. Then:

```
CHDIR "A:/atarist"
RUN "atarist.app"
```

The zip also has a corrected Amiga emulator, so copy its **amiga** folder too if you use it: the sky in F17 Challenge is now in the right place. The other programs have not changed.

## The ST's operating system

EmuTOS, a free replacement for Atari's TOS, is included, so the emulator starts as it is. Atari's own TOS is better for games, as some disks start by themselves only with that. It is still copyright, so it is not in the zip.

The version to use is **TOS 1.04 (1989), the British version, 192 KB**. A copy is at:

https://www.planetemu.net/en/roms/atari-st-operating-systems-img

It is the one named:

```
TOS v1.04 (1989)(Atari)(Mega ST)(GB)[Rainbow TOS]
```

You download it and use it at your own risk. Take the .img file out of the zip, rename it to tos.img and copy it to A:/atarist. It should be 196,608 bytes, with this MD5:

```
036c5ae4f885cbf62c9bed651c6c58a8
```

## Software to try

No ST software comes with it. These are given away by their authors, and all of them have been run on the emulator:

- Ballpark, Flipped and Square Off, by Andrew Oakley: https://aoakley.com/atarist
- Miracle Boy in Dragon Land: https://samsoft.itch.io/miracle-boy-in-dragon-land
- Rumble: https://hewco.itch.io/rumble
- Randominer: https://anarcholab.itch.io/randominer
- Exchange Puzzle: https://rainbow-bytes.itch.io/exchange-puzzle
- Whack A Virus, which needs -mono: https://sweyc.itch.io/whack-a-virus
- Cosmos Chronicles, in French: https://gamopat-studio.itch.io/cosmos-chronicles-atari-st

There is a very large collection of games and applications at https://www.planetemu.net/en/machine/atari-st. The commercial ones are still copyright, so again you download and use them at your own risk.

## What to expect

- It has been tested on a Generation 3. **I have not run it on a Generation 2**, so reports from those are especially welcome.
- All the programs above ran at full speed. So did Popeye 2 and 'Nam 1965-1975, which has its original copy protection. None was played right through.
- Most European games run at 50 frames a second and the screen shows 60, so smooth scrolling judders slightly. The game and its music keep their right speed.
- From drive C: the sound can stop for a moment while a large file loads. Floppy disks do not do this.
- It is an ST, not an STE, so programs made for the STE do not run.

The App User Guide has a new chapter on it, with all the keys and options. It is on the same page.

The emulator is esp32ste by Robert Lucencic, with Karl Stenerud's Musashi 68000. My thanks to them both, and to the EmuTOS team.

If a program does not run, please tell me its name, the kind of disk file and the TOS you used.
