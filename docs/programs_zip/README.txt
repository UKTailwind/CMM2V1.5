Loadable programs for the Colour Maximite 2, firmware 8.00.00RC8
================================================================

These programs are written in C and C++ and run with MMBasic's RUN command
(see Loadable Programs in the chapter Using MMBasic of the user manual).
Colour_Maximite_2_App_User_Guide.pdf, posted with the firmware, tells you how
to install, start, use and leave each of them.
Copy everything here to the root of the SD card, keeping the folders:

  A:/GETTING_STARTED.txt      five steps from this zip to a running program
  A:/roms.bas                 fetches the ROMs and game data that cannot be here
  A:/micropython.app          MicroPython
  A:/Doom/                    Doom, with the Freedoom game data
  A:/quest/                   ScummVM, with three free adventure games
  A:/pc386/                   pc386, a 386 PC that runs DOS and Windows 3.1
  A:/cc/                      the C compiler, which compiles MMBasic programs too
  A:/nes/                     a NES emulator, with two free games
  A:/gameboy/                 a Game Boy and Game Boy Color emulator: add your
                              own games
  A:/heretic/                 Heretic, with its shareware episode
  A:/hexen/                   Hexen: Beyond Heretic: add your own hexen.wad, or
                              roms.bas fetches its demo's
  A:/quake/                   Quake, with its shareware episode (Generation 2)
  A:/spectrum/                a ZX Spectrum emulator, 48K and 128K
  A:/cpc/                     an Amstrad CPC emulator, 464, 664 and 6128
  A:/c64/                     a Commodore 64 emulator, with its 1541 disk drive
  A:/atari800/                an Atari 8-bit emulator: 400/800, XL/XE and 5200
  A:/apple2/                  an Apple //e emulator, with two Disk II drives
  A:/amiga/                   an Amiga 500 emulator (Generation 2): add your own
                              Kickstart and disks (see below)
  A:/atarist/                 an Atari ST emulator (Generation 2 or 3), with the
                              free EmuTOS: add your own disks (see below)
  A:/trs80/                   a TRS-80 Model I, III, 4 and 4P emulator: roms.bas
                              fetches its ROMs and system disks
  A:/bbc/                     a BBC Micro Model B and Master 128 emulator
  A:/zx81/                    a Sinclair ZX81 and ZX80 emulator: roms.bas
                              fetches its ROMs
  A:/ace/                     a Jupiter Ace emulator, the home computer that
                              runs Forth
  A:/dragon/                  a Dragon 32 and Dragon 64 emulator: roms.bas
                              fetches its ROMs
  A:/msx/                     an MSX and MSX2 emulator, which runs cartridges
                              as it is: roms.bas fetches ROMs for MSX BASIC
  A:/atom/                    an Acorn Atom emulator: roms.bas fetches its ROMs
  A:/electron/                an Acorn Electron emulator: roms.bas fetches its
                              ROMs
  A:/vt100/                   a VT100 terminal, for a PicoMite or other computer
  A:/zeptoforth/              zeptoforth, a Forth with tasks and a screen editor
  A:/wordgrinder/             WordGrinder, a word processor, with spelling on a
                              Generation 2
  A:/scim/                    sc-im, a spreadsheet
  A:/sql/                     SQLite, the database engine of MMBasic's SQL
                              command, with a sample database
  A:/curl/                    curl, which fetches files and pages from the
                              internet and sends forms (with the WiFi)
  A:/browser/                 a web browser (Generation 2 or 3, with the WiFi)
  A:/radio/                   internet radio stations and podcasts (with the
                              WiFi)
  A:/orchestra/               The Maximite Orchestra, a band that plays your
                              songs (with a USB touch screen or a mouse)
  A:/tts/                     text to speech: the voices of PLAY TTS, and a
                              program that says what you type
  A:/ttf/                     TrueType fonts for LOAD FONT, TEXT, FONT and PRINT
  A:/printer/                 prints listings, text and pictures on a network
                              printer, and is what OPEN "LPT1:" uses (with the
                              WiFi)
  A:/zip/                     zip, unzip, gzip and tar, for .zip, .gz, .tar
                              and .tar.gz archives
  A:/cpm/                     CP/M 2.2, with CP/M's tools, Microsoft BASIC and
                              assemblers on its drive A
  A:/nn/                      neural networks: draw a digit, watch a network
                              learn, and four networks for the NN command
  A:/git/                     the module of MMBasic's GIT command, which keeps a
                              folder of the SD card in step with a repository
                              on GitHub (with the WiFi)
  A:/licences/                the licences of the programs and games

They need firmware 7.00.00RC0 or later, pc386 needs 7.00.00RC1 or later, and
cc, nes, spectrum and cpc need 7.00.00RC2 or later. heretic.app needs
7.00.00RC0 or later.
vt100 needs 7.00.00RC3 or later for USB serial devices.
c64 needs 7.00.00RC3 or later.
atari800 needs 7.00.00RC3 or later (RC4 for one pad's right stick).
apple2 needs 7.00.00RC3 or later, and amiga 7.00.00RC5 or later.
atarist needs 8.00.00b1 or later, and has been tried on 8.00.00RC6 and RC7.
trs80 needs 7.00.00RC3 or later.
bbc needs 7.00.00RC3 or later.
wordgrinder needs 7.00.00RC2 or later.
scim needs 7.00.00RC2 or later.
sql needs 7.00.00RC6 or later.
micropython needs 8.00.00b2 or later.
curl needs 8.00.00b2 or later, and the browser 8.00.00b7 or later.
hexen has been tried on 8.00.00b7.
zip, unzip, gzip and tar need 7.00.00RC2 or later.
cpm needs 7.00.00RC6 or later.
radio needs 8.00.00b7 or later.
orchestra needs 8.00.00RC2 or later.
nn needs 8.00.00RC3 or later (nn_digits.bas runs on 8.00.00RC2 as well).
ace, dragon, msx and electron have been tried on 8.00.00RC3 and RC4.
git needs 8.00.00RC4 or later.
tts needs 8.00.00RC7 or later for PLAY TTS.
ttf needs 8.00.00RC8 or later.
printer needs 8.00.00RC8 or later for OPEN "LPT1:".
zx81 has been tried on 8.00.00RC7.
gameboy needs 8.00.00RC7 or later.
All the others run on 8.00.00RC5 and later. New since 8.00.00RC7's zip: printer,
which prints on a network printer, ttf, the TrueType fonts, zx81, a Sinclair
ZX81 and ZX80 emulator, and gameboy, a Game Boy and Game Boy Color emulator. If
you have gameboy from Game_Boy_Emulator.zip, it is the same program. No other
program has changed since that zip was last replaced, on 27 December 2026. If
yours is older than that, atarist/atarist.app and quest/scummvm.app are new to
you as well: the first left MMBasic's screen slow and corrupted when you went
back to it with F12, and the second scrambled Full Throttle's pictures after a
video.
The WiFi, which curl, the browser, the radio, printer and git need, is the WiFi
module or, from 8.00.00RC5, a USB Wi-Fi adapter on a board without the
module (see the User Manual).
A Generation 3 runs them as a Generation 2 does, with the picture and the
sound through HDMI.


MicroPython (Generation 1 and 2)
--------------------------------
  RUN "A:/micropython.app"

The MicroPython of the Pico Computer 3: its hdmi display, keyboard, mouse,
audio and image modules, SQLite, ulab and the machine module on the rear
I/O pins (by the PicoMite's GP numbers: GP40 to GP46 and ADC(n) as on a
PC3, Pin("LED") the SD card's light). The SD card is at / and the USB
drive at /usb. Ctrl-C interrupts a Python program; machine.reset() returns
to MMBasic.

New in 8.00.00b2: the clock and its daily alarm, machine.RTC and
machine.WDT, asyncio, @micropython.native and viper, and, with the WiFi
module and OPTION WIFI, sockets, requests (HTTPS too), MQTT, ntptime and
mip. Every example program of the book "Programming the Pico Computer 3"
runs here; its Appendix K is about the Colour Maximite 2. The book is in
github.com/UKTailwind/micropython, branch pico-computer-3
(ports/rp2/boards/PICO_COMPUTER_3/book).

New in 8.00.00b7: SQLite (usqlite) uses its memory better, so a large
ORDER BY, GROUP BY or CREATE INDEX no longer runs out of memory; Ctrl-C
stops a long statement with KeyboardInterrupt; ANALYZE is an error, where
it seemed to work and did nothing.


Doom (Generation 1 and 2)
-------------------------
  CHDIR "A:/Doom"
  RUN "doom.app"

The original game through doomgeneric, playing Freedoom Phase 1, a free
replacement for Doom's game data. The music is played on the firmware's
FM synthesiser. Keys: the arrows move, Ctrl fires, Space opens, Shift runs,
Alt with the arrows (or , and .) strafes, Esc for the menu. Ctrl-C quits.
Run it from its folder (CHDIR first), so that its settings and saved games
are kept there. With a WAD of your own, copy it here as doom.wad or doom1.wad
and remove freedoom1.wad, or give it on RUN's line: RUN "doom.app", -iwad x.wad


ScummVM (Generation 1 and 2)
----------------------------
  CHDIR "A:/quest"
  RUN "scummvm.app"

The interpreter for classic adventure games, from FRANK Quest (rh1tech's
port of ScummVM to the RP2350), with the AGI, SCI, SCUMM v1-v7, Gobliiins
and Kyrandia engines. It lists the games it finds in folders of A:/quest:
choose one with the arrow keys and Enter. In a game Ctrl+Alt+Del returns to
the list and Ctrl-C quits. On a Generation 1 the screen changes to MODE 7
as it starts: ScummVM borrows the display memory too. A game can also be
started at once by its folder's name, from the prompt or a BASIC program:

  CHDIR "A:/quest" : RUN "scummvm.app", dott

Saved games are kept in A:/quest/saves. In the LucasArts games F5 opens a menu
of nine slots: Up, Down or 1 to 9 choose one, S saves, R restores and Esc goes
back. Alt-1 to 9 save and Ctrl-1 to 9 restore at once, in the same slots. You
cannot save during a cutscene. The Sierra games use their own screens: F5
saves and F7 restores. Gobliiins and Kyrandia save from their own menus.

Replaced on 17 December 2026: Full Throttle no longer runs out of memory,
which stopped it or the computer. Its long tunes are played from the card, and
there is more memory for the games.

Three free games are included:

  quest/freddy    Freddy Pharkas, Frontier Pharmacist: the interactive demo
                  (Sierra, 1993: "Distribute it freely", its READ.ME)
  quest/agi       DG: The Adventure Game (Robin Gravel, 2001; public domain)
  quest/dgc64     Another DG Game: I Want My C64 Back (Robin Gravel, 2002;
                  public domain)

Games you own go in folders of A:/quest. The folder's name tells ScummVM
which game it is, so it must be one of these (in any case); a folder of
any other name is not listed. Copy the game's data files only (not its
.EXE and .DRV files).

  LucasArts (SCUMM)
    mi1           The Secret of Monkey Island, VGA floppy (needs 000.LFL)
    mi1ega        The Secret of Monkey Island, EGA floppy (needs 000.LFL)
    monkey, mi1cd The Secret of Monkey Island, CD (needs monkey.000)
    monkey2, mi2  Monkey Island 2: LeChuck's Revenge (needs monkey2.000)
    loom          Loom, VGA (needs 000.LFL)
    indy4, atlantis
                  Indiana Jones and the Fate of Atlantis (needs atlantis.000)
    dott, tentacle
                  Day of the Tentacle (needs tentacle.000)
    samnmax, sam  Sam & Max Hit the Road
    ft, fulltp    Full Throttle (needs ft.la0)
  Sierra (SCI)
    kq1 kq4 kq5 kq6               King's Quest I, IV, V, VI
    sq1 sq3 sq4 sq5               Space Quest I, III, IV, V
    lsl1 lsl2 lsl3 lsl5 lsl6      Leisure Suit Larry 1, 2, 3, 5, 6
    pq1 pq2 pq3                   Police Quest I, II, III
    qfg1 qfg1vga qfg2 qfg3        Quest for Glory I (EGA, VGA), II, III
    laurabow laurabow2            Laura Bow 1 and 2
    ecoquest ecoquest2            EcoQuest 1 and 2
    iceman longbow camelot freddy jones pepper slater castlebrain
    islandbrain mothergoose       (Codename: ICEMAN, Conquests of the
                  Longbow and of Camelot, Freddy Pharkas, Jones in the Fast
                  Lane, Pepper's Adventures in Time, Slater & Charlie, Castle
                  and Island of Dr. Brain, Mixed-Up Mother Goose)
  Westwood (Kyrandia)
    kyra1, kyrandia     The Legend of Kyrandia
    kyra2, handoffate   The Legend of Kyrandia 2: The Hand of Fate
                  (both need KYRA.DAT, in A:/quest here: copy it into the folder)
  Coktel Vision (Gobliiins)
    gob1 gob2 gob3      Gobliiins, Gobliins 2, Goblins 3
  Sierra AGI
    agi           one AGI game (version 2) of any kind, such as a fan game

Other games, and demos other than Gobliiins' and Kyrandia's, are not
supported. Nor are LucasArts' last two: The Dig (SCUMM v7, not built into
FRANK Quest) and The Curse of Monkey Island (SCUMM v8, at 640 x 480).


pc386, a 386 PC (Generation 1 and 2)
------------------------------------
  CHDIR "A:/pc386"
  RUN "pc386.app"

tiny386, Chunhui He's 386 PC emulator, with a VGA card (shown at 640 x 480
in 256 colours), a Sound Blaster 16, an Adlib and the PC speaker, and the
Colour Maximite 2's keyboard and mouse as the PC's. As it is, it starts
FreeDOS 1.3 from a 32 MB hard disk image (pc386.ini and freedos.img).
msdos.ini installs MS-DOS 6.2 from images of your own Setup disks, and
msdosc.ini then starts it, with Windows 3.1's disks to hand. RUN "pc386.app",
msdos.ini starts the PC that a file describes. Ctrl+Alt+End leaves;
Ctrl+Alt+Page Down and Page Up change the disk in drive A:. A line com1 = 9600
in a file's [pc386] section joins the PC's COM1 to the Colour Maximite 2's
COM1 (GP0 and GP1), and cdb = name.iso gives it a CD image. On a Generation 2
it also runs Windows 95, slowly, installed from its CD. Its manual,
Colour_Maximite_2_386_PC_Emulator.pdf, is posted with the firmware. It needs
firmware 7.00.00RC1 or later. On an original Colour Maximite 2 whose
processor is of revision Y, OPTION OVERCLOCK ON makes it as fast as on a
Generation 2.


The C compiler (Generation 1 and 2)
-----------------------------------
  CC "hello.c"
  RUN "hello.bc"

  CC "game.bas"
  RUN "game.b.bc"

The cc folder has to be at A:/cc. CC compiles a program written in C, and also
an MMBasic program, which it translates to C first: a program that spends its
time calculating then runs about twice as fast as with OPTION COMPILE ON. The
.bas file is not changed, and RUN "game.bas" still runs it with the
interpreter. RUN "hello.c" compiles a C program if it needs it and runs it. A
compiled program needs nothing from A:/cc to run. Read what CC reports: a
line it cannot translate is left out. Its manual,
Colour_Maximite_2_C_Compiler.pdf, is posted with the firmware. It needs
firmware 7.00.00RC2 or later. A very large program (4,300 lines) needs a
Generation 2 to compile.

New in 8.00.00RC1: the translator is brought up to the Pico Computer 3's
again: DIM a$(n) LENGTH m = (...) with its values; a program of more
than 1,024 names compiles; and MM.VER and MM.INFO(VERSION) give the
firmware's version. The headers in include/ go with it: copy the whole
cc folder. The runtime its programs use is in the firmware, so use it
with 8.00.00RC1.

Replaced on 8 December 2026: CC translates an MMBasic program on a
Generation 1 with Bluetooth on (OPTION RADIO BOTH or BLUETOOTH), where it
stopped with "mmbc: out of memory". Only cc.app has changed: the headers
in include/ are the same.


NES emulator (Generation 1 and 2)
---------------------------------
  CHDIR "A:/nes"
  RUN "nes.app"

frank-nes, Mikhail Matveev's NES emulator, on the QuickNES core by Shay Green.
It runs at full speed on both generations, in MODE 7,8. Its cartridges are the
.nes files in A:/nes, and it comes with two free games, Nova the Squirrel and
Thwaite. It uses USB gamepads and the USB keyboard, and needs firmware
7.00.00RC2 or later.

  Pad             Keyboard          NES
  d-pad or stick  arrows or WASD    d-pad
  Circle, Triangle  X               A
  Cross, Square   Z                 B
  Start           Enter             Start
  Select          Space             Select

  Start + Select together, or F12: the menu
  F11: back to the cartridges
  Ctrl+Alt+End (or Ctrl-C): back to MMBasic

A DualShock 3 sends nothing until its PS button has been pressed. A generic
pad is usually a low speed device, and has to go straight into the Colour
Maximite 2, not through a hub. If such a pad gives no response after a
restart, unplug it and plug it in again. The welcome screen moves on by
itself after 10 seconds, whether or not a button has worked.


Game Boy and Game Boy Color (Generation 1, 2 and 3)
---------------------------------------------------
  CHDIR "A:/gameboy"
  RUN "gameboy.app"

pico-gameboy, DnCraptor's emulator, at the Game Boy's own speed and with its
sound. No game comes with it, and it needs no boot ROM: copy your own to
A:/gameboy, as .gb, .gbc or .sgb files, or .zip files with one of those in each.
Homebrew Hub, hh.gbdev.io, has hundreds of newer ones, free to download. It
lists them: choose one with the arrows and Enter.

  Keyboard          Pad                 Game Boy
  arrows or WASD    d-pad or stick      direction pad
  Z or O            Circle, Triangle    A
  X or P            Cross, Square       B
  Enter             Start               START
  Backspace         Select              SELECT

  Esc, or Start + Select together: the menu, with the saved states, the colours,
  the size of the picture, the volume and Game Genie codes
  Tab, held: fast forward
  F5: the size of the picture. F6: new random colours for a Game Boy game
  F10: another game
  F12, or Ctrl+Alt+End: back to MMBasic (Ctrl-C does not end it)

A game is saved in a .sav file beside it, as its cartridge's battery kept it, two
seconds after it last changed and when you leave it. So leave with F12 before you
switch off. It runs at full speed on all three generations.


Heretic (Generation 1 and 2)
----------------------------
  CHDIR "A:/heretic"
  RUN "heretic.app"

Raven Software's game, through frank-heretic by Mikhail Matveev. Keys: the
arrows move, Ctrl fires, Space opens, Shift runs, Alt strafes with the arrows,
and , and . strafe. [ and ] choose an artifact and Enter uses it. Ctrl-C leaves.

The folder has the whole of Heretic's shareware version 1.2, the first episode,
unchanged: HERETIC1.WAD is what the game plays, and the DOS programs beside it
are not used here. LICENSE.DOC says how it may be passed on: free of charge,
and compressed if it is sent electronically. If you have the full game, put
its heretic.wad in the folder, and it is used in place of the shareware.

New in 8.00.00b7: the saved games are kept in heretic/saves, a folder the
game now makes itself (before, saving failed), and its settings,
heretic.cfg, beside heretic.app, not in the card's root folder.


Hexen (Generation 1 and 2)
--------------------------
  CHDIR "A:/hexen"
  RUN "hexen.app"

Raven Software's Hexen: Beyond Heretic, through rh1tech's frank-idtech1
(Chocolate Doom's Hexen). Hexen is still sold, so its game data is not in
this zip: copy your own hexen.wad, from the CD or the GOG or Steam
release, into A:/hexen beside hexen.app. The 4-level demo version of
hexen.wad works too. For the add-on Deathkings of the Dark Citadel, put
hexdd.wad there as well and start it with RUN "hexen.app", -file hexdd.wad.
Keys as Heretic's, with / to jump and Backspace to use one of each
artifact. Ctrl-C leaves. It takes about 9 seconds to load, then runs at
the game's 35 frames a second, a little less while its music plays. Its
settings and saved games are kept in an idtech1 folder in the folder it
is started from; Hexen saves each hub's levels there as you travel
between them, so leave room on the card. On a Generation 1 only the
demo's levels have been tried, not a full hexen.wad.


ZX Spectrum emulator (Generation 1 and 2)
-----------------------------------------
  CHDIR "A:/spectrum"
  RUN "spectrum.app"

pico-spec, DnCraptor's port of the ESPectrum emulator by Victor Iborra and
David Crespo. It runs at the Spectrum's 50 frames a second on both generations,
in MODE 7,8, and starts as a 48K Spectrum. The F1 menu chooses another machine.
The 48K and 128K have been tried here; the others in its menu are as pico-spec
has them. The ROMs are built into the program, so it needs nothing else on the
card to start.

Put tapes and snapshots in A:/spectrum and open them with F5, which starts a
tape by itself, or type LOAD "" with the tape chosen. The program calls the
folder it was started in SD:/, and keeps its settings there.

  F1              the menu
  F3, F4          load and save a snapshot, in numbered slots
  F5              open a file
  F6              start or stop the tape
  F9, F10         volume down and up
  F11             reset the Spectrum
  F12             restart the emulator: it asks first, with No chosen
  Shift           Caps Shift
  Ctrl            Symbol Shift
  Ctrl+Alt+End    back to MMBasic

Ctrl-C is a Spectrum key here, so it does not end the program. USB gamepads
step its menus and are its joysticks, Kempston unless the menu says otherwise.
It needs firmware 7.00.00RC2 or later.


Amstrad CPC emulator (Generation 1 and 2)
-----------------------------------------
  CHDIR "A:/cpc"
  RUN "cpc.app"

frank-cpc, rh1tech's port of the Caprice32 emulator. It runs at the CPC's 50
frames a second on both generations, in MODE 8,8, and starts as a CPC 6128:
press a key to clear its welcome screen. F12 chooses the 464, 664 or 6128, and
64K, 128K or 576K of memory. Its ROMs are in its rom folder.

Put disks (.dsk), tapes (.cdt, .cas) and cartridges (.cpr) in A:/cpc/disk and
open them with F11. The program calls the folder it was started in /cpc, and
keeps its settings there in cpc.ini.

  F11             disks, tapes and cartridges
  F12             the settings
  Ctrl+Alt+Del    reset the CPC
  Ctrl+Alt+End    back to MMBasic
  Backspace       DEL
  Delete          CLR
  Ctrl            CONTROL
  Alt             COPY
  Caps Lock       CAPS LOCK
  Keypad Enter    the small ENTER

The other keys give what is printed on them, by OPTION USBKEYBOARD, so the
symbols are where your keyboard has them. Ctrl-C is a CPC key here, so it does
not end the program. USB gamepads are its joystick. For a tape on the 664 or
6128, type |TAPE first. A SAVE to a disk is lost when the disk is ejected or
the program ends: use a snapshot, in the F12 menu. Leave Fast Tape set to Off.
It needs firmware 7.00.00RC2 or later.


Commodore 64 emulator (Generation 1 and 2)
------------------------------------------
  CHDIR "A:/c64"
  RUN "c64.app"

frank-c64, rh1tech's port of Christian Bauer's Frodo emulator: a PAL C64 with
a 1541 disk drive, at the C64's 50 frames a second in MODE 7,8. The C64's ROMs
are built into the program, so it needs nothing else on the card to start.

Put programs (.prg), disk images (.d64, .g64, .d81) and cartridges (.crt) in
A:/c64 and open them with F10. Load (Run) runs a program, or loads the first
program on a disk; Mount (Insert) puts a disk in drive 8, for LOAD"$",8 and
LOAD"NAME",8. The program calls the folder it was started in /c64.

  F1 to F8        the C64's function keys
  F9              swap the joystick ports
  F10             programs, disks and cartridges
  F11             RESTORE
  Ctrl+Alt+Del    reset the C64
  Ctrl+Alt+End    back to MMBasic
  Esc             RUN/STOP
  Left Ctrl, Tab  CTRL
  Left Alt        the Commodore key
  Home            CLR/HOME
  Insert          INST
  Backspace       DEL

The other keys give what is printed on them, by OPTION USBKEYBOARD, so the
symbols are where your keyboard has them. Ctrl-C is a C64 key here, so it does
not end the program. The first USB gamepad is joystick port 2 and the second
port 1, and any of the four face buttons fires. A USB mouse is a 1351 mouse in
port 1. Tapes are listed but cannot be loaded, and saving to a disk image and
cartridges have not been tried yet. It needs firmware 7.00.00RC3 or later.


Atari 8-bit emulator (Generation 1 and 2)
-----------------------------------------
  CHDIR "A:/atari800"
  RUN "atari800.app"

atari800 7.2.1, the Atari800 development team's emulator: the Atari 400 and
800, the XL and XE computers and the 5200 console, at the Atari's own speed in
MODE 7,8. It starts as an 800XL with 64K. F1 is its menu, where programs
(.xex), disks (.atr), cartridges (.car, .rom) and tapes (.cas) are loaded and
the machine is chosen; Alt with R, D, C or T goes straight to those pages.

AltirraOS and Altirra BASIC, Avery Lee's free replacements for Atari's ROMs,
are built in, so it needs nothing else. Atari's own ROMs are not included:
copies are in the data folder of https://github.com/DnCraptor/atari800, which
you use at your own risk. Put them in A:/atari800 before the first start, and
atari800 finds them by their contents, whatever their names.

BASIC is off at first, as most programs need it off: Alt+B turns it on or off
and starts the Atari again. The settings are kept in atari800.cfg.

  F1              the menu
  F2, F3, F4      OPTION, SELECT, START
  F5              RESET (Shift+F5: switch off and on)
  F6              HELP
  F7, Pause       BREAK
  F9              back to MMBasic (Ctrl+Alt+End too)
  F12             turbo
  Alt+B           BASIC on or off
  Alt+J           the joysticks and the mouse

The other keys give what is printed on them, by OPTION USBKEYBOARD. Ctrl-C is
an Atari key here. USB gamepads are joysticks 1 and 2; with one pad its right
stick is joystick 2, for twin-stick games (firmware 7.00.00RC4 or later). The
mouse can be paddles, an ST or Amiga mouse, a trak-ball, a light pen or a Koala
pad (Alt+J). It needs firmware 7.00.00RC3 or later.


Apple //e emulator (Generation 1 and 2)
---------------------------------------
  CHDIR "A:/apple2"
  RUN "apple2.app"

frank-apple, rh1tech's port of Michel Pollet's MII emulator: an enhanced Apple
//e with 128K, an 80-column card, two Disk II drives and two hard disks, at
the Apple's 60 frames a second in MODE 8, its screen at full resolution. The
Apple's ROMs are built into the program, so it needs nothing else on the card
to start. Put disk images in A:/apple2. Its chapter of
Colour_Maximite_2_App_User_Guide.pdf has the keys and the disk menu. It needs
firmware 7.00.00RC3 or later.


VT100 terminal (Generation 1 and 2)
-----------------------------------
  CHDIR "A:/vt100"
  RUN "vt100.app", COM4 115200

Makes the Colour Maximite 2 the screen and keyboard of a PicoMite or other
computer, on COM1, COM2 or a USB serial device (COM4 to COM7), with libvterm and
the Spleen fonts. Plug a PicoMite in, directly or through a hub, and its prompt,
EDIT and FM work in colour, with the mouse. Shift-F12 or Pause opens the setup
menu, which has Save settings, XMODEM and Quit. Ctrl-C goes to the computer at
the other end. If the device restarts or is unplugged the status line says so,
and the terminal carries on when it comes back. It needs firmware 7.00.00RC3 or
later for USB serial devices.

New in 8.00.00b7: no character left on the row above after a scroll
(issue #12), and a double-width line's right half drawn as it should be
(issue #13).


zeptoforth (Generation 1 and 2)
-------------------------------
  CHDIR "A:/zeptoforth"
  RUN "zeptoforth.app"           on a Generation 2
  RUN "zeptoforth_g1.app"        on a Generation 1

Travis Bemann's Forth, with preemptive tasks, double precision, the editor
zeptoed, and words for the screen, sound, files and I/O pins. Type bye to go
back to MMBasic. Ctrl-C stops a word that is running and restarts Forth.

zeptoforth 1.17.2.1. WORDS.md lists the Colour Maximite 2's words, and
bezier.fs draws Bezier curves. zeptoforth.app needs firmware 7.00.00RC3 or
later, zeptoforth_g1.app version 8. zeptoforth.img and zeptoforth_g1.img are
the saved Forth systems: keep each with its program (one you saved with an
earlier zeptoforth does not load into this one). zeptoforth is under the MIT
licence, and its console has libvterm (MIT) and the Spleen fonts (BSD
2-Clause).


Quake (Generation 2)
--------------------
  CHDIR "A:/quake"
  RUN "quake.app"

id Software's Quake, with the whole of its shareware version 1.06, unchanged:
ID1/PAK0.PAK is what it plays, and the DOS and Windows programs beside it are
not used here. Keep SLICNSE.TXT with it: the shareware may be passed on free of
charge, as a whole, and compressed if it is sent electronically.

The arrows move and turn, Ctrl fires, Space jumps, Shift runs, Esc is the menu
and the key to the left of 1 is the console. F10 then Y, or Ctrl-C, leaves it.
Its chapter of Colour_Maximite_2_App_User_Guide.pdf has the rest.


Amiga 500 emulator (Generation 2)
---------------------------------
  CHDIR "A:/amiga"
  RUN "amiga.app"

pico-amiga, drewpo28's emulator for the RP2350, with Karl Stenerud's Musashi
68000: an Amiga 500 with 1MB and its original chipset. It is a PAL Amiga at
its own 50 frames a second in 720 x 576, with its sound. -ntsc gives an NTSC
Amiga in 640 x 480 at 60Hz, -pal60 the PAL Amiga at 60Hz for a monitor that
takes no 50Hz, and -nosound no sound.

No Amiga software comes with it: it needs a Kickstart ROM and disk images
(.adf) of your own. If you have no Amiga to take them from, Cloanto's Amiga
Forever (www.amigaforever.com) is the legal way to get them, and costs little.
Its Value Edition has Kickstart 1.3, the Workbench 1.3 disk and over 50 games
and demos. From its Amiga Files folder (C:\Users\Public\Documents\Amiga Files)
copy Shared\rom\amiga-os-130.rom to A:/amiga, keeping its name, as the
emulator looks for it, and Shared\adf\amiga-os-134-workbench.adf (as
workbench.adf, say). Its games and demos are the .rp9 files in Titles: each is
a zip file holding the title's .adf disk images. Only those made for the
Amiga 500 run.

With no disk named after RUN's comma it starts with its disk menu: choose a
disk with the arrow keys and Enter, and Boot it. RUN "amiga.app", game.adf
starts that disk at once.

Original disks as .ipf files (the Software Preservation Society's format, which
holds a disk's own format and copy protection) are used just as .adf files, by
name or from the menu. Unzip them first. They are always write-protected, so a
game cannot save to them. -slowdisk reads them at a real drive's speed, for a
game that does not load otherwise.

  F11             the disk menu, at any time: boot another disk, put one in
                  DF0 when a game asks for its next disk, or in DF1; make a
                  blank disk
  F12             back to MMBasic (Ctrl+Alt+End too)
  Ctrl+Alt+Del    a reset
  Windows keys    the Amiga keys
  Insert          HELP

The mouse is the Amiga's, and the first USB gamepad the joystick in port 2.
What the Amiga writes to a disk goes into its .adf file on the card, as onto
a real disk, so saved games and your own work last; a read-only file, or
-wp, is a write-protected disk. The menu makes blank disks and puts a disk in
DF1, the second drive. Its chapter of Colour_Maximite_2_App_User_Guide.pdf
has the rest. It needs firmware 7.00.00RC5 or later.


Atari ST emulator (Generation 2 and 3)
--------------------------------------
  CHDIR "A:/atarist"
  RUN "atarist.app"

esp32ste, Robert Lucencic's emulator, with Karl Stenerud's Musashi 68000: an
Atari ST with 1MB at its own speed, with the YM2149's sound, two disk drives,
the mouse and two joysticks. The colour monitor is shown in 720 x 576 at 50Hz,
as most games want. -60 shows it in 640 x 480 at 60Hz, for a monitor that does
not take 50Hz, -mono gives the black and white one, and -ram 2048 or 4096 an ST
with 2MB or 4MB.

EmuTOS 1.4, a free operating system for the ST, is in the folder as
etos192uk.img, so it starts as it is and some games run with it. Atari's own is
better for games, as some disks start by themselves only with that. The one to
use is TOS 1.04 of 1989, the British (GB) version, a file of exactly 196,608
bytes with the CRC-32 A50D1D43, put in A:/atarist as tos.img. It is still
copyright and is not included. A copy is at
https://www.planetemu.net/en/roms/atari-st-operating-systems-img, named
"TOS v1.04 (1989)(Atari)(Mega ST)(GB)[Rainbow TOS]", to download and use at your
own risk.

No ST software comes with it. Andrew Oakley's games are free at
https://aoakley.com/atarist, and newer ones are listed at
https://itch.io/c/3472250/atari-st-games. Large collections are at
https://www.planetemu.net/en/machine/atari-st: the commercial games there are
still copyright, to download and use at your own risk. Unzip the disks first.
It reads .st, .msa, .stx (originals with their copy protection), .dim and .img
disks, but not .ipf.

With no disk named after RUN's comma it starts with its disk menu: choose a
disk with the arrow keys and Enter, and start the ST with it.
RUN "atarist.app", game.st starts that disk at once. -c folder makes a folder
of the card the ST's hard disk, drive C:.

  F11             the disk menu, at any time: start another disk, put one in
                  A: when a game asks for its next disk, or in B:; make a
                  blank disk; make a folder drive C:
  F12             back to MMBasic (Ctrl+Alt+End too)
  Ctrl+Alt+Del    the ST started again
  Page Up         HELP (Page Down is UNDO)
  Ctrl-P          a picture of the screen, saved as atarist1.bmp and on

The first USB gamepad is the joystick in port 1, where games look. What the ST
writes to a disk goes into its file on the card. Its chapter of
Colour_Maximite_2_App_User_Guide.pdf has the rest. It has been tried on a
Generation 3, and needs firmware 8.00.00b1 or later.


TRS-80 emulator (Generation 1 and 2)
------------------------------------
  CHDIR "A:/trs80"
  RUN "trs80.app"

sdltrs, Mark Grebe's and Jens Guenther's emulator, from Tim Mann's xtrs: the
TRS-80 Model I, III, 4 and 4P, with floppy and hard disks, cassettes, sound,
a joystick, a mouse and a serial port. The Model 4's 80 x 24 screen fills
MODE 8.

No Tandy ROM comes with it. The Model 4P needs none: a free boot ROM is built
in, which starts a Model 4 system disk such as LS-DOS 6.3.1. LS-DOS 6.3.1 and
LDOS 5.3.1 may be copied freely, and are at www.tim-mann.org/trs80.html: put
ld4-631.dsk in A:/trs80 and

  RUN "trs80.app", -model 4p -disk0 ld4-631.dsk

The Model I needs its Level II ROM as level2.rom in the folder, and the
Models III and 4 the Model III ROM as model3.rom. Copies are in the
repository github.com/asig/xtrs-roms, to download and use at your own risk:
level2rom.hex and romimage.m3, renamed level2.rom and model3.rom.

With nothing after the name it is the Model I if level2.rom is there, else
the Model III, else the 4P; and with no disk in the first drive a Model I,
III or 4 goes to its ROM BASIC.

  F7              sdltrs's menu: disks, cassettes, settings
  F8              back to MMBasic, after asking (Ctrl+Alt+End at once)
  F10             reset (Shift+F10 as from switching on)
  Esc             BREAK
  Home            CLEAR

The ROM's MEMORY SIZE? and a DOS's date and time are answered for you (-ask
leaves them; -himem 32000 gives BASIC the memory up to there only). What the
TRS-80 writes to a disk goes into its file on the card. The first USB gamepad
is its joystick. Its chapter of Colour_Maximite_2_App_User_Guide.pdf has the
rest. It needs firmware 7.00.00RC3 or later (tried with 7.00.00RC5).


BBC Micro emulator (Generation 1 and 2)
---------------------------------------
  CHDIR "A:/bbc"
  RUN "bbc.app"

frank-micro, rh1tech's port of Tom Walker's B-em by way of Graham
Sanderson's B-em for the Pico: the BBC Micro Model B and the BBC Master 128,
at the BBC's own 50 frames a second in 720 x 576 on both generations. The
BBC's ROMs are built in. It starts as a Master 128; F12 changes the model.

Put disc images (.ssd, .dsd, .adf, .adl) in A:/bbc/disk and open them with
F11, or name one after the program: RUN "bbc.app", disk/elite.ssd puts it in
drive 0 and starts it. What the BBC writes goes into the image on the card;
-ro keeps the discs as they are. Sideways ROM images (.rom or .bin) in
A:/bbc/roms go into its sideways RAM as it starts, on either model; *SRLOAD
loads one from a disc (then Ctrl+Pause, CTRL-BREAK, for the BBC to find it).

  F1 to F10       f0 to f9
  Pause           BREAK (Shift+Pause SHIFT-BREAK, Ctrl+Pause CTRL-BREAK)
  End             COPY
  F11             the discs
  F12             the settings
  Ctrl+Alt+End    back to MMBasic

The other keys give what is printed on them. The first USB gamepad presses
Z, X, : and / for its d-pad, and RETURN and SPACE for its buttons. Its
chapter of Colour_Maximite_2_App_User_Guide.pdf has the rest. It needs
firmware 7.00.00RC3 or later.


Jupiter Ace emulator (Generation 1 and 2)
-----------------------------------------
  CHDIR "A:/ace"
  RUN "ace.app"

pico-jupiter-ace, Blair Leduc's emulator of Jupiter Cantab's home computer of
1982, which runs Forth, not BASIC, at its own 50 frames a second. The Ace's
ROM is built in. The Ace starts with a blank screen and its cursor at the
bottom: type 2 2 + . and Enter, and it prints 4  OK. VLIST lists its words.

  Alt+M           the emulator's menu: tapes, snapshots, settings
  Esc             BREAK
  Ctrl+Alt+End    back to MMBasic

Tapes (.tap) go in A:/ace/tapes and snapshots (.ace) in A:/ace/snaps. The
Ace's programs, books and its manual are at www.jupiter-ace.co.uk. Its chapter
of Colour_Maximite_2_App_User_Guide.pdf has the rest.


Dragon 32 and 64 emulator (Generation 1 and 2)
----------------------------------------------
  CHDIR "A:/dragon"
  RUN "dragon.app"

XRoar, Ciaran Anscomb's emulator of the Dragon 32 and Dragon 64, with tapes,
DragonDOS disks and cartridges, at the Dragon's own speed. It starts as a
Dragon 64.

No Dragon ROM comes with it. It needs d64rom1.rom and d64rom2.rom for a
Dragon 64, or d32.rom for a Dragon 32, in A:/dragon, and ddos10.rom for
disks. Its chapter of Colour_Maximite_2_App_User_Guide.pdf says where they can
be found. Name a tape, a disk or a cartridge to run it as it starts:

  RUN "dragon.app", game.cas
  RUN "dragon.app", -machine dragon32 game.cas

  F1 or Alt+M     the menu: tapes, disks, the machine, settings
  Esc             BREAK
  Ctrl+Alt+End    back to MMBasic

blank.vdk is an empty disk: copy it, put the copy in a drive with the menu,
and format it with DSKINIT 1.


MSX and MSX2 emulator (Generation 1 and 2)
------------------------------------------
  CHDIR "A:/msx"
  RUN "msx.app", game.rom

esp32msx, Robert Lucencic's emulator of the MSX and the MSX2, with the PSG
and SCC sound, cartridges of every common kind, two disk drives and a hard
disk, at the MSX's own speed. A free BIOS, C-BIOS, is built in, so cartridge
games (.rom) run with nothing else. Free ones are at www.msxdev.org.

C-BIOS has no MSX BASIC: with no cartridge it can only say that there is none.
For MSX BASIC, and for nearly all disks (.dsk), it needs an MSX's own ROMs in
A:/msx: msx.rom, or msx2.rom and msx2ext.rom, and disk.rom. roms.bas fetches
them, and it then starts in MSX BASIC.

  F12             the menu: cartridge, disks, machine, 50 or 60 Hz, reset
  F11             the arrow keys as joystick 1, and back
  End             STOP (with Ctrl, CTRL+STOP)
  Page Up         SELECT
  Left Alt        GRAPH (the right Alt is CODE)
  Ctrl+Alt+End    back to MMBasic

The first two USB gamepads are its joysticks. Its chapter of
Colour_Maximite_2_App_User_Guide.pdf has the rest, with where the ROMs can be
found, and C-BIOS for European, Japanese and Brazilian machines. An MSX's own
BIOS has not been tried.


Acorn Atom emulator (Generation 1 and 2)
----------------------------------------
  CHDIR "A:/atom"
  RUN "atom.app", game.uef

Atomulator, Tom Walker's and David Banks's emulator of the Acorn Atom of 1980,
Acorn's first home computer, at its own speed, with its sound, its BASIC and
assembler, tapes (.uef, .csw), AtomDOS disc images (.ssd, .dsd, .dsk), and
AtoMMC, the board that gives an Atom an SD card: here the folder A:/atom/mmc.

No Acorn ROM comes with it. It needs ramrom.rom, and dosrom.rom for discs, in
A:/atom/roms. Both are in github.com/hoglet67/Atomulator/raw/master/roms/
to download and use at your own risk.

  F12, or Alt+M   the menu: tapes, discs, the machine, the keys, BREAK
  F11, or Pause   BREAK
  Alt, or Tab     REPT, which many games fire with
  End             COPY. Caps Lock is LOCK
  Ctrl+Alt+End    back to MMBasic

LOAD "NAME" then RUN starts a BASIC program, and *NAME a machine code one. Try
LOAD "ASMDEMO", a small example of the assembler. The Atom Software Archive,
github.com/hoglet67/AtomSoftwareArchive/releases, unzipped into A:/atom/mmc,
has over a thousand titles: type *MENU.

It has been run on a Generation 1, with 70% of its time to spare. Its chapter
of Colour_Maximite_2_App_User_Guide.pdf has the rest.


Acorn Electron emulator (Generation 1 and 2)
--------------------------------------------
  CHDIR "A:/electron"
  RUN "electron.app", game.uef

esp32electron, Robert Lucencic's emulator of the Acorn Electron, with tapes,
Acorn's ADFS and the ACP DFS disc systems and the Plus 1's cartridges and
joystick, at the Electron's own speed.

No Electron ROM comes with it. It needs os and basic.rom (or os_basic.ic2,
the two in one file) in A:/electron, and has a use for adfs.rom (.adf, .adl
and .adm discs), dfs.rom (.ssd and .dsd discs) and plus1.rom (joysticks).
Its chapter of Colour_Maximite_2_App_User_Guide.pdf says where they can be
found, and has the rest.

  F12 or Alt+M    the menu: tapes, discs, cartridges, settings
  F11 or Pause    BREAK (with Shift, starts the disc in drive 0)
  Tab             CAPS LK/FUNC
  End             COPY
  Ctrl+Alt+End    back to MMBasic

The other keys give what is printed on them; for games, choose Keys: by place
on the menu. The first USB gamepad presses Z, X, : and /, RETURN and SPACE.


WordGrinder (Generation 1 and 2)
--------------------------------
  CHDIR "A:/wordgrinder"
  RUN "wordgrinder.app"

David Given's WordGrinder 0.8, a word processor for writing: headings, lists,
quotations, and bold, italic and underlined text, exported as ODT (for
Microsoft Word or LibreOffice), HTML, Markdown, LaTeX, Troff or plain text.
Name a document after the comma to open it: RUN "wordgrinder.app", letter.wg

It uses the video mode MMBasic is in; Alt+= and Alt+Minus change the mode
and the font. Esc opens the menu, Ctrl+S saves and Ctrl+Q leaves (Ctrl-C
copies). It has no mouse and does not print: export a document and print it
from a PC.

On a Generation 2 it checks spelling against british.dictionary, or
american-canadian.dictionary: File, Document settings, Spellchecker. A
Generation 1 has not the memory for a whole dictionary. Its chapter of
Colour_Maximite_2_App_User_Guide.pdf has the rest. It needs firmware
7.00.00RC2 or later.


sc-im (Generation 1 and 2)
--------------------------
  CHDIR "A:/scim"
  RUN "scim.app"

Andrés Martinelli's sc-im 0.8.6, a spreadsheet worked from the keyboard as
the vi editor is: formulas, several sheets in a file, formats, sorting and
filters. Name a sheet after the comma to open it: RUN "scim.app", budget.sc
Its own sheets are .sc files, which keep the formulas; it reads and writes
CSV files for Microsoft Excel and LibreOffice (CSV UTF-8, or Excel's plain
CSV).

= starts a number or a formula and < text, typed on the screen's second line:
Enter puts it in the cell and Esc gives it up. :w saves and :q leaves (Ctrl-C
does nothing). A USB mouse moves to a cell, or types its name in a formula.
It uses the video mode MMBasic is in; Alt+= and Alt+Minus change the mode
and the font. It has no charts and does not print. :help shows its own
manual, and its chapter of Colour_Maximite_2_App_User_Guide.pdf has the rest,
with a first sheet to make step by step. It needs firmware 7.00.00RC2 or
later.


SQL databases (Generation 1 and 2)
----------------------------------
  SQL OPEN "A:/data/club.db"        in a BASIC program
  RUN "A:/sql/computers.bas"        the example

sql.mod is SQLite 3.47.0, the database engine of MMBasic's SQL command and
SQL( function, which give BASIC programs SQL databases on the SD card or USB
flash drive. It is not a program to RUN: SQL OPEN loads it from A:/sql and
SQL CLOSE unloads it, so the sql folder must be on the card for SQL to work.
The user manual's chapter SQL Databases describes them.

On a Generation 2 it runs in the memory kept for loadable programs, and BASIC
keeps all of its own. On a Generation 1 it takes 1MB of BASIC's memory while
a database is open, and is slow with large databases (see the manual).

computers.db is a sample database, a table of home computers, and
computers.bas the manual's example program for it, which reads its rows into
a TYPE. sql.app runs SQL statements on a database at the command prompt, each
row a line:
  RUN "A:/sql/sql.app", A:/sql/computers.db "SELECT name, year FROM computer"
-h lists the columns' names first, and @ and a file's name runs the
statements in the file. SQL needs firmware 7.00.00RC6 or later.

New in 8.00.00b5: the sample's column cpu is named processor, as on the
PicoMite. computers.bas and computers.db go together, so copy both.


curl (Generation 1 and 2, with the WiFi)
----------------------------------------
  RUN "A:/curl/curl.app", -o page.html https://example.com/

curl 8.23.0, the curl of almost every other computer, with the same
options: it fetches files and pages over HTTP and HTTPS, and sends forms,
files and data to web servers. A file it saves goes in the current folder.
HTTPS sites are checked against cacert.pem, beside curl.app, and the clock
must be right (WEB NTP sets it). Ctrl-C stops it. It needs OPTION WIFI
set, so that the Colour Maximite 2 has joined your network, and firmware
8.00.00b2 or later. The App User Guide's chapter curl has examples and its
error codes.


Web browser (Generation 2 or 3, with the WiFi)
----------------------------------------------
  MODE 9,16
  RUN "A:/browser/browser.app"

NetSurf, a web browser made for small computers: web pages from the
internet on the Colour Maximite 2's own screen, with their pictures and
layout, links followed with the mouse. It must be in A:/browser, and the
screen must be in a mode with 16-bit colour (MODE 9,16, MODE 11,16, or on
a Generation 3 MODE 18,16, or OPTION DEFAULT MODE n,16). It opens with
mather.host; RUN "A:/browser/browser.app", an address goes straight to
another page. It has no JavaScript. A link to a file saves it in
A:/downloads. Ctrl-C, or the button at the right of its bar, ends it. It
needs OPTION WIFI and firmware 8.00.00b7 or later. The App User Guide's
chapter The Web Browser has the rest.


Internet radio (Generation 2 and 3, with the WiFi)
--------------------------------------------------
  RUN "A:/radio/radio.app"
  RUN "A:/radio/radio.app", http://stream.example.com/live.mp3

Internet radio stations and podcasts through the Colour Maximite 2's own
sound: the audio socket, and HDMI as well on a Generation 3. It finds
stations in the radio-browser directory and podcasts in Apple's, keeps
your favourites, and lists a podcast's newest 100 episodes and plays one
while it downloads it to the card. It plays MP3 and AAC (AAC-LC and
HE-AAC), sent as a plain stream or as HLS, at the best rate a station has:
BBC Radio 3 at 320 kbit/s in stereo. On a station that keeps what it has
sent, as the BBC's do for about six hours, the B key goes back by minutes
or to a time of day, so a concert can be heard from its start. Its screen
is in MODE 7, worked from the keyboard or from a terminal on the console;
an address after the comma plays that station at once, without the screen.
The radio keeps its lists in its folder (stations.txt, with the volume),
and the episodes it downloads in A:/radio/pod, about 1 MB for each minute.
cacert.pem, beside radio.app, is curl's, for the stations over HTTPS. With
a USB Bluetooth dongle and OPTION AUDIO BLUETOOTH it plays through a
Bluetooth speaker as well; not with the WiFi module's own Bluetooth, as
one radio cannot carry a station and the speaker's sound at once. It needs
OPTION WIFI and firmware 8.00.00b7 or later, and has been run on a
Generation 2 and a Generation 3. The App User Guide's chapter Internet
Radio has the keys and the options.

New in 8.00.00RC2: with a USB touch screen plugged in the radio lays its
screen out for a finger, with two rows of buttons for what the keys do,
and brings up a keyboard on the screen for a search, an address or a
time; the keys still work, and -keys gives the keyboard's screen. Its
top line has the time of day, and it says at its start when the clock
has not been set. With OPTION TIMEZONE set it sets the clock from a time
server as it starts. A search that fails gives the directory server's
reason, an arrow key from a terminal is no longer taken as Esc, and a
podcast no longer drops out while its episode downloads. The touch
screen and the time server need firmware 8.00.00RC2; with older firmware
the radio runs from the keys as before.


The Maximite Orchestra (Generation 1, 2 and 3)
----------------------------------------------
  RUN "A:/orchestra/orchestra.app"
  RUN "A:/orchestra/orchestra.app", -demo

A band that plays your songs. Touch some chords, choose a style and press
Play: sampled drums, bass, guitar, piano, strings and others play them, with
an introduction, fills and an ending. Add a tune, change the style while it
plays, mix the band, and make a WAV, MIDI or MOD file of the result. It needs no
knowledge of music. It is worked with a USB touch screen or a mouse, on a
monitor that accepts 1024 x 600.

To see what it can do, touch Song at the top right and then Demo; a touch, a
click or a key stops it. -demo plays the demonstration round and round. Quit
leaves it. Its manual, The_Maximite_Orchestra_User_Manual.pdf, is in its
folder, to read on a PC. The folder inst is for a Generation 2 or 3 and
inst_g1 for a Generation 1, and the program uses the right one by itself. It
has been run on a Generation 1 and a Generation 3, not on a Generation 2 yet.


Text to speech (Generation 1, 2 and 3)
--------------------------------------
  PLAY TTS "Hello"
  RUN "A:/tts/tts.app", "Hello"

Six natural voices: British and American English, German, French, Spanish and
Italian. With this folder on the card MMBasic's PLAY TTS speaks with them while
the program goes on: PLAY TTS VOICE "fr" chooses one, and PLAY TTS FILE reads a
text file. Without tts.mod PLAY TTS has the robot's voice, SAM's, as before.

tts.app says what you type, reads a text file (-f), or writes the speech to a
WAV file (-w). Each voice is two files, and you can delete those of the voices
you do not want.

On a Generation 1 PLAY TTS needs OPTION COMPILE OFF, which is the default.


TrueType fonts (Generation 1, 2 and 3)
--------------------------------------
  LOAD FONT "DejaVuSans"
  TEXT 400, 100, "Hello", "CM", 8, 60, RGB(yellow), -1
  RUN "A:/ttf/ttfdemo.bas"

With this folder on the card MMBasic writes with TrueType fonts, at any size
from 6 to 250 pixels and with smooth edges: LOAD FONT loads one, and TEXT,
FONT, PRINT and the GUI controls use it. ttf.mod draws the letters. The four
fonts are DejaVu Sans, Sans Bold, Serif and Sans Mono (whose letters are all
of one width); you can put other .ttf files here too, and delete those that
you do not want. ttfdemo.bas shows what can be done, a key at a time.


Printing on a network printer (Generation 1, 2 and 3)
-----------------------------------------------------
  RUN "A:/printer/printer.app", "-a 192.168.1.20"
  RUN "A:/printer/printer.app", "listing.bas"
  RUN "A:/printer/printer.app", "photo.jpg"

Prints text files, .BAS listings and pictures (JPG, PNG and BMP) on a printer
that is on your network. The first line tells it once where the printer is:

  "-a 192.168.1.20"           an Epson inkjet that takes ESC/P-R, as most do
  "-a ipp:192.168.1.20"       any make that has AirPrint or IPP Everywhere, as
                              most sold since about 2012 have
  "-p pcl -a 192.168.1.20"    a laser printer that takes PCL 5e, as most that
                              say PCL 6 do: in black only

It prints on A4, or on US letter paper after "-s letter". -d prints on both
sides, if the printer can turn the paper over, and -h lists the other options.

A BASIC program prints with OPEN "LPT1:" FOR OUTPUT AS #1, and then PRINT #1 or a
listing such as LIST PINS #1. CLOSE #1 prints it.

It cannot use a printer that is connected only by USB, that takes only encrypted
connections, or that works only with its maker's own Windows driver.
printer_guide.md in the folder says more. It has been run on all three
generations.


Sinclair ZX81 and ZX80 (Generation 1, 2 and 3)
----------------------------------------------
  RUN "A:/zx81/zx81.app"

The emulator picozx81, by Ian Jordan, at the ZX81's own speed: 1 to 48 KB of
memory, high resolution graphics, the ZonX and QuickSilva sound boards, Chroma's
colours, and LOAD and SAVE to the SD card. F5 shows the ZX81's keyboard, F2 lists
your programs (.p, .81 and .p81, or .o and .80 for a ZX80), and F8 and then Enter
leaves.

The ZX81's ROM is still copyright and is not here. roms.bas fetches it, with the
ZX80's and the Big Bang ROM, whose BASIC is faster. Or open this address on a PC
and save the page in the zx81 folder as zx81rom.h (zx81rom.h.txt will do). Either
way it is at your own risk:

  https://raw.githubusercontent.com/ikjordan/picozx81/main/src/zx81rom.h

There is nothing to convert. A zx81.rom of 8192 bytes works as well. It has been
run on all three generations, but only briefly on a Generation 1 and 2.


zip, unzip, gzip and tar (Generation 1 and 2)
---------------------------------------------
  RUN "A:/zip/unzip.app", A:/games.zip -d A:/games
  RUN "A:/zip/tar.app", -xzvf A:/project.tar.gz -C A:/project

The archive programs of the PicoMite, built from the same source: zip and
unzip for .zip files, gzip for .gz, and tar for .tar and .tar.gz, with the
commonest options of the tools they are named after (-h lists them).
Unpack what you have downloaded, put a folder or the whole card into one
file as a backup, or squeeze a big log file. Ctrl-C stops any of them and
leaves nothing half written. A path can have at most 127 characters, so
extract an archive with very long names into a folder near the root
(-d A:/x, -C A:/x). They need firmware 7.00.00RC2 or later. The App User
Guide's chapter Archives: zip, unzip, gzip and tar has the rest.


CP/M (Generation 1 and 2)
-------------------------
  RUN "A:/cpm/cpm.app"

CP/M 2.2 on RunCPM, which emulates a Z80 and gives CP/M's programs what
they ask of the system, with an 80 x 24 VT100 terminal on the screen
(-term adm3a or -term vt52 for programs made for those). What CP/M prints
goes to the serial console too. The drives are folders: A:/cpm/A/0 is
drive A, user 0, with CP/M's own tools (STAT, PIP, ED, ASM, DDT, SUBMIT),
Microsoft BASIC-85 (MBASIC), Z80 assemblers, the TE editor and the ZEXDOC
tests; make A:/cpm/B/0 for drive B. Copy a program's .COM file into a
drive's folder to run it. The arrow keys send WordStar's control keys.
Ctrl-C is CP/M's. EXIT at the A0> prompt, or F12 then Q, goes back to
MMBasic; F12 then W stops a program that no longer answers. It needs
firmware 7.00.00RC6 or later, and has been tried so far on a Generation 2.
The App User Guide's chapter CP/M has the rest.


Neural networks (Generation 1, 2 and 3)
---------------------------------------
  CHDIR "A:/nn"
  RUN "nn_digits.bas"
  RUN "nn_xor.bas"

nn_digits.bas: draw a digit with the mouse, or with the cursor keys and
SPACE, and a network trained on the MNIST handwritten digits says which
it is and how sure it is. nn_xor.bas: a small network learns XOR while
you watch, trained in BASIC with the MATH commands for neural networks.
The models folder has four networks for MMBasic's NN command, which runs
them with nn.mod (TinyMaix, INT8): mnist (a handwritten digit), cifar10
(ten kinds of thing), vww96 (a person in the picture or not) and
mbnet128 (MobileNet v1: 1,000 kinds of object, in 106 ms on a Generation
2 or 3, 138 ms on a Generation 1). Copy the folder to A:/nn: NN looks for
A:/nn/nn.mod. The NN command and nn_xor.bas need firmware 8.00.00RC3 or
later; nn_digits.bas runs on 8.00.00RC2 as well. The App User Guide's
chapter Neural Networks has the rest, and the User Manual's chapter
Neural Networks tells you how to write your own.


GitHub (Generation 1, 2 and 3, with the WiFi)
---------------------------------------------
  GIT CLONE "yourname/yourrepo"

The GIT command of firmware 8.00.00RC4 copies a repository from GitHub into a
folder of the SD card (GIT CLONE), lists what you have changed (GIT STATUS),
sends it to GitHub as one commit (GIT PUSH "message") and brings in changes
made elsewhere (GIT PULL). It loads git.mod from A:/git by itself.

Anyone can clone a public repository. A private one, and GIT PUSH, need an
access token from GitHub in the file A:/git/token. The clock must be right:
WEB NTP sets it. The User Manual's chapter GitHub, and the App User Guide's,
show how to make the token, step by step, and how to keep it safe.


Licences and source code
------------------------
browser.app       NetSurf, by the NetSurf developers: GNU GPL version 2
                  (licences/netsurf-COPYING.txt). Its libraries libcss,
                  libdom, Hubbub, libwapcaplet, libparserutils, libnsutils,
                  libnsbmp, libnsgif and libnsfb: MIT licence
                  (licences/<name>-COPYING.txt). FreeType: the FreeType
                  licence (licences/FreeType-FTL.txt). nanosvg by Mikko
                  Mononen: zlib licence (licences/nanosvg-LICENSE.txt).
                  dlmalloc: public domain (licences/dlmalloc-NOTICE.txt).
                  curl, Mbed TLS and zlib as curl.app's, below. Their
                  source: apps/browser of the firmware's repository, whose
                  host/gen.sh fetches NetSurf and its libraries at pinned
                  commits and whose patches folder has the changes made for
                  the Colour Maximite 2.
The fonts         DejaVu Sans, Serif and Sans Mono 2.37: the Bitstream Vera
(browser/fonts)   licence with DejaVu's changes in the public domain
                  (browser/fonts/LICENSE, licences/DejaVu-LICENSE.txt): free
                  to use, copy and change.
curl.app          curl 8.23.0 by Daniel Stenberg and others: the curl
                  licence, an MIT-style licence (licences/curl-COPYING.txt).
                  Mbed TLS 3.6.8: Apache 2.0, or GNU GPL version 2 or later
                  (licences/MbedTLS-LICENSE.txt). zlib 1.3.1: zlib licence
                  (licences/zlib-LICENSE.txt). The source: apps/curl of the
                  firmware's repository, whose make.py fetches each as
                  released.
cacert.pem        Mozilla's list of certificate authorities, as curl.se
(curl, browser,   gives it (git's is cut from it): Mozilla Public
radio, git)       License 2.0 (licences/MPL-2.0.txt).
orchestra.app     The Maximite Orchestra, its styles and its own songs: copyright
                  2026 Peter Mather, the MIT licence. Its instruments are made
                  from MuseScore_General.sf2 by S. Christian Collins, from the
                  work of Frank Wen, Michael Cowgill and others: the MIT licence.
                  Its lettering is the DejaVu fonts, under their own licence.
                  All three are in orchestra/licences. Its source is
                  apps/orchestra of github.com/UKTailwind/CMM2V1.5.
tts.mod, tts.app  The speech is SVOX PicoTTS, copyright SVOX AG, and so are its
and the voices    voices: Apache License 2.0 (licences/PicoTTS-NOTICE.txt). The
                  rest is under the MIT licence. Their source is apps/tts of the
                  firmware's repository, whose make.py fetches PicoTTS and whose
                  patches folder has the changes made to it.
ttf.mod           The letters are drawn by FreeType 2.15.0, under the FreeType
and the fonts     License (ttf/LICENSE-FreeType.txt): portions of this software
                  are copyright The FreeType Project (www.freetype.org). The
                  DejaVu fonts are under their own licence
                  (ttf/LICENSE-DejaVu.txt). The rest is under the MIT licence.
                  Its source is apps/ttf of the firmware's repository.
radio.app         The radio itself: MIT licence. Its MP3 decoder is dr_mp3 by
                  David Reid: public domain or MIT No Attribution
                  (licences/dr_mp3-LICENSE.txt). Its AAC decoder is
                  RealNetworks' Helix through Earle F. Philhower's
                  BackgroundAudio, under the RealNetworks Public Source
                  License (licences/Helix-AAC-LICENSE.txt, and the licence
                  itself in Helix-MP3-RPSL.txt). It has curl, Mbed TLS and
                  zlib in it, as curl.app's above, and its characters are
                  the Spleen font (BSD 2-Clause,
                  licences/Spleen-LICENSE.txt). Its source: apps/radio and
                  apps/codecbench of the PicoMite's repository
                  (github.com/UKTailwind/PicoMite), whose make.py builds it
                  with this firmware's tools/sdk and apps/curl and fetches
                  the Helix decoder at a pinned commit.
cpm.app           RunCPM by Mockba the Borg: MIT licence
                  (licences/RunCPM-LICENSE.txt), with libvterm (MIT) and the
                  Spleen fonts (BSD 2-Clause) as vt100.app's, below. Its
                  source: apps/cpm of the firmware's repository, whose make.py
                  fetches RunCPM at a pinned commit and builds its files
                  unchanged.
Drive A           CP/M 2.2 and its tools: Digital Research's, free to copy
(cpm/A/0)         and pass on by permission of DRDOS, Inc. (2022). The other
                  programs: their authors', named in 1STREAD.ME, as RunCPM
                  passes them on.
nn.mod            TinyMaix by Sipeed Technology: Apache License 2.0
                  (licences/TinyMaix-LICENSE.txt); the rest of the module
                  is the firmware's own. Its source: apps/nn of the
                  firmware's repository, whose make.py fetches TinyMaix at
                  a pinned commit.
The networks      From TinyMaix's examples (Apache License 2.0). mbnet128
(nn/models)       is Google's MobileNet v1 at a quarter of its width, at
                  128 x 128.
nn_digits.bin     Trained on the MNIST database of handwritten digits by
and nn_dtest.bin  Yann LeCun, Corinna Cortes and Christopher J.C. Burges:
                  Creative Commons Attribution-Share Alike 3.0
                  (licences/MNIST-NOTICE.txt). nn_digits.bas, nn_xor.bas
                  and apps/nn/train_digits.py, which trains the network,
                  are the firmware's own.
zip.app, gzip.app The programs: MIT licence. miniz 3.1.2 by Rich Geldreich,
unzip.app and     Tenacious Software, RAD Game Tools and Valve Software: MIT
tar.app           licence (licences/miniz-LICENSE.txt). Their source:
                  apps/zip of the firmware's repository, the same files as
                  the PicoMite's apps/zip, whose make.py fetches miniz as
                  released.
wordgrinder.app   WordGrinder by David Given: MIT licence
                  (licences/WordGrinder-COPYING.txt). In it are Lua 5.1, lpeg,
                  LuaBitOp, Lunamark and xpattern (MIT), MiniZip (zlib's
                  licence), uthash (BSD) and wcwidth (free to use), each in
                  licences/WordGrinder-COPYING.*.txt; zlib (zlib licence,
                  licences/zlib-LICENSE.txt); PDCursesMod and dlmalloc, in
                  the public domain (licences/PDCursesMod-NOTICE.txt,
                  licences/dlmalloc-NOTICE.txt); and the Spleen fonts (BSD
                  2-Clause, licences/Spleen-LICENSE.txt). Its source is
                  github.com/davidgiven/wordgrinder at the commit named in
                  apps/wordgrinder/make.py of the firmware's repository, with
                  the patches and files there and in apps/pdcurses.
The dictionaries  british.dictionary and american-canadian.dictionary, from
(wordgrinder)     SCOWL by Kevin Atkinson, as WordGrinder ships them: free to
                  use, copy and change with their notice
                  (licences/WordGrinder-COPYING.Scowl.txt).
scim.app          sc-im by Andrés Martinelli: BSD 4-Clause licence
                  (licences/sc-im-LICENSE.txt). This product includes software
                  developed by Andrés Martinelli <andmarti@gmail.com>. In it
                  are newlib's regular expressions (BSD,
                  licences/newlib-regex-NOTICE.txt), PDCursesMod (public
                  domain, licences/PDCursesMod-NOTICE.txt) and the Spleen
                  fonts (BSD 2-Clause, licences/Spleen-LICENSE.txt). Its
                  source is github.com/andmarti1424/sc-im at the commit named
                  in apps/scim/make.py of the firmware's repository, with the
                  patches and files there and in apps/pdcurses.
sql.mod and       SQLite 3.47.0, in the public domain (sqlite.org). Its
sql.app           settings are usqlite's (Elvin Slavik: MIT licence,
                  licences/usqlite-LICENSE.txt). The rest of them, and
                  computers.db, are the firmware's own, under the MIT licence:
                  apps/sql of the firmware's repository, whose make.py fetches
                  SQLite's source from sqlite.org.
git.mod           The firmware's own: MIT licence. Its source: apps/git of the
                  firmware's repository.
ace.app           pico-jupiter-ace by Blair Leduc: GNU GPL version 3
                  (licences/GPL-3.0.txt). Its source is
                  github.com/BlairLeduc/pico-jupiter-ace at the commit named
                  in apps/ace/make.py of the firmware's repository, with the
                  patches and the files in apps/ace.
The ROM in        Not under the GPL. It was Jupiter Cantab's. Boldfield
ace.app           Computing, which bought that company's stock, wrote in 1998
                  that "nobody is going to get upset about the emulator", and
                  Ace emulators have passed the ROM on since. The whole email
                  is licences/JupiterAce-ROM-COPYING.md.
dragon.app        XRoar 1.13.1 by Ciaran Anscomb: GNU GPL version 3 or later
                  (licences/GPL-3.0.txt). Its source is
                  www.6809.org.uk/xroar/dl/xroar-1.13.1.tar.gz, with the
                  patches and the files in apps/dragon of the firmware's
                  repository. No Dragon ROM or software comes with it;
                  blank.vdk is an empty disk.
msx.app           esp32msx and the Z80 of esp32emu by Robert Lucencic: MIT
                  licence (licences/esp32msx-LICENSE.txt). C-BIOS 0.34, built
                  in, by BouKiCHi, Reikan, Maarten ter Huurne, Albert
                  Beevendorp and others: BSD 2-Clause
                  (licences/C-BIOS-README.txt). Its source is
                  github.com/rlucencic/esp32msx and esp32emu at the commits
                  named in apps/msx/make.py of the firmware's repository, with
                  the patch and the files in apps/msx. No other MSX BIOS and
                  no MSX software comes with it.
atom.app          Atomulator by Tom Walker, David Banks and others, with
                  AtoMMC by SirMorris and Phill Harvey-Smith, and the program
                  around it: GNU GPL version 2 (licences/GPL-2.0.txt); miniz:
                  MIT licence (licences/miniz-LICENSE.txt). Its source is
                  github.com/hoglet67/Atomulator at the commit named in
                  apps/atom/make.py of the firmware's repository, with the
                  patches and the files in apps/atom. No Acorn ROM and no Atom
                  software comes with it.
electron.app      esp32electron and the 6502 of esp32emu by Robert Lucencic:
                  MIT licence (licences/esp32electron-LICENSE.txt), with miniz
                  (licences/miniz-LICENSE.txt). Its source is
                  github.com/rlucencic/esp32electron and esp32emu at the
                  commits named in apps/electron/make.py of the firmware's
                  repository, with the patches and the files in apps/electron.
                  No Electron ROM and no Electron software comes with it.
bbc.app           frank-micro by Mikhail Matveev: GNU GPL version 3
                  (licences/GPL-3.0.txt), with B-em by Tom Walker and others
                  in it, through Graham Sanderson's version for the Pico, GNU
                  GPL version 2 or later (licences/GPL-2.0.txt). Its source is
                  github.com/rh1tech/frank-micro at the commit named in
                  apps/bbc/make.py of the firmware's repository, with the
                  patches and the files in apps/bbc.
The ROMs in       Not under the GPL. The BBC's ROMs (the Model B's OS 1.20,
bbc.app           BASIC 2 and DFS 2.26, and the Master 128's MOS 3.20 with
                  BASIC 4, VIEW, ViewSheet, Edit, Terminal, ADFS and DFS) are
                  copyright Acorn Computers and those who now hold its rights.
                  They are built in as frank-micro has them, for emulation and
                  preservation, as other BBC emulators include them. No
                  permission has been obtained.
trs80.app         sdltrs by Mark Grebe and Jens Guenther: BSD 2-Clause licence
                  (licences/sdltrs-LICENSE.txt). xtrs by Tim Mann and others,
                  which it is made from: its own licence
                  (licences/xtrs-LICENSE.txt). Its source is
                  gitlab.com/jengun/sdltrs at the commit named in
                  apps/trs80/make.py of the firmware's repository, with the
                  patch and the files in apps/trs80. The Model 4P boot ROM
                  built in is copyright 1999 Peter W. Cervasio, free to copy,
                  change and use with its notice. No Tandy ROM and no TRS-80
                  software comes with it.
amiga.app         pico-amiga by drewpo28: GNU GPL version 3
                  (licences/GPL-3.0.txt). Musashi by Karl Stenerud: MIT
                  licence (licences/Musashi-LICENSE.txt). Its source is
                  github.com/drewpo28/pico-amiga at the commit named in
                  apps/amiga/make.py of the firmware's repository, with the
                  patches and the files in apps/amiga. Its .ipf reader
                  follows MAME's (Olivier Galibert, BSD 3-clause) for the
                  gaps and densities. No Kickstart, Workbench or other Amiga
                  software comes with it.
atarist.app       esp32ste and esp32emu by Robert Lucencic: MIT licence
                  (licences/esp32ste-LICENSE.txt). Musashi by Karl Stenerud: MIT
                  licence (licences/Musashi-LICENSE.txt). Its source is
                  github.com/rlucencic/esp32ste and esp32emu at the commits named
                  in apps/atarist/make.py of the firmware's repository, with the
                  patches and the files in apps/atarist. No TOS of Atari's and no
                  ST software comes with it.
etos192uk.img     EmuTOS 1.4 by the EmuTOS development team, unchanged: GNU GPL
(atarist)         version 2 (licences/GPL-2.0.txt). Its source is
                  emutos-src-1.4.tar.gz at
                  https://sourceforge.net/projects/emutos/files/emutos/1.4/
apple2.app        frank-apple by Mikhail Matveev, with Michel Pollet's MII: MIT
                  licence (licences/frank-apple-LICENSE.txt). Its source is
                  github.com/rh1tech/frank-apple at the commit named in
                  apps/apple2/make.py of the firmware's repository, with the
                  patch and the files in apps/apple2.
The ROMs in       Not under the MIT licence. The Apple //e's ROMs are copyright
apple2.app        Apple Computer, Inc. and those who now hold its rights. They
                  are built in as frank-apple has them, as other Apple //e
                  emulators include them. No permission has been obtained.
quake.app         GNU GPL version 2 (licences/GPL-2.0.txt). The source is apps/quake of
                  the firmware's repository, with quakegeneric and id's sound files at
                  the commits named in its make.py. The shareware game data is
                  copyright id Software, under its own licence (quake/SLICNSE.TXT): it
                  is not free software and may not be sold.
zeptoforth        zeptoforth: MIT licence (licences/zeptoforth-LICENSE.txt). Its console
                  has libvterm and the Spleen fonts, as vt100.app. The source is
                  apps/zeptoforth of the firmware's repository, with zeptoforth at
                  the commit named in its make.py.
vt100.app         libvterm: MIT licence (licences/libvterm-LICENSE.txt). The Spleen
                  fonts: BSD 2-Clause licence (licences/Spleen-LICENSE.txt). The
                  source is apps/vt100 of the firmware's repository, with
                  libvterm and Spleen at the commits named in its make.py.
cc.app            The compiler (cc0, cc1, cc2): GNU GPL version 3
                  (licences/GPL-3.0.txt). The translator from MMBasic to C:
                  the MMBasic licence (licences/mmb2c-LICENSE.txt). Their source
                  and the preprocessor's is github.com/UKTailwind/FUZIX, branch
                  cmm2, at the commit named in apps/cc/make.py of the firmware's
                  repository.
nes.app           frank-nes: Copyright (c) 2026 Mikhail Matveev, GNU GPL version
                  3 (licences/GPL-3.0.txt). QuickNES: GNU LGPL version 2.1 or
                  later (licences/LGPL-2.1.txt). Its source is
                  github.com/rh1tech/frank-nes at the commit named in
                  apps/nes/make.py of the firmware's repository, with the patch
                  and the files in apps/nes.
nova.nes          Nova the Squirrel 1.0.6a, by NovaSquirrel. Its code: GNU GPL
                  version 3 or later (licences/GPL-3.0.txt). Its graphics and
                  levels: Creative Commons BY-NC-SA 4.0
                  (creativecommons.org/licenses/by-nc-sa/4.0). Its source is
                  github.com/NovaSquirrel/NovaTheSquirrel.
thwaite.nes       Thwaite 0.04, by Damian Yerrick. GNU GPL version 3 or later
                  (licences/GPL-3.0.txt). Its source is
                  github.com/pinobatch/thwaite-nes.
heretic.app       GNU GPL version 2 (licences/GPL-2.0.txt). Its source is
                  github.com/rh1tech/frank-heretic at the commit named in
                  apps/heretic/make.py of the firmware's repository, with the
                  files in apps/heretic.
hexen.app         GNU GPL version 2 (licences/GPL-2.0.txt). Its source is
                  github.com/rh1tech/frank-idtech1 (Chocolate Doom's Hexen)
                  at the commit named in apps/hexen/make.py of the
                  firmware's repository, with the patches and files in
                  apps/hexen. The game's data is not included.
HERETIC1.WAD and  Heretic's shareware version 1.2, copyright Raven Software and
the files with    id Software, unchanged, under its licence (LICENSE.DOC, beside
it                it). It is not free software and may not be sold.
spectrum.app      pico-spec by DnCraptor, from ESPectrum by Victor Iborra and
                  David Crespo, with Jose Luis Sanchez's Z80 emulation: GNU GPL
                  version 3 (licences/GPL-3.0.txt). Its source is
                  github.com/DnCraptor/pico-spec at the commit named in
                  apps/spectrum/make.py of the firmware's repository, with the
                  patch and the files in apps/spectrum. miniz and the WD1793
                  emulation in it: MIT licence (licences/spectrum-MIT.txt). Its
                  MP3 decoder is RealNetworks' Helix through picomp3lib, under
                  the RealNetworks Public Source License
                  (licences/Helix-MP3-LICENSE.txt, Helix-MP3-RPSL.txt and
                  picomp3lib-LICENSE.txt), with its source in pico-spec's
                  drivers/picomp3lib.
The ROMs in       Not under the GPL. Of the Sinclair and Amstrad ROMs (48K,
spectrum.app      128K, +2 and their Spanish versions): Amstrad have kindly
                  given their permission for the redistribution of their
                  copyrighted material but retain that copyright (Cliff Lawson
                  of Amstrad, comp.sys.sinclair, 31 August 1999). Their
                  copyright messages are not altered, and no one may charge for
                  them. That permission does not cover the others: TR-DOS, Mr
                  Gluk's reset service, Paul Farrow's ZX81 ROM and the Byte,
                  Pentagon and Profi ROMs. They are as pico-spec has them, and
                  belong to their authors.
cpc.app           frank-cpc by Mikhail Matveev: GNU GPL version 3
                  (licences/GPL-3.0.txt), with Caprice32 by Ulrich Doewich and
                  cpc4x by Ulrich Cordes in it, GNU GPL version 2 or later. Its
                  source is github.com/rh1tech/frank-cpc at the commit named in
                  apps/cpc/make.py of the firmware's repository, with the patch
                  and the files in apps/cpc.
The ROMs in       Not under the GPL. Amstrad have kindly given their permission
cpc/rom           for the redistribution of their copyrighted material but
                  retain that copyright (Cliff Lawson of Amstrad, comp.sys
                  .sinclair and comp.sys.amstrad.8bit, 31 August 1999). Their
                  copyright messages are not altered, and no one may charge for
                  them. The same note says that some of the CPC's code is also
                  copyright Locomotive Software, whose permission should be
                  sought too. That permission has not been obtained.
c64.app           frank-c64 by Mikhail Matveev, from Frodo by Christian Bauer:
                  GNU GPL version 2 or later (licences/GPL-2.0.txt). Its source
                  is github.com/rh1tech/frank-c64 at the commit named in
                  apps/c64/make.py of the firmware's repository, with the patch
                  and the files in apps/c64.
The ROMs in       Not under the GPL. The C64's BASIC, KERNAL and character ROMs
c64.app           and the 1541's DOS ROM are copyright Commodore Business
                  Machines and those who now hold its rights. They are built in
                  as frank-c64 has them, as other C64 emulators include them.
                  No permission has been obtained.
atari800.app      atari800: GNU GPL version 2 or later (licences/GPL-2.0.txt).
                  Its source is github.com/atari800/atari800 at the commit
                  named in apps/atari800/make.py of the firmware's repository,
                  with the patch and the files in apps/atari800.
AltirraOS and     Built into atari800.app: copyright Avery Lee, and free to copy
Altirra BASIC     and pass on with their notice (licences/AltirraOS-NOTICE.txt).
micropython.app   MicroPython (MIT), ulab (MIT), usqlite (MIT), SQLite
                  (public domain), micropython-lib's modules (MIT:
                  licences/micropython-lib-LICENSE.txt) and Mbed TLS
                  (Apache-2.0: licences/firmware-MbedTLS-LICENSE.txt):
                  licences/micropython-LICENSE.txt and the others beside it.
doom.app          GNU GPL version 2 (licences/GPL-2.0.txt). Its source is
                  doomgeneric (github.com/ozkl/doomgeneric) at the commit
                  named in apps/doom/make.py of the firmware's repository,
                  with the files of that folder.
freedoom1.wad     Copyright the Freedoom project's contributors, BSD 3-Clause
                  licence (licences/Freedoom-COPYING.txt).
scummvm.app       GNU GPL version 2 or later, with parts under other licences
                  as ScummVM's files say (licences/ScummVM-*). Its source is
                  FRANK Quest (github.com/rh1tech/frank-quest) at the commit
                  named in apps/scummvm/make.py, with the files of that folder.

pc386.app         tiny386: Copyright (c) 2024-2025 Chunhui He, BSD 3-Clause
                  licence (licences/tiny386-LICENSE.txt). Its devices, from
                  QEMU and TinyEMU: MIT licence (licences/tiny386-devices-
                  MIT.txt). inih: BSD 3-Clause (licences/inih-LICENSE.txt).
                  fmopl: GNU LGPL version 2.1 or later (licences/LGPL-2.1.txt).
                  Its source is tiny386 (github.com/hchunhui/tiny386) at the
                  commit named in apps/pc386/make.py of the firmware's
                  repository, with the patches and files of that folder.
bios.bin and      SeaBIOS and SeaVGABIOS, unchanged from tiny386's release:
vgabios.bin       GNU LGPL version 3 (licences/LGPL-3.0.txt, which adds to
                  licences/GPL-3.0.txt). Their source is at
                  github.com/coreboot/seabios (SeaVGABIOS in its vgasrc/).
freedos.img       FreeDOS 1.3 (www.freedos.org), as pico-386 installed it: each
                  program under its own licence, most of them the GNU GPL
                  (licences/GPL-2.0.txt). Their source is at www.freedos.org.

printer.app       Copyright 2026 Peter Mather, the MIT licence. It has the DejaVu
                  Sans Mono font under its own licence
                  (licences/DejaVu-LICENSE.txt), libpng 1.6.59 (the libpng
                  licence) and zlib 1.3.1 (licences/zlib-LICENSE.txt), and is
                  based in part on the work of the Independent JPEG Group. Its
                  source is apps/printer of the firmware's repository.
gameboy.app       pico-gameboy by DnCraptor, from xrip's by Ilya Maslennikov, with
                  Peanut-GB by Mahyar Koshkouei and minigb_apu by Alex Baines
                  and Mahyar Koshkouei in it: MIT licence (gameboy/LICENSE.txt).
                  Its source is github.com/DnCraptor/pico-gameboy at the commit
                  named in apps/gameboy/make.py of the firmware's repository,
                  with the files there. No game and no boot ROM comes with it.
                  Game Boy is a trademark of Nintendo, who have no part in this.
zx81.app          picozx81 by Ian Jordan, from sz81 and z81 by Ian Collier, Russell
                  Marks and others: GNU GPL version 2 or later
                  (licences/GPL-2.0.txt). Its source is
                  github.com/ikjordan/picozx81, with the patches and files of
                  apps/zx81 of the firmware's repository.

The firmware (CMM2_MMBasic_8.00.00RC8.bin) has its own licence, LICENSE in
its repository. For its WiFi and Bluetooth it also includes:
lwIP              BSD 3-Clause licence (licences/firmware-lwIP-COPYING.txt).
Mbed TLS          Apache-2.0 (licences/firmware-MbedTLS-LICENSE.txt).
cyw43-driver      George Robotics' licence
                  (licences/firmware-cyw43-driver-LICENSE.txt).
BTstack           BlueKitchen's licence
                  (licences/firmware-BTstack-LICENSE.txt): for personal
                  use, not for any commercial purpose or monetary gain.
puff              zlib licence (licences/zlib-LICENSE.txt): it unpacks
                  the chip's firmware.
CYW43439 firmware Infineon's firmware for the WiFi and Bluetooth chip,
                  which the driver loads into it, as the Raspberry Pi
                  Pico W's SDK has it.
Their sources are in Middlewares/Third_Party of the firmware's repository.

The firmware's repository: https://github.com/UKTailwind/CMM2V1.5
Using all of these programs: Colour_Maximite_2_App_User_Guide.pdf
Writing programs of your own: Colour_Maximite_2_Loadable_Programs.pdf
Using the 386 PC: Colour_Maximite_2_386_PC_Emulator.pdf
Compiling C and MMBasic: Colour_Maximite_2_C_Compiler.pdf
