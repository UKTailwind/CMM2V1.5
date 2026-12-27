# An Atari ST for the Colour Maximite 2, on the services of 8.00.00RC6

*25 December 2026, brought up to date 26 December. A plan for atarist.app, a loadable program. Stages 1 to 5 are done: on a Generation 3 it runs
at full speed, at 50 Hz, with its sound, disks, keyboard, mouse, joysticks, disk menu, pictures, and EmuTOS where there is no TOS. Stage 6, the games, has begun: eleven
free ones and three of Peter's disks run. The firmware's side was read from the v8.00.00RC6 tag (services version 27).*

Peter, 25 Dec 2026:

> I want to create an atari st emulator for the cmm2 and then later the pc3. There isn't one out there to copy so it will have to be
> developed from scratch. [...] We will need to emulate the Original ST Shifter graphics and the YM2149 sound.

> Develop a plan to do this using the system services in V8.00.00RC6

**There is one to copy after all**, found as stage 1 began: esp32ste, by Robert Lucencic, whose MSX and Electron the CMM2 already runs.
Asked whether to port it or to write our own, Peter chose the port (25 Dec 2026). The first plan, for a core of our own, is what this
replaces; its display, its services and its order of work are kept.

## Summary

- **The machine:** a 520/1040 ST with the original Shifter and no blitter: 512 KB to 4 MB (1 MB unless told otherwise), 320 x 200 in 16
  colours, 640 x 200 in 4, 640 x 400 in black and white; the YM2149; two floppy drives; mouse, keyboard and joysticks. esp32ste also has
  the Mega ST, STE and Mega STE. They cost nothing to leave in, and can be offered once the ST is right.
- **For a Generation 2 or 3.** A Generation 1 shows its picture from the AXI RAM, which the 68000 needs; it stops with "Needs a G2". Peter chose to keep to the
  G2 and G3 (26 Dec 2026).
- **RC6's services are enough but for one thing, a 50 Hz picture.** For that the program sets the display's own registers (`st_576p.c`), as the Amiga and BBC
  apps do: 720 x 576 at 50.00 Hz, each of the ST's frames one of the monitor's. It is what colour has unless told otherwise since 26 Dec 2026 (below). With
  `-60` it is MODE 8, and no register is written: five of the ST's frames in each six of the monitor's, so smooth scrolling judders slightly.
- **It is fast enough** (stage 2, below): the hardest test takes 12.5 ms, or about 15 with its picture put on the screen, of a frame's 16.6 ms on a Generation 3. The eleven free games tried run at full speed.

## What stage 1 found (25 Dec 2026)

All of this was on the PC. No board was used.

| Checked | Result |
|---|---|
| Its licence | MIT, as are esp32emu (its 68000) and Musashi. Its notes name Hatari often, as what it was measured against; I found no code said to come from it |
| Its PC program, built with gcc 15 in WSL | no warning, nothing changed |
| Its own tests | the blitter's, .MSA's and .STX's pass; so do its 68000's three sets (plain, the ST's, the prefetch) and the packed table's |
| EmuTOS 1.4 (192 KB, UK) on a plain ST with 1 MB | the desktop in low, medium and high resolution; two runs of each give the same picture, byte for byte |
| Its line keys, which say what to redraw | 599,800 lines, 753 changed, none missed |
| The whole machine compiled for the M7 | yes, its source unchanged; three small functions that the C library leaves out are in `st_cmm2.c` |

**Not done:** no Atari TOS has been tried, no game, and no comparison with Hatari of our own. The first plan's SingleStepTests were not
fetched; the 68000's own tests were run instead.

**"TOS v2.00" is not a ROM.** The file Peter gave is a 720 KB disk with one program, AUTO\TOS_2_0.PRG. Run from EmuTOS, it puts Atari's
later desktop on the screen, and it works. It replaces GEM and the desktop only (trap 2 moves into the RAM); GEMDOS, the BIOS and the XBIOS
stay the ROM's. It is a good test program, and an ST's own TOS is still wanted: **1.02 or 1.04, a 192 KB image.**

## What stage 2 found (25 Dec 2026, on Peter's G3 at 480 MHz, RC6)

Microseconds a frame, the mean of the last hundred, with an ST of 1 MB and EmuTOS. "Run" is the 68000 and the chips, "lines" the 200 lines
of the picture made in RGB565, "sound" the samples. The test disks are written by `host/demand.py`.

| Build | desktop | regs | sprites | lines | spectrum |
|---|---|---|---|---|---|
| Everything in the 8 MB: run / lines | 23,461 / 2,259 | 13,231 / 2,247 | 14,156 / 2,270 | 20,862 / 3,410 | 25,654 / 4,008 |
| The 68000 alone in the AXI RAM | 17,739 / 2,260 | 11,794 / 2,248 | 10,297 / 2,256 | 15,997 / 3,429 | 20,719 / 4,054 |
| The chips there too | 9,471 / 2,219 | 8,838 / 2,211 | 6,069 / 2,216 | 8,593 / 3,385 | 15,297 / 3,980 |
| **As it is now** | 6,868 / 1,893 | 6,560 / 1,904 | 4,771 / 1,899 | 5,792 / 2,936 | 8,123 / 3,432 |
| The same after 900 frames | 2,763 / 1,955 | 6,786 / 1,969 | 5,091 / 1,976 | 6,183 / 3,093 | 8,439 / 3,571 |

The first four rows are frames 201 to 250, when EmuTOS is still starting; the sound is about 515 more in each. Black and white (640 x 400,
71 Hz) after 900 frames: 2,695 / 3,998, and 362 of sound. The slowest single frame after the first hundred is 13.1 ms in all (spectrum). In
the first hundred each test from a disk has one frame of about 24 ms, probably the disk's file being read: to be looked at in stage 3.

- **The pictures are the PC's**: each test's checksum after 900 frames (and at 250 in each trial build) is the same on the G3 as on the PC.
- **What paid:** the 68000 and the chips in the AXI RAM (desktop's run from 23,461 to 9,471); opcodes read straight from memory, a palette
  write sent straight to the palette, eight pixels made at a time, and the busiest files compiled as one. Compiling with
  -fno-data-sections then took off another 4 to 18%.
- **What did not:** more in the ITCM than the 68000's loop. The memory's and the line maker's functions there too were 3 to 8% slower.
- **The 68000 is Musashi, as the Amiga app's is.** The idea of reading opcodes straight from memory is the Amiga patches'.

**The display** (`-show`: MODE 8,16, every row drawn again each frame and copied by the DMA2D four rows at a time, with none of the gaps
the Amiga app needs): ten minutes of the lines test, 30,500 frames, with none late, none
left undrawn, and the display never short of pixels; Peter saw it steady. The drawing and copying take 5.5 ms of a frame there, 4.2 for a
picture with one palette. The spectrum test has not been shown, as it flickers; by these figures it needs about 15 ms. Then a still picture
of bars, and the desktop: the page read back afterwards was right in all 400 lines and black in the 80 of border.

**A fault in my test disks.** The sprites could only set bits, so that sprites' and lines' screens filled with one light grey within a few
seconds. Peter saw it, as a blank screen, during the ten minutes. The timings in the first four rows are from those disks; the last row and
the checksums at 900 frames are from the mended ones.

**Not done:** a Generation 2, any game. (Black and white on the screen, and a real TOS: stage 3.)

## What stage 3 found (25 Dec 2026, on the PC and on Peter's G3)

With Atari's TOS 1.04 (the UK's, from Peter's own file) and EmuTOS. A test disk's program (`host/testdisks.py`) uses the drives through the
TOS: it reads a 60,000-byte file, writes it to A: and B:, reads both back, makes a folder with a file in it and deletes a file.

- **The disks are right.** The same runs on the PC and on the G3 left the same .st and .msa files, byte for byte; what the ST wrote was read
  back from them apart from the emulator. Also right on the PC: disks changed with a window open, a read-only file (the ST finds the disk
  write-protected), and esp32ste's own test of .stx disks being formatted and written.
- **A disk is held in memory whole** (patch 0002), so a game's loading never waits for the card, and stage 2's slow frame has gone: the worst in
  900 is 13.6 ms. What the ST writes goes to the card's file 0.2 s after it stops, or each second of a long write, and before the disk leaves
  its drive. That held the ST up for some tens of ms (8 frames not shown in a run that wrote 120 KB); an .msa, packed again a second after the
  last write, for 0.3 s. Stage 4 has cut both into small steps.
- **A file's date is not needed** for .msa any more: its unpacked copy was a second file on the card, and is now in memory.
- **In real time:** TOS 1.04's desktop, the bars and a disk being read have no frame late, and the black and white monitor (MODE 19) has none in
  1,500. Every line of the page read back was right in both modes.
- **Keys, mouse and joysticks** are read each millisecond, also while a frame is being made. Scripted ones light the right places of a test disk
  that shows what the ST's keyboard chip sends (`input.st`), with the same pictures on the PC and the G3.
- **Tried by Peter on the G3, and right:** a keyboard, a mouse and two joysticks at once, a DS4 (the first gamepad: port 1) and a DS3 (the second:
  port 0). The mouse, plugged in while the program ran, was found at once. No frame was late in those 14,000.

## What stage 4 found (25 Dec 2026, on the PC and on Peter's G3)

**The sound is made here, not by esp32ste's `audio.c`**, which is the STE's too, takes the noise and the envelopes once a sample, and makes
25,033 samples a second. `st_sound.c` runs the YM2149 at its own pace, 250,664 ticks a second, up to the cycle of each write to it, and puts
the output straight into samples at the stream's rate: 44,117 a second on the G3. Patch 0004 is only the place where the writes are handed over.

- **The samples are right.** `host/soundcheck.py` works out from the ST's writes alone what each sample should be. Over 48 s and 28,310 writes
  the furthest is 7.3 of 32,768 away, and 0.5 as a rule. The test disk (`sound.st`) plays a scale, three channels, 15 volumes, noise, two
  envelopes, and a sound from samples put into a volume register 12,800 times a second. Its notes are within 3.4 cents of the piano's,
  which is as near as the chip's periods come; the sampled note is 440.0 Hz.
- **The buffer** is 68 ms on average. The firmware takes 1,024 samples each 23 ms; the display is the ST's clock, so the step is trimmed, by
  0.5% at most, to keep it there.
- **Saving no longer stops the ST.** What it wrote goes to the card between frames in steps: 16 sectors of a .st, or two tracks of an .msa,
  the two drives by turns (patch 0002 again). The longest step was 9 ms for a .st, and 34 ms for an .msa, a second or so of 6 ms steps in all.
  With both drives' .msa saved while the sound ran there was no gap, and 3 frames in 1,000 were not shown. If the power goes while an .msa is
  packed, the old one is still there; only between the last two steps, a frame apart, is the new one there alone, as `.<name>.new`.
- **Black and white keeps the ST's own 71.47 frames a second** on MODE 19's 70.11, so its sound is not flat: one frame in 52 is run and not shown.
- **On the G3:** its samples are the PC's, all 2,114,136 of them (checksum **A4E285E4** for `sound.st -frames 2400 -sound`, with TOS 1.04).
  Ten minutes in real time, 30,500 frames, had none late, none left undrawn and no gap; the fewest samples waiting were 2,124, where 1,024 are
  wanted. The disk menu, opened and left three times, made none either. Peter heard the test disk: "sound great".
- **It costs less:** about 155 us of a frame, where esp32ste's took 515, and 1.3 ms while a program plays samples, the ST's own work for them included.

**A game's music** was checked on 26 December (below). **Not done:** the three channels are added up, as esp32ste does; on a real ST they share one
resistor, and two or three loud ones together come out a little less loud than their sum. No measured figure for that was found.

## What stage 5 found (25 Dec 2026, on the PC and on Peter's G3)

- **EmuTOS starts when there is no `tos.img`.** With none named, the program looks for `tos.img`, then `etos192uk.img`, then `etos192us.img` (the
  names EmuTOS comes with), each in the current folder and then in its own. It says so on the console when it takes EmuTOS. A `tos.img` that is
  there but no good is reported, not passed over. All seven cases were tried on the PC, and EmuTOS in place of `tos.img` on the G3.
- **Ctrl-P or Print Screen saves the screen** as `atarist1.bmp` and on, 24 bits, in the current folder: 640 x 480 with the border, 640 x 400 in black
  and white. The ST is not given that Ctrl-P. The rows are kept when the key comes and written four lines after each frame, so the picture
  takes about 2.4 s to be there, the sound goes on without a gap, and in colour no frame is late. A line at the screen's foot then gives its name.
- **On the G3** the file is the screen, dot for dot, and MMBasic's LOAD BMP reads it. A second picture asked for during the first waits for it; one
  begun just before F12 is finished first. In black and white the start of the file held the ST up for 43 ms once: 3 beats late, no gap.
- Ctrl-P on the USB keyboard tried by Peter on the G3, 26 Dec 2026: saved in 2.4 s, and the picture shows Ctrl held and no P, so the ST was not
  given it. Print Screen is not proved: no report with its code (0x46) came from the keyboard in that run (not pressed, or it needs Fn).

## More kinds of disk, drive C: and the first games (26 Dec 2026)

Peter asked for .img, .dim and a folder as drive C:; .ipf is left out for now.

| File | What it is | Written back |
|---|---|---|
| .st, .img | the disk's sectors in order. An .img of exactly 192, 256, 512 or 1024 KB is taken as a TOS | yes |
| .msa | the same, packed a track at a time | yes |
| .stx | Pasti's, for copy-protected originals | what esp32ste does |
| .dim | FastCopy Pro's: 32 bytes, then the whole disk | yes |
| .dim, used sectors only | the system sectors, then only the clusters in use | no: the ST finds it write-protected |
| a folder of the card (`-c folder`, or in the disk menu) | drive C:, its files read and written where they are | yes |
| .prg, .tos | a program: put it in the folder that is drive C:, and open it from the desktop | |

- **.dim** (in `floppy.c`, patch 0005): the header's fields as an article in the disk magazine Alive 10 gives them. A header that does not fit the file's length, or
  an image that does not start at track 0, is refused. Tried with ones `testdisks.py` makes and with a whole-disk one from Peter (Popeye 2, below), whose
  header's fields all agree with its size and its boot sector. **No used-only .dim but our own has been tried.**
  A used-only .dim cannot hold a disk that is loaded by track (Miracle Boy's, Popeye 2's): its data is in sectors the FAT calls free.
- **.stx** is read whole into memory when it is put in, as the others are (patch 0005; its Pasti code is esp32ste's). It had been read from the card a few
  tracks at a time as the head came to them, and that held frames up (the Discovery Pack, below). If there is no memory for it, it is still read from the
  card so (tried on the PC only: on the G3 two of 1.9 MB fit). One cut short or damaged is refused.
- **Drive C:** is esp32ste's own `gemdos.c`: a small cartridge takes GEMDOS's calls for C: and answers them from the folder. The ST starts from it with no
  disk in A:, its AUTO folder and DESKTOP.INF with it. A program that goes to the disk's sectors, or a copy protection, cannot use it.
  Four of the ways of Atari's GEMDOS that esp32ste keeps for its TT are used for the ST too (patch 0005): a read asked for more than is left of
  the file gives what there is (**Cosmos Chronicles** reads its data with a count of $FFFFFF, and stopped without this), a program shorter than its
  header says is loaded, names are cut to 8.3, and seeking past a file's end is refused.
  MMBasic takes 0.6 s to count the card's free space the first time, so it is asked before the ST starts.
- **The test:** `testdisks.py folder` makes a folder with a program that does 28 things to it (opening, seeking, folders, renaming, listing, a long
  name, another program run). All 28 right on TOS 1.04, EmuTOS and in black and white on the PC, and on the G3.

### The first games

Eleven programs whose authors give them away, in `dl/games` (git ignores it; for testing only, not to be passed on). Each was played by a script on the PC first, then on the G3 in
real time with sound, 3,400 to 4,000 of the ST's frames, with TOS 1.04. **On the G3 every picture taken on the way was the PC's.**

| Program | From | On the G3 |
|---|---|---|
| Ballpark, Flipped, Square Off (two versions; Andrew Oakley) | .st | no frame late, no gap in the sound |
| Rumble (83 tracks of 11 sectors), Exchange Puzzle | .st | the same |
| Randominer | .st | one frame late, while the disk it had written was saved |
| Miracle Boy in Dragon Land (81 tracks of 10; needs 1 MB) | .st, and drive C: | none late from the disk; C: below |
| Whack A Virus (black and white only) | .st | no beat late; one frame in 52 not shown, as always on that monitor |
| TSTD0HMG, a cracktro | .msa | no frame late, no gap |
| Cosmos Chronicles | drive C: | below |

- **The longest frame** was 15.3 ms of the 20 a 50 Hz frame has (Randominer's, with the saving, 33.7).
- **From drive C:** a program or a file is read from the card while the ST waits, in one frame, and the sound can break for a moment then: Cosmos Chronicles' 335 KB
  program takes 267 ms, Miracle Boy's start 158 ms and a load during it 61 ms (2 and 3 gaps in 80 s, all at loads; none while they play). It was 346, 182 and
  69 ms until files were read 16 KB at a time. A floppy's image is in memory, so a disk never does this.
- **A folder opened on the desktop** takes 0.3 s with 60 files and 3.0 s with 300, as the services' dir_read gives no date and each file is asked for its own (in
  `CMM2_todo.md`). 500 single bytes written to a file take 0.14 s in all.
- **The whole card can be drive C:**, `-c "A:/"`, in quotes: MMBasic takes away the space after an unquoted / and the next option is lost. An ST program can then
  delete anything on the card, so a folder of its own is better.
- **All the formats** on the PC: the games as .st, .img, .msa, .dim and used-only .dim. Where a picture differed it was the write protection: TOS takes other paths with a
  protected disk, and a read-only .st gives the same pictures as a used-only .dim. Randominer writes to its disk, and stops at TOS's own message if it cannot.
- **Their sound**, eight of them on the PC, against what their writes to the YM2149 say it should be (`soundcheck.py`): at most 31 of 32,768 away, 2 or less as a rule.
- **EmuTOS** runs Ballpark and Miracle Boy. Randominer's disk asks the desktop to start it by a line in DESKTOP.INF, which EmuTOS does not read: open it by hand.
- **Not found:** a .stx or a FastCopy .dim that may be copied freely.

### Peter's three disks

Put in the downloads folder by Peter for this, 26 Dec 2026; copies in `dl/stx` and `dl/dim` (git ignores both). Neither showed flashing that would trouble a monitor.

- **Atari Discovery Pack, a .stx:** Atari's demonstration for shops, which goes round by itself (a round is about 8,400 frames, 2.8 minutes) and makes no sound. 80 tracks
  of 9 ordinary sectors on one side, then two unformatted. It has no copy protection. It runs on TOS 1.04 and EmuTOS, with 512 KB and 1 MB; in black and white it says that it needs colour.
- **Popeye 2, a .dim:** 80 tracks of 10 sectors on two sides, started by its boot sector and loaded by track (its FAT is empty). Its introduction, title, loading and
  first level run on TOS 1.04 and EmuTOS, with 512 KB and 1 MB. Its sound is at most 47 of 32,768 from what its writes to the chip say, 2 as a rule: sampled
  sounds played through the volumes, then a tune in C major. Peter played it on the G3 with a gamepad: "popeye run OK".
- **'Nam 1965-1975 (Domark, 1991), a .stx with Rob Northen's Copylock:** 80 tracks of 10 sectors on two sides. Sector 6 of the first track, which begins "Rob Northern Comp",
  has a checksum error and takes 17,125 us to read where an ordinary one takes 16,384. **The protection is answered:** the game starts from the .stx, and
  the same sectors as a plain .st crash as the check is made. What it checks is the time: with the ordinary time in the .stx the game does not start, and without
  the checksum error it does. It starts by itself on TOS 1.04, with 512 KB and 1 MB, and a mission was begun and a unit
  given its orders by the mouse. From EmuTOS it has to be opened by hand. "Press Space Bar" takes no key for the first 5 s of the music; the
  disk is not being read then, so it looks like the game's own wait. The music is sampled, 30,600 writes a second to the sound chip, the most of any so far;
  it is at most 63 of 32,768 from what they say, 2 as a rule. Fuzzy bits have still been tried only by esp32ste's own test.
- **On the G3**, in real time:

| Disk | Frames | Late | Gaps in the sound | Longest frame |
|---|---|---|---|---|
| Discovery Pack, read from the card as it went | 8,001 | 12, all while it loaded | 0 | 33.7 ms |
| Discovery Pack, read whole when put in | 4,001 | 0 | 0 | 13.4 ms |
| Popeye 2 | 4,000 | 0 | 0 | 13.2 ms |
| 'Nam, from its start to a mission | 5,601 | 0 | 0 | 13.6 ms |

  Every picture taken of the Discovery Pack and of 'Nam was the PC's. Popeye's were too when the script alone played it; in the timed run Peter's gamepad was playing as well.

## 50 Hz, and more memory (26 Dec 2026)

Peter asked whether 720 x 576 at 50 Hz had been tried, then for it to be the default: "Colour goes to 50 Hz, tested on the G3; 60 Hz stays as an option".

- **The screen** is CEA-861's 576p, 864 x 625 at 27.000 MHz, set over MODE 1's page in 16 bits and put back at the end, however the program ends. All ten registers read the
  same at the prompt before and after. The display's layer keeps MODE 1's line length, so the firmware's TEXT for the disk menu goes where it should.
- **The picture** is 360 x 288 of the ST's pixels. esp32ste makes every frame with its border (`st_show_borders`), 416 x 276, of which 20 pixels are kept each side, and the 200 lines
  begin at the 42nd row, where a television has them. So the border shows a program's colours line by line, where MODE 8 had one colour above and one below. An ST at 60 Hz has
  no border made for it: each line's own colour is put at its sides.
- **The beat:** a 50 Hz frame is one beat. A 60 Hz ST runs six frames in five, and one in six is not drawn.
- **On the G3**, with sound, 900 frames took 18.00 s. 4,000 each of Popeye 2, Rumble, Randominer, Cosmos Chronicles and Miracle Boy: the display never short of pixels, every line of the
  page right when read back, and none late but where the card is read or written, as before (Randominer's save, 1; drive C:'s loads, 13 and 20). Every picture's checksum was the PC's.
- **The time:** all 288 rows drawn again each frame, the hardest case, take 9.8 ms with the lines test, and 17.3 with the frame's running, of 20. The games' longest was 17.9.
- **Tried by Peter on the G3:** the desktop with the mouse at 50 Hz, for over a minute, "working nicely".
- **`-60` gives the pictures it gave before**, byte for byte on the PC in nine tests, and black and white is unchanged.
- **2 and 4 MB** (`-ram 2048`, `-ram 4096`), as Randominer recommends 2 MB when it starts, and Peter: "we have loads of memory on the G2/G3". More than 1 MB comes from MMBasic's
  memory (15 MB free on the G3), so the program's own 8 MB keeps its room for the disks. Rumble with 2 MB, Randominer with 4, and a .stx of 1.9 MB with a second disk beside it: no slower, and
  the PC's pictures. Randominer's save broke its sound once in that run. 1 MB stays the default, as an ST had.
- **Not done:** a Generation 2.
- **A test with a script takes no notice of the gamepads, keyboard and mouse** now. Two runs had pictures of their own because someone was playing.
- **"No blitter"** on Randominer's first screen is the game's own finding, and right: a plain ST has none.

## What there is

`apps/atarist/`:

| File | What it is |
|---|---|
| `make.py` | fetches esp32ste (8efcf54) and esp32emu (65cac1d) and builds `out/atarist.app` |
| `st_cmm2.c` | the platform: the options, the TOS, the disks' and pictures' saving, the speed test, a test's scripted input |
| `st_core.c` | the machine's busiest files compiled as one |
| `st_play.c` | the picture on the screen, and the display as the clock |
| `st_576p.c` | 720 x 576 at 50 Hz, and MODE 1 put back after it |
| `st_sound.c` | the YM2149, and its samples to the firmware's sound |
| `st_input.c` | keyboard, mouse, gamepads, the serial console's typing, and the disk menu |
| `host/bench.sh` | the same speed test built on the PC. Its checksums are what a CMM2 must print: **B2781CDC** for EmuTOS in colour (**B06F11BC** with `-60`), **2F24899B** in black and white, after 1500 frames |
| `patches/` | esp32emu 0001 the small opcode table, 0002 opcodes read from memory; esp32ste 0001 palette writes and the making of lines, 0002 disks in memory, 0003 the border's colour and a call every 32 lines for the input, 0004 the writes to the sound chip, 0005 .dim disks, a .stx held in memory, and drive C: |
| `host/demand.py`, `profile.py` | the five disks that load the machine; where the time goes, from a build that samples itself on the CMM2 |
| `host/testdisks.py` | the disks that test the drives, the input and the sound, and the check of what the ST wrote; `folder` and `checkfolder` the same for drive C:; `dim` makes a .dim of an .st |
| `host/soundcheck.py` | what the sound should be, from the ST's writes to the chip, against the PC test's `-wav` file |
| `dl/` | EmuTOS and Peter's disk; git ignores it, as it does the two repositories and `out/` |

From the Amiga app come the platform's ways (`amiga_cmm2.c`): the mouse, the disk menu, writing to the disk's file, the sound's ring. None
of pico-amiga's own files is used: they are GPL-3.

## The services used

| Need | Service (version) | How |
|---|---|---|
| The screen | video_mode | MODE 1,16 for colour, then 576p over it (`st_576p.c`); MODE 8,16 with `-60`; MODE 19,16 for black and white. Set once, at the start |
| Rows to the screen | dma2d_copy (6), dma2d_copy_nc (18), dma2d_busy | each batch of rows twice, for the two lines a row is shown on |
| The display's beat | frame_hook (6) | it counts, and nothing more; the main loop waits on the count |
| Fast memory | cmm2_axi_load, build.py --axi and --itcm (18) | the 68000 and its tables in the AXI RAM, the hottest code in the ITCM |
| Sound | audio_start (3) | fill reads a ring of samples made at the rate it returns |
| Keys | keys_raw (9), break_take (5), con_getc | by place, as the Amiga's; Ctrl-C goes to the ST |
| Mouse | mouse, mouse_set (4) | read every millisecond and put back in the middle |
| Joysticks | gamepad (13) | the first is port 1, the second port 0 |
| Disks | the C library's files, on the services | esp32ste reads an image whole and writes the changed sectors; dir_open, dir_read and file_stat for the menu |
| Time | micros, poll | -stats, and poll every millisecond |

`make.py` asks for `--api 20 --g2`. Nothing above needs more than version 18, but MODE 19 was 640 x 512 in version 7's firmware and is
720 x 400 from 8.00.00b1, whose services are version 20.

### What the Amiga app does to the hardware itself, and what is done here

| The Amiga app | Why it does | Here |
|---|---|---|
| Moves the LTDC to another page (LTDC_L1CFBAR) | three pages, no tearing | one page, drawn ahead of the beam (below) |
| Changes PLL3 and the LTDC's timing | 576p at 50 Hz | the same (`st_576p.c`); not with `-60`, MODE 8 at 60 Hz |
| Cuts the LTDC's layer to a window | a border of the right colour, fewer reads | cut to 720 x 576 of MODE 1's 800 x 600; the ST's border is drawn |
| Sets gaps between the DMA2D's transfers (DMA2D_AMTCR) | the LTDC ran dry and the monitor lost its sync | small batches, one waiting at a time. Proved in stage 2 |
| Makes its 8 MB write-allocate (the MPU) | the picture's rows were read back from the SDRAM | the rows are made in the AXI RAM, where cmm2_axi_load has it so already |

PAGE DISPLAY through basic_cmd cannot flip pages here: it writes the cache out, turns the MPU off and on, and waits for the frame.

## The display

| Mode | Memory in 16-bit | Where | |
|---|---|---|---|
| 720 x 576 at 50.00 Hz, over MODE 1 | 960,000 bytes | SDRAM | **colour**: the ST's 320 x 200 doubled, or 640 x 200 with lines doubled, with its border: 20 pixels each side, 41 lines above and 47 below |
| MODE 8, 640 x 480 at 60.03 Hz | 614,400 | SDRAM | **colour with `-60`**: the same, with 20 ST lines of border above and below |
| MODE 19, 720 x 400 at 70.11 Hz | 576,000 | SDRAM | **black and white**: 640 x 400 with 40 pixels each side. The ST's is 71.47 Hz: one frame in 52 is run and not shown |
| MODE 2, or MODE 8 in 8 bits | 512,000, 307,200 | AXI RAM | no: it takes the 68000's memory |

16-bit and not the first plan's 12-bit: esp32ste makes its lines in RGB565, and the two take the same memory.

**The picture is made after the frame, not during it.** esp32ste keeps each line's place in memory, its palette and the changes along it,
and draws a line when asked. So the picture is drawn from the monitor's blanking, and the next frame is run after it. A row has 63.5 us
before the beam passes its two lines, and only the lines whose keys changed are drawn. This shows a picture one frame later than drawing
as the 68000 goes, and in exchange the emulation's speed cannot tear it: only the drawing has to keep ahead of the beam. It does: the hardest
test's rows take 34 us each, and the beam 64.

**The budget is 20 ms** for the drawing and the running together, and 16.6 with `-60`. A frame whose turn comes late is run without being drawn, so that
the ST's time and its sound stay right; at most two in a row. The monitor is the master, and the sound's step is trimmed to it.

## Memory

| Where | What |
|---|---|
| AXI RAM, 524,288 bytes | 503,800 used: the 68000's handlers, a 16-bit index for each opcode (131,072) into a list of 1,968 handlers and cycles, the chips, and three small batches of rows. The program's own tables of 589,824 bytes stay in the 8 MB, and are read only at the start |
| ITCM, 24 KB | the 68000's loop, 3,624 bytes |
| The 8 MB | the program (984,428 bytes with the tables), the ST's memory up to 1 MB (more comes from MMBasic's), the ROM, and the two disks, whole. `make.py` asks for a heap of 6 MB: a .stx can be 1.9 MB, and two of those, with a 1 MB ST, only just fitted in 5 |

## The ROM

- **EmuTOS 1.4** (7 June 2025, GPL version 2) is a free TOS, and is in the programs zip with its licence and where its source is. The emulator
  then starts with nothing else to find, which the Amiga cannot do.
- **Atari's TOS is still copyright**, so it is the user's own, as a Kickstart is: `tos.img` beside the program, or a file named after RUN. For an ST that
  is 1.00, 1.02 or 1.04 (192 KB). Some games will need one. None may go in the zip. The one tried, and named in the guide, is 1.04 GB of 6 April 1989:
  196,608 bytes, CRC-32 A50D1D43, MD5 036c5ae4f885cbf62c9bed651c6c58a8.

## What to check it against

Hatari 2.6.1 is the reference, as it was for esp32ste, whose own notes (its CLAUDE.md, "Testing" and "Open items") say what was compared
and what still differs. SainT and Steem SSE are a second opinion for demos. Games and applications are Peter's own disks, and programs
whose authors let them be copied; the planetemu page's commercial games and TOS images show no permission, so none is downloaded.

## The stages

A board is used only when the CMM2 firmware session and Peter have agreed.

1. **The machine on the PC.** Done, 25 Dec 2026, but for an Atari TOS and Hatari (above).
2. **The speed, and the display.** Done on a G3, 25 Dec 2026 (above). A G2 has the same processor and memory map, and has not been tried.
3. **Disks and input.** Done, 25 Dec 2026 (above), with the disk menu, the reset and F12, which had been in stage 5.
4. **Sound.** Done, 25 Dec 2026 (above), but for a game's music.
5. **The program.** Done, 25 Dec 2026 (above). What the first games show to be missing is part of stage 6.
6. **Games.** Begun, 26 Dec 2026 (above): eleven free programs, three of Peter's disks (one with Copylock), and .img, .dim and drive C:. Next, more of Peter's disks, one at a
   time, with other protections among them, each fault found on the PC first and compared with Hatari.
7. **.ipf disks** by our `ipf.c`, if they are wanted: .stx covers many originals already.
8. **The PC3**, at 378 MHz.
9. **The release.** On GitHub's 8.00.00RC6 release since 26 Dec 2026: the chapter (`docs/apps/text/07da_atarist.md`) and the App User Guide with it, the README and
   the licences, and a new CMM2_Programs_8.00.00RC6.zip (sha256 59ec2bf3...; the one of 24 December kept as `..._as_of_20261224.zip`) with atarist.app, EmuTOS's
   etos192uk.img and the Amiga's F17 Challenge fix (d15b5c9), and the release page's text. Its atarist folder was run on the G3 as it comes, with no tos.img: the menu, EmuTOS's desktop and Ballpark. The announcement
   is `docs/Atari_ST_Forum_Post.md`. **Replaced the same afternoon** with the 50 Hz screen and the 2 and 4 MB (zip sha256 d27cd956...; the morning's kept as
   `..._as_of_20261226_morning.zip`), and `docs/Atari_ST_Forum_Addendum.md` to post after the announcement.
   **Corrected 27 Dec 2026**, after a user's report (G2v2 and G3): MMBasic's screen was slow and corrupted after F12, as the program ended without
   cmm2_axi_unload(). main() now stops the sound and the frame hook, whose code is in the AXI RAM, and gives that RAM back, however the program ends. Tried on the
   G3: F12 from a disk, from the menu, with -60 and -mono, and an error's end with the sound on. On the RC7 release's programs zip (sha256 593cd49b...).

## Risks

| Risk | What is known | What is done |
|---|---|---|
| Not fast enough | Its author measured the emulation at 36 to 52% of one core of a 360 MHz ESP32-P4 on the TOS desktop and up to 83% in a demo, with another core drawing. On a 240 MHz ESP32-S3, with its tables in slow memory, a high-resolution desktop ran at 50%. The CMM2 has one core at 480 MHz, for everything | measured on the G3: enough (stage 2) |
| The PC3 | the RP2350's memory is more like the S3's, so it is the harder of the two | the 68000's table and its busiest handlers in the SRAM, as the Amiga there |
| The monitor loses its sync without the DMA2D's gaps | It did for the Amiga (9 Nov 2026), whose copies came in batches of 63 KB | smaller batches, one at a time. If that fails, a service in the next firmware or Peter's leave to set that one register |
| A monitor will not take 576p at 50 Hz | The Amiga and BBC apps use it already; Peter's takes it | `-60` |
| Messages from the firmware drawn over the game | RC6's con_screen(0) stops only the program's own; fixed since, in 01a431a | on RC6, `OPTION CONSOLE SERIAL` before RUN |

## For Peter to decide

1. **50 Hz.** Decided, 26 Dec 2026: the default, with 60 Hz as an option (above).
2. **The games** to aim at first, and disks of their own to test with. Lemmings, Arkanoid, Bubble Bobble and Turrican were on both
   machines, so they can be compared with the Amiga app.

The licence is settled by the port: MIT, as everything in it is.
