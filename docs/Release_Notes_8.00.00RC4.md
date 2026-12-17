# Colour Maximite 2: MMBasic 8.00.00RC4 (release candidate) release notes

*16 December 2026. Compared with 8.00.00RC3, the last version released (its .bin as replaced on 13 December, and its programs zip as replaced on 15 December).*

*Updated 16 December 2026, after the release: the Acorn Atom has joined the programs zip (see The programs), with a chapter in the App User Guide. The zip, the App User Guide and these notes are replaced. The firmware and every other program are unchanged.*

*Updated 17 December 2026: The Maximite Orchestra, a band that plays your songs, has joined the programs zip, and so have a short Getting Started and roms.bas, which fetches the ROMs that some of the emulators need (see The programs). The zip, the User Manual, the App User Guide and these notes are replaced. The firmware and every other program are unchanged.*

*Updated again later on 17 December 2026: The Maximite Orchestra makes MOD files, for music in a game, and ScummVM no longer runs out of memory in Full Throttle (see The programs). The zip and these notes are replaced. The firmware and every other program are unchanged.*

This is the fourth release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC4 brings:

- **The GIT command.** It keeps a folder of the SD card in step with a repository on GitHub: clone it, see what you have changed, push your changes as a commit, and pull in changes made elsewhere. It needs the WiFi.
- **Listings to a file or a COM port.** LIST ALL, LIST PINS, FILES, OPTION LIST, LIBRARY LIST ALL and FLASH LIST take #n, as on the PicoMite.
- **Secure connections check a certificate's dates,** against the Colour Maximite 2's clock, so the clock must be right.
- **WEB TLS CA's certificates go when the memory is cleared,** and a connection is then refused until they are loaded again. It used to go on with memory that was no longer its own.
- **A WEB OPEN that fails** leaves the connection that was open as it was.
- **OPTION MILLISECONDS** is no longer saved with the options.
- **A new chapter in the User Manual, GitHub,** and one in the App User Guide.

The four emulators added to 8.00.00RC3's programs zip on 15 December, the Jupiter Ace, the Dragon 32 and 64, the MSX and the Acorn Electron, are in this release's zip too.

The PicoMite has the GIT command and the same changes to TLS too, from its V8.00.00RC6.

## Before you update

**From 8.00.00RC3:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC3's, so the file loads as it is, and goes back to 8.00.00RC3 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC3 load: GIT has been added at the end of the commands, so no token has moved. The loadable programs' services have grown to version 27: the programs of 8.00.00RC3's zip run as they are.

**A program that uses WEB TLS CA** must load the certificates itself, after RUN: see What behaves differently.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00RC4_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC4 too.

**Going back to 8.00.00RC3:** write it as you wrote this one, and OPTION DISK LOAD the options file. A program that uses GIT, or #n on one of the listings, stops with an error there.

CMM2_Programs_8.00.00RC4.zip holds 8.00.00RC3's programs, with the new git folder: see The programs.

## What is new

### GIT: GitHub from MMBasic

```
GIT CLONE "owner/repo" [, branch$] [, folder$]
GIT STATUS
GIT PULL
GIT PUSH message$
GIT LOG [n]
GIT CLOSE
```

- **GIT CLONE** copies a repository into a new folder of the SD card. You then work in that folder as usual, with EDIT, RUN and SAVE.
- **GIT STATUS** lists the files that are new, changed or deleted since. It needs no network.
- **GIT PUSH** sends them to GitHub as one commit with your message. It is refused if the branch has moved on GitHub since: GIT PULL first.
- **GIT PULL** brings in what has changed on GitHub. A file changed in both places is kept as it is here, with GitHub's version beside it, its name ending .remote.
- **GIT LOG** lists the latest commits.
- **Line endings:** a file held with LF on GitHub is CR LF on the SD card and goes back with LF, so GitHub shows only the lines that really changed. Binary files are never altered.
- **In a program:** every GIT command works in one, and its errors are ordinary errors. MM.INFO(GIT STATUS) gives the number of files changed, and MM.INFO$(GIT BRANCH), MM.INFO$(GIT REPO) and MM.INFO$(GIT COMMIT) the branch, the repository and the commit.

To use it, copy the git folder of the programs zip to A:/git, connect to the WiFi and set the clock (WEB NTP). Anyone can clone a public repository. A private one, and GIT PUSH, need an access token from GitHub in the file A:/git/token. The User Manual's new chapter, GitHub, shows how to make one, step by step, and how to keep it safe.

GIT works with GitHub only, and with one branch in each folder. It takes 1MB of the memory for variables, from the first GIT command until GIT CLOSE, RUN, NEW or CHAIN.

### Listings to a file or a COM port

```
LIST ALL [#nbr ,] [file$]
LIST PINS [#nbr]
FILES [#nbr ,] [fspec$] [, sort]
OPTION LIST [#nbr]
LIBRARY LIST ALL [#nbr]
FLASH LIST [#nbr ,] [n [, ALL]]
```

With #nbr each sends its listing to the file or the serial port open as that number, as PRINT #nbr does, with no pauses. LIST ALL #nbr gives each line as it is in the file, its tabs included, leaves the file open, and lets a program go on. As on the PicoMite.

### TLS for loadable programs

Two new services, tls_ca and sock_tls (version 27), give a loadable program or a module a TLS connection by the firmware's own mbedTLS, with the server's certificate always checked. GIT uses them.

### Fixes

- **RUN, NEW, CHAIN, EDIT and FM with certificates loaded by WEB TLS CA,** or with a TLS connection open, cleared the memory that they were still using, and the next WEB TLS CA gave it back a second time. The connection is now closed, and the certificates are let go, first.
- **MQTT on port 8883** could connect without encryption if the secure connection could not be set up for want of memory. It is now an error.
- **WEB OPEN TCP CLIENT and its three relations** closed the open connection before finding that the new one could not be made, and left a half-made client behind, so that WEB TLS CA then said "Close the TLS client connection first".
- **OPTION MILLISECONDS ON** was written to the flash by the next OPTION that saved the options, outlived a power cycle, and was never shown by OPTION LIST.

## What behaves differently

- **The clock matters to a secure connection.** A certificate is valid between two dates, and these are now checked: an expired certificate is refused, and so is a good one if the clock is wrong. Set the clock first with WEB NTP, or set OPTION TIMEZONE, with which it is set at each start. This is for connections that check the certificate, those made after WEB TLS CA and GIT's.
- **WEB TLS CA lasts until RUN, LOAD, NEW, CHAIN, EDIT or FM.** After one of them a secure connection stops with "Run WEB TLS CA again". A program that uses TLS with certificates should run WEB TLS CA itself.
- **OPTION MILLISECONDS ON** lasts until OPTION MILLISECONDS OFF or a restart. A program that needs milliseconds in TIME$ should set it itself.
- **GIT is a command:** a program with a SUB of its own called GIT must give it another name. A variable called git still works (git = 1).

## Structural changes

For those who build the firmware or study its source:

- **GIT** (cmd_git, Src/User.c) loads A:/git/git.mod into a module slot of its own, LOADER_MOD_GIT (Inc/Loader.h), as NN does its engine. It is at the end of the command table. MM.INFO(GIT ...) is answered from WebInfo (Src/net/WebMite_cmm2.c).
- **git.mod** (apps/git: gitmod.c, make.py) uses GitHub's REST API over one TLS connection. gitmod.c is the same file in the PicoMite's repository. docs/Git_Plan.md has the design.
- **Services version 27** (Inc/cmm2img.h, Src/net/LoaderNet.c): tls_ca and sock_tls. LoaderModuleForget now closes a module's sockets.
- **mbedTLS** is built with MBEDTLS_HAVE_TIME_DATE. Its time is the clock's, in UTC.
- **HeapWipe** calls picomite_tls_heap_wipe (Src/net/picomite/WiFi.c), as mbedTLS's memory is in MMBasic's heap.
- **The listings** go through OutputRedirect and ConsoleRedirect (Src/main.c). printoptions has moved to flash bank 2.
- **Option.fulltime** stays in the options, unused, so that their layout is the same.
- **Flash:** bank 1 has 2,292 bytes free (340 before), and bank 2 2,296.
- **Unchanged:** the tokens (image format 7) and the options (layout 9).

## The programs

CMM2_Programs_8.00.00RC4.zip is 8.00.00RC3's zip, as replaced on 15 December, with:

- **git** (new): git.mod, the GIT command's module, cacert.pem, the certificates GitHub is checked against, and a README. Copy the folder to A:/git. It needs this firmware.
- **README.txt** for this version.

Added on 16 December 2026, after the release:

- **atom** (new): the Acorn Atom, Acorn's first home computer, of 1980. It is Atomulator by Tom Walker and David Banks, with tapes, AtomDOS disc images, the RAM and ROM board's BBC BASIC mode, and AtoMMC, the board that gives an Atom an SD card, which here is the folder A:/atom/mmc. The Atom Software Archive and its menu run from there. No Acorn ROM comes with it: it needs ramrom.rom, and dosrom.rom for discs, and its chapter in the App User Guide says where they can be found. It is built from apps/atom of the firmware's repository, the same folder as the PicoMite's.

Added on 17 December 2026, after the release:

- **orchestra** (new): The Maximite Orchestra, which plays your songs with a band. Touch some chords, choose one of eight styles and press Play: sampled drums, bass, guitar, piano, strings and others play them, with an introduction, fills and an ending. It is worked with a USB touch screen or a mouse, takes a tune as well, and makes WAV, MIDI and MOD files. Its own manual is in its folder, and it has a chapter in the App User Guide. It is also a release of its own, orchestra, with a version for the PicoMite.
- **roms.bas** (new): run it once the Wi-Fi is set up, and it fetches the files that some of the emulators need and that cannot be in the zip: the ROMs of the Dragon, the Acorn Atom, the Acorn Electron, the TRS-80, the MSX and the Atari, the TRS-80's free system disks, and the game data of Hexen's demo. It uses curl, unzip and tar from the same zip, takes the files from the places that the App User Guide names, and says which are there and which are not. The ROMs are still copyright: it asks first whether you may have them.
- **GETTING_STARTED.txt** (new): five steps from the zip to a running program.

Replaced later on 17 December 2026:

- **orchestra** makes MOD files. MOD file... on its Song screen writes the song for PLAY MODFILE, with 32 channels, or with 16 in about half the room. It can go round and round with no ending, for a game. Its manual says how.
- **quest**: ScummVM no longer runs out of memory in Full Throttle. Its long tunes are played from the SD card as they are needed, and not loaded whole. The games have about 770 KB more memory, and the engine keeps within what there is. If a game does run out, ScummVM usually says so and ends, where it could hang. It has been run with ScummVM's demo of Full Throttle, on a Generation 1, where the old one crashed after 25 seconds, and on a Generation 3. The full game has not been tried on a Colour Maximite 2.

Every other program is the file of 8.00.00RC3's zip: none has changed. The four emulators that joined it on 15 December, ace, dragon, msx and electron, are described in 8.00.00RC3's notes.

## Tested

**The released file** was written to a Generation 1 and a Generation 3 V1.2, each in one session (erase, write and verify). MM.VER gave 8.000054 on both, and with the options loaded back OPTION LIST was the same as before.

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) was then run on both. It now tests GIT, over its secure connection to GitHub, and the #n listings:

- **Generation 1** (400MHz): 2,166 checks passed and none failed, in 4.3 minutes. The neural network test was skipped, as its files were not on the card; run afterwards with them there, its 23 checks passed.
- **Generation 3 V1.2:** 2,189 checks passed, none failed and none skipped, in 3.5 minutes.

**On a Generation 2** the suite was run on 15 December with a build of the same code, which differs from the released file only in its date and time: 2,145 passed, 1 skipped and 1 failed, as api.github.com did not answer within 30 seconds and GIT's checks stopped at the first. Run again, all 21 of them passed. The released file itself was not run there: nothing in this release touches what sets a Generation 2 apart from a Generation 3, its VGA output.

**The update from 8.00.00RC3,** on the Generation 1, done as a user does it: 8.00.00RC3 as published, with a library, a .lib file, a program in a flash slot and a 16-bit default mode, then this release written over it. After OPTION DISK LOAD the options, the library, the .lib file and the flash slot's program were all as they had been.

**Every program in the zip** was started once on the Generation 1 and the Generation 3 with the released firmware, and left again. Quake, the Amiga and the web browser need a Generation 2 or 3 and say so on a Generation 1. On the Generation 3 the Amiga went no further than asking for its Kickstart, which the card does not have.

**The Acorn Atom** (16 December) was run on the released firmware on a Generation 1, where it has about 70% of the processor to spare: Klaus Dormann's 6502 test, every video mode compared pixel for pixel with a drawing made from the 6847's rules, the assembler, tapes, a disc written and read back, AtoMMC, and five games. It has not been run on a Generation 2 or 3, nor with a USB keyboard or a gamepad. The Atom Software Archive's menu was tried on a PicoCalc, with the same program built for it.

**The Maximite Orchestra** (17 December) was run on a Generation 1 and a Generation 3, with its demonstration, every style, and the changes of style while it plays; it has not been run on a Generation 2. **roms.bas** was run on a Generation 3, where it fetched and unpacked all 25 files, and was tried with addresses that do not answer.

**Tested by hand,** on a Generation 3 V1.2, as the changes were made:

- **GIT,** with private test repositories: clone, status, a push of seven changes as one commit, a pull with changes on both sides and the merge pushed, an empty repository's first push, each kind of line ending and a binary file exact on GitHub, the errors, and Ctrl-C.
- **The certificate's dates:** GIT connects with the clock right, is refused with the year 2000 or 2040, and connects again after WEB NTP.
- **WEB TLS CA** followed by NEW four times, a secure connection open across NEW and EDIT, MQTT on port 8883 across NEW, and failed opens.
- **The #n listings,** each to a file at the prompt and in a program.

**OPTION MILLISECONDS** was tried on all three generations.

## Known problems

- **The four new emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial, and they have not been run on a Generation 2. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **After OPTION DISK LOAD's restart the WiFi sometimes does not join** ("failed to connect"). WEB CONNECT, or the next restart, joins.
- **The plug-in WiFi module's chip stopped answering** twice on one Generation 2 on 11 December, each time after the test bench's USB power had been tripped. The network then stops, though MM.INFO(IP ADDRESS) still gives the address, and programs run more slowly. A restart (CPU RESTART) brings it back.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some tearing of the picture remains while a page loads, some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen** has been played only in its demo version.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms.
- **Bluetooth game controllers** have not been tried with a real controller yet. **A Bluetooth keyboard** does not type into a loadable program, and a Bluetooth speaker does not play its sound.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **An I2C or Bluetooth mouse** has been checked only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

## The manuals

- **The User Manual** is for 8.00.00RC4. New in it: the chapter GitHub (setting up an account, a repository and an access token, the first clone, day to day, and what to do when something goes wrong); GIT and MM.INFO(GIT STATUS) in the reference; #nbr in the six listings' entries; what clears WEB TLS CA; and OPTION MILLISECONDS.
- **The App User Guide:** the chapter GitHub, and the zip's name. Since 16 December, a chapter on the Acorn Atom too, and since 17 December one on The Maximite Orchestra and a section on roms.bas.
- **The lists of programs in the User Manual** have had the Acorn Atom, The Maximite Orchestra and the GIT command's module since 17 December.
- **Colour Maximite 2 Loadable Programs:** for firmware 8.00.00RC4, with the two services of version 27.
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and the Stepper reference** are unchanged.

## Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code. git.mod is under the MIT licence, and the Acorn Atom emulator under the GNU GPL version 2. Its cacert.pem is from Mozilla's list of certificate authorities, under the Mozilla Public License 2.0. The App User Guide's Appendix A and the zip's README.txt list them.
