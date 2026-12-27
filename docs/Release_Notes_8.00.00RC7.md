# Colour Maximite 2: MMBasic 8.00.00RC7 (release candidate) release notes

*26 December 2026. Compared with 8.00.00RC6, the last version released: its firmware as replaced on 24 December at 17:00 (UK time), and its programs zip as replaced on 26 December.*

This is the seventh release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum, or as an issue at https://github.com/UKTailwind/CMM2V1.5/issues.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

**The programs zip was replaced on 27 December** for the Atari ST emulator: when you left it with F12, MMBasic's screen was slow and corrupted as you typed, until you pressed RESET. If you have the zip of 26 December, copy atarist.app from the new one, or the whole atarist folder. **It was replaced again later that day** for ScummVM: Full Throttle's pictures could be scrambled after a video, and in its motorcycle fights the riders stayed at the left of the road. Copy quest/scummvm.app too. Nothing else in the zip has changed but its README, and the firmware has not changed. The SHA-256 checksum of the zip here now begins 36de6170.

8.00.00RC7 brings:

- **PLAY TTS speaks in natural voices**, six of them in five languages, while the program goes on. Without the new files on the SD card it is SAM's voice, as before.
- **More than thirty faults put right**, most of them reported on GitHub by TomSchimana, for this firmware and the PicoMite's. Nine could write over a program's variables, restart the Colour Maximite 2 or stop it: they are listed first under Faults put right.
- **GIT PULL no longer loses a file** when only the capitals of its name have changed, or when the connection breaks. Copy the new git folder of the programs zip to the card.
- **SAVE IMAGE while sound plays** is about 100 times faster, and neither it, SAVE PNG nor COPY disturbs music any more.
- **WEB SCAN before a network is set:** a Generation 3 with its WiFi module on the board can list the networks in range from its first start, and any other board after OPTION RADIO WEB. With Bluetooth on it gives the true signal strengths.
- **The firmware's messages** are no longer drawn over a loadable program's picture, and a PicoMite program on the SD card is refused with a message that says what it is.
- **An Atari ST emulator** in the programs zip. It was added to 8.00.00RC6's zip on 26 December.

**TURTLE's ARCLEFT and ARCRIGHT now turn the way they say.** A program that was written to look right with the old directions must be changed: see What behaves differently.

## Before you update

**From 8.00.00RC6:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC6's, so the file loads as it is, and goes back to 8.00.00RC6 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC6 load: no command has been added, so no token has moved. The loadable programs' services are still version 27: the programs of 8.00.00RC6's zip run as they are.

**OPTION RADIO NONE on a Generation 3 with its module on the board:** give it again after the update if no network is set and you want the WiFi off. 8.00.00RC6 did not save whether NONE was your choice or only the default, and the default is now WEB.

**GIT:** copy the git folder of the new programs zip to the card. The two faults of GIT PULL are in its module, git.mod, and not in the firmware.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00.md, the notes of every 8.00 version): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC7 too.

**Going back to 8.00.00RC6:** write it as you wrote this one, and OPTION DISK LOAD the options file.

## What is new

### PLAY TTS: natural voices

PLAY TTS has been the voice of SAM, the robot of 1982. With the speech module and the voices on the SD card it now speaks with SVOX PicoTTS, the voices Android phones had until 2013: British and American English, German, French, Spanish and Italian.

```
PLAY TTS "The temperature is " + STR$(t) + " degrees."
PLAY TTS VOICE "fr"
PLAY TTS FILE "A:/histoire.txt", Done
```

- **The program goes on** while the text is said. A text given while another is being said waits its turn, and each can call an interrupt when it is over.
- **The text** can be a string, a LONGSTRING or a text file. Tags in it make a pause, spell a word out, or change the speed, pitch or volume of a part.
- **PLAY TTS VOICE** sets the voice, its speed and its pitch.
- **PLAY PAUSE, RESUME, STOP and VOLUME** work as for a WAV file.
- **To install it,** copy the folder tts of the programs zip to the card as A:/tts.
- **It takes about 3.2MB of the memory for variables** once it is used, until PLAY TTS CLOSE, RUN or NEW. On a Generation 1 that is most of it, and there is room only with OPTION COMPILE OFF, which is the default.
- **Without the file A:/tts/tts.mod** PLAY TTS is SAM's, with SAM's parameters. PLAY TTS PHONETIC is always SAM's.
- **HELP PLAY TTS** lists the new forms.

### SAVE IMAGE and SAVE PNG while sound plays

With any sound playing, SAVE IMAGE and SAVE PNG waited for the card after every row: SAVE IMAGE of an 800x600 screen took about 30 seconds instead of a third of a second, and a MOD file played at a quarter of its speed meanwhile. They no longer wait.

A MOD file, PLAY ARRAY, PLAY SAMPLE, PLAY BBC SOUND and MIDI, which play from memory, also go on while the SD card is busy, whatever is using it. A MOD played at half its speed during COPY of a large file.

### WEB SCAN before a network is set

WEB SCAN lists the WiFi networks in range, but it worked only when OPTION WIFI had already been given a network, so it could not be used to find one. It said "WiFi radio not running", even with OPTION RADIO WEB set. The PicoMite never needed a network for it.

- **A Generation 3 with its module on the board (V1.2)** now has OPTION RADIO WEB as its default, so WEB SCAN works from the first start. OPTION RADIO NONE turns the WiFi off, and it stays off.
- **On any other board** give OPTION RADIO WEB (or BOTH) once. OPTION WIFI with a network turns the WiFi on as well, as before.
- **WEB CONNECT** can be used in the same way, with no network set by OPTION WIFI.
- **With the WiFi off** a WEB command stops with "WiFi is off (OPTION RADIO)".

### WEB SCAN with Bluetooth on

With the module's own Bluetooth on (OPTION RADIO BOTH), about half of the signal strengths in a scan were 0. The chip shares its radio between the WiFi and Bluetooth, and now gives all of it to the WiFi while a scan runs, as on the PicoMite. A Bluetooth keyboard or other device waits for that second or so.

### A PicoMite program on the card

The PicoMite's loadable programs and modules have the same names as the Colour Maximite 2's, and an SD card is easily moved from one to the other. RUN now says "This program is for the PicoMite, not the CMM2", and USER LOAD says the same of a module. They said "Not a loadable program" and "is not a module this firmware can load". The next PicoMite release says the same of a Colour Maximite 2 program.

### The firmware's messages and a loadable program's picture

A message from the firmware, such as a USB device being plugged in, was printed on the screen as well as the serial console, across whatever a loadable program was showing. The Orchestra had to run OPTION CONSOLE SERIAL to keep its picture clean. While a program keeps its own messages off the screen, as the emulators and games do, the firmware's now go to the serial console only. The console is as it was when the program ends. The next PicoMite release does the same.

## Faults put right

The number after each is its issue at https://github.com/UKTailwind/CMM2V1.5/issues.

### Those that could spoil memory, or stop or restart the Colour Maximite 2

- **MID$(s$, n) = and LMID(a%(), n) = with no length** wrote the whole of a value too long for the rest of the string, into the variable after it. They stop at the end of the string. (27)
- **EVAL** of a text of more than 253 characters wrote past the end of its memory. It stops with "String too long". The text after a CHR$(0) was lost, and at the prompt the statements after an EVAL could go wrong (PRINT EVAL(a$) : PRINT "next"). (27)
- **MATH AES128 DECRYPT and LONGSTRING AES128 DECRYPT**, CBC and CTR, restarted the Colour Maximite 2 if the input was empty. They stop with an error. (27)
- **MATH V_PRINT and M_PRINT** could restart it with very large numbers. (27)
- **An expression given where a SUB or FUNCTION wants an array** could restart it. It stops with "Expected an array". (28)
- **PLAY TTS with the voice of SAM** (without the speech module, and always with PHONETIC): a long word, such as supercalifragilisticexpialidocious, stopped the Colour Maximite 2 until it was reset. (31)
- **PLAY TTS with SAM** wrote a text of more than 10 seconds over the variables of the program. Both are now spoken to the end. (31)
- **RUN after a program that left the turtle shown** freed memory that could be the new program's. (32)
- **A FUNCTION ... AS FLOAT as the index of an array**, or as the position in MID$ and the like, was not converted: a(two()) = 9 could write to a(0). FUNCTION two!() was right. (28)

### Files and GIT

- **GIT PULL and a name that changed only its capitals** (Readme.txt renamed README.txt on GitHub): the file was fetched and then deleted. A file changed or made on the card was overwritten without a word if GitHub's name for it had other capitals. PULL now renames the file, and treats it as any other: changed on both sides, yours is kept and GitHub's is put beside it. (24)
- **GIT PULL and GIT CLONE when the connection breaks:** the file that was arriving was left empty or cut short, and the next GIT PUSH would have sent it. The old file now stays until the new one is complete and its hash is right. (24)

### Drawing

- **TURTLE ARCLEFT** turned right, and ARCRIGHT went backwards and turned left. Each does what its name says, forwards, and so does ARC with a negative angle, which went backwards. (32)
- **A turtle that is shown** took away part of what was drawn under it. It no longer does. It may also leave the screen, where the program stopped with "Not enough memory for -39336 bytes", and POP turns it back as well as moving it. (32)
- **BOX and RBOX with arrays and no fill given** filled every box with black. They leave the inside alone, as one box does and as the manual says. RBOX with arrays and no radius given takes 10, and not 1. (33)
- **IMAGE ROTATE** left out the last row and column, even with an angle of 0. A quarter turn lost other edge pixels too, and changed a few colours by a level. The copy is now exact at 0, 90, 180 and 270 degrees. (25)
- **CTRLVAL of a caption with ~ in it** erased only the first line of the old text. It erases every line. (32)

### Numbers, strings and arrays

- **With OPTION BASE 1,** SORT with a start position left out the last element, and with a count of 1 sorted two; the last bytes of a LONGSTRING were refused by LONGSTRING SETBYTE and LGETBYTE; and LINPUT refused to read 0 bytes and the last byte of a full array. With OPTION BASE 0 LONGSTRING SETBYTE refused the last byte too. (29)
- **MATH ADD, SCALE, POWER, SHIFT and INTERPOLATE** evaluated their number twice, so a FUNCTION given there ran twice. MATH ADD did it with strings too, and added the text of the second time. (30, 34)
- **MATH SENSORFUSION MAHONY** turned short: 89.0 degrees for 89.8 in steps of 100 ms. **MADGWICK** lost the turn altogether while the board was exactly level. (30)
- **STR$ with places after the point, and MATH V_PRINT and M_PRINT,** showed a wrong number from 2^63 (9.2E18) on: STR$(1E20, 1, 2) gave -1.00. It gives 1.00e+20. (30)

### Input and sound

- **INPUT with an expression as its prompt** (INPUT "A" + "B", x$) printed the program's text between the first quote and the last. It prints the result, as LINE INPUT does. (25)
- **A PS/2 mouse** of which one byte was missed whole, as can happen while the Colour Maximite 2 is busy, went on out of step for the next few packets: the pointer jumped, and buttons were pressed that nobody had touched. Now only the packet with the missing byte is lost. (26)
- **PLAY OPL with a DRO file of version 0.1** took a recording made for an OPL3 as one for two OPL2 chips, and the other way round. (25)
- **PLAY MIDI, PLAY MIDIFILE and controller 121** (Reset All Controllers) sent with the pedal down: the notes the pedal was holding never ended. (25)

## What behaves differently

- **TURTLE ARCLEFT, ARCRIGHT, and ARC with a negative angle** draw another picture than before. A program that was written to look right with the old directions must be changed.
- **BOX and RBOX with arrays and no fill** no longer paint the inside black. A program that relied on that must give the fill, 0. RBOX's corners are rounder, as its default radius is 10.
- **PLAY TTS with A:/tts/tts.mod on the card** does not take SAM's speed, pitch, mouth and throat: a program that gives them stops with an error. Rename or delete tts.mod to run such a program with SAM's voice.
- **MID$(s$, n) = and LMID(a%(), n) = with no length** cut a value that is too long, where it ran over the end.
- **A Generation 3 with its module on the board and no network set** starts its WiFi. This takes 128KB of the memory for variables and makes the start about 0.8 seconds longer. OPTION RADIO NONE gives both back.
- **OPTION RADIO WEB or BOTH with no network set** now starts the WiFi on every board. It takes the 128KB, and on a Generation 1 or 2 with the plug-in module also pins 32, 33, 38 and 40 and SPI2.
- **OPTION WIFI "", ""** still turns the WiFi off, except on a Generation 3 with its module on the board. There it forgets the network and leaves the WiFi on.
- **OPTION LIST** on a Generation 3 with its module on the board shows OPTION RADIO NONE, and no longer shows OPTION RADIO WEB, as WEB is the default.
- **Loadable programs that use the network** find the WiFi on but not joined, on such a Generation 3 with no network set. curl waits 15 seconds before it says "Wi-Fi not joined".

## Structural changes

For those who build the firmware or study its source:

- **PLAY TTS** is Src/TTS.c, with a loader slot of its own (LOADER_MOD_TTS). Its module is apps/tts, whose functions are in Inc/ttsmod.h, and it is played as a loadable program's stream is (LoaderSound). apps/tts/make.py fetches PicoTTS and its voices, which are not in the repository.
- **AudioCardWait** (Src/Audio.c) is called by both SD card drivers as they wait, and refills the sounds that are made from memory.
- **The radio** starts whenever the WiFi half of OPTION RADIO is on, whether or not a network is set. RADIO_NONE_SET in Option.Radio says that NONE was given, and was not only the default.
- **HELP's newer texts** are in the network's part of the flash (.net.help), as bank 2's first part is full.
- **New golden tests** in tests/cmm2: boxarray, funindex, imgrotate, inputprompt, math30, mathadd, optbase1, pastend, samlong and turtlearc.
- **Unchanged:** the tokens (image format 7), the options (layout 9) and the loadable programs' services (version 27).

## The programs

CMM2_Programs_8.00.00RC7.zip is 8.00.00RC6's zip, as last replaced on 26 December, with:

- **tts** (new): the module and the six voices for PLAY TTS, and tts.app, a program that says what you type, reads a text file out, or writes the speech to a WAV file.
- **git:** a new git.mod, which GIT PULL's two corrections are in.
- **atarist:** a new atarist.app (27 December). The emulator left the memory of MMBasic's screen cached when it ended, so what was drawn at the prompt reached the display late and in pieces until a reset. The emulator in 8.00.00RC6's zip of 26 December has the same fault. It was found on a Generation 2 and a Generation 3 by a user, and the correction was tried on a Generation 3.
- **quest:** a new scummvm.app (27 December). Once Full Throttle had played a video, the scene after it could be scrambled, as the car park is at the end of the opening, and in the motorcycle fights both riders stayed at the left of the road, whichever way they were steered. 8.00.00RC6's zip and earlier ones have the same fault. It was found by a user on the PicoMite, whose ScummVM is the same, and the correction was tried there and not on a Colour Maximite 2.
- **README.txt and GETTING_STARTED.txt** for this version.

If your copy of 8.00.00RC6's zip is from before 26 December, these are new to you as well:

- **atarist:** an Atari ST with its sound, at its own speed, for the Generation 2 and the Generation 3. Its colour screen is 720 x 576 at 50 Hz, with the ST's border, so games made for 50 Hz move smoothly; -60 shows it in 640 x 480 at 60 Hz. It has 1 MB, or 512 KB, 2 MB or 4 MB. It reads .st, .msa, .stx, .dim and .img disks, and a folder of the SD card can be its hard disk. EmuTOS, a free operating system for the ST, comes with it. Atari's own TOS and the ST's software do not: the App User Guide says which TOS to use, and where to look for them.
- **amiga:** the sky in F17 Challenge is in its right place. It was 12 pixels to the left.

The other programs have not changed.

## Tested

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) has been run with this firmware on all three generations. The network's modules (curl, GIT, TFTP and the WEB client) were included each time.

- **Generation 1** (400MHz) with a USB Wi-Fi adapter: 87 modules, 2,169 checks passed and none failed, 7 skipped.
- **Generation 2** (480MHz) with a USB Wi-Fi adapter: 87 modules, 2,171 checks passed and none failed, 5 skipped.
- **Generation 3 V1.2** with its own WiFi module: 87 modules, 2,171 checks passed and none failed, 5 skipped.

Four of the skipped checks need wires that this bench does not have, and one is the neural network module, whose pictures were not on the SD card that all three used. The other two on the Generation 1 want blocks of 1MB and 2MB at once, and it had no room for both with OPTION COMPILE ON.

On the Generation 3 the suite was run three times, and the last two gave that result. In the first the WiFi stopped part of the way through, so the four network modules failed; the others passed. See Known problems.

What follows was tried on the same Generation 3, unless it says otherwise.

**The faults on GitHub** (issues 24 to 34) were each seen on that board before the change and were gone after it, but for two: the turtle's memory at RUN, which was found by reading and did no harm that could be seen, and the sound of the DRO files and controller 121, which was checked by reading the player's state and not by ear. The new tests in tests/cmm2 make about 200 checks between them, and all pass, on the Generation 1 and the Generation 2 as well.

**The regression:** 105 of the programs in tests/cmm2, all but the 24 that change the video mode. 100 gave the answers expected of them. Three differ only in what the board reports of itself (its version, its options and its video mode), and one needs a USB flash drive. The last, locals.bas, calls itself 20 deep and runs out of stack at 17, as it does with 8.00.00RC6. All but the two chess programs were run just before the version number was raised; those two, the new tests and six others were run with the release's own file. On the Generation 2 the first 26 of the 105 were run with it as well, before the board was disconnected from the PC, and all gave the expected answers. The regression was not run on the Generation 1.

**GIT PULL** was tried with `apps/git/test/pull.bas`, which reads GitHub's replies from the card and breaks off a transfer: 20 checks, all passed. It has not been tried with GitHub itself.

**The PS/2 mouse** was moved by hand for 70 seconds, with 1 byte in 40 lost on purpose by a test build, the old rule and the new one by turns. The old one gave 388 wrong packets of 1,416, 295 of them with wrong buttons, and the new one none of 1,540. Slower mice, whose bytes are up to 2.8 ms apart, were tried in a simulation on a PC only.

**PLAY TTS** passed the 28 checks of `apps/tts/test/playtts.bas`. They cover texts in turn in two voices, the interrupts, PLAY STOP, PAUSE and RESUME, a LONGSTRING, a file, wrong parameters, and SAM with and without the module. The six voices' test sentences gave the same files on the board as on a PC. While it spoke BASIC ran at 79% of its speed and was never held up for more than 2.5 ms. The speech had no gaps beside file reads and writes, COPY, SORT, an SQL query, drawing, SAVE IMAGE, SAVE PNG, PAUSE and two busy threads. The sound was measured and not judged by ear, and it has not been tried over HDMI or Bluetooth. On the Generation 1, with OPTION COMPILE OFF, it passed 26 checks: the other two use the SQL module, which does not fit beside it there. BASIC ran at 74% of its speed. On the Generation 2 it passed all 28, and BASIC ran at 78%.

**SAM** was also run on a PC with 3,017 texts: 924 hung it and 282 crashed it before the change, and none after. Those that were right before gave the same samples.

**SAVE IMAGE and SAVE PNG with sound** were run again and again while a WAV, MP3, FLAC and MOD file, a tone and PLAY TTS played. SAVE IMAGE was tried in 8 and 16-bit colour, SAVE PNG in 8-bit (and in 16-bit with PLAY TTS alone). The sounds kept their speed, and each picture was the same as one saved in silence. A MOD file kept its speed during COPY as well, and the copy was right. The board's card is on SPI. The same change for a card on SDIO has not been tried.

**WEB SCAN with no network set** was tried on a Generation 3 V1.2: from the first start, after a restart, into an array, with OPTION RADIO NONE, WEB, BLUETOOTH and BOTH, and after OPTION WIFI "", "". With the USB Wi-Fi adapter WEB SCAN has been tried only with a network set, on the Generation 1 and the Generation 2.

**WEB SCAN with Bluetooth on** was run eight times on that board before the change and eight times after: 12 of 22 signal strengths were 0 before, and none of 25 after. The radio went back to being shared after a scan, after Ctrl-C in the middle of one, and after one stopped by "Array too small". Not tried: a Bluetooth device in use during a scan, and a scan stopped by another thread of the program.

**The PicoMite's programs** orchestra.app and zip.app, and its module nn.mod, were refused with the new message.

**The firmware's messages during a loadable program** were tried on a PC, with every setting of OPTION CONSOLE, and not on a board.

## Known problems

- **A Generation 3 that does not find the module on its board** as it starts says "No module on this board: OPTION RADIO NONE" and saves that. If the module is there and only missed one start, OPTION RADIO WEB turns it on again, or OPTION WIFI with a network.
- **PLAY TTS on a Generation 1 needs OPTION COMPILE OFF,** which is the default. With it ON the compiler has 1MB of the memory, and PLAY TTS stops with "A:/tts/tts.mod needs 3072 KB of the heap". The SQL command's module does not fit beside it either way.
- **The USB Wi-Fi adapter** has been restarted by its own watchdog, but not pulled out and put back while in use. A static address (OPTION WIFI with an IP address) has not been tried with it, nor WEB TLS CA with a large bundle such as cacert.pem.
- **WEB TCP CLIENT STREAM** overwrites the oldest data that the program has not read when its buffer is full, and the network does not wait for the program. With the module of a Generation 3 at full speed, a 64KB buffer lost data on downloads of 2MB, and a 512KB buffer did not. This is as it has always been, and as on the PicoMite.
- **The USB Bluetooth dongle** has been tried only on a Generation 2 and a Generation 3, and only with the TP-Link UB500: not with a Classic keyboard, a mouse, a game controller or a serial device.
- **The four new emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial, and they have not been run on a Generation 2. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **After OPTION DISK LOAD's restart the WiFi sometimes did not join** with 8.00.00RC5. Since 8.00.00RC6 a join that fails is tried again by itself, but the cause was not found.
- **The WiFi can stop until a restart.** The network goes dead, though MM.INFO(IP ADDRESS) still gives the address, and a restart (CPU RESTART) brings it back. It happened twice with the plug-in module of one Generation 2 on 11 December, each time after the test bench's USB power had been tripped, and programs ran more slowly too. It happened once on 26 December with a Generation 3 V1.2's own module, during the conformance suite: WEB SCAN then found no networks, and MM.INFO(TCPIP STATUS) still said 3. The cause was not found. It did not happen again in two more complete runs.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some tearing of the picture remains while a page loads, some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **roms.bas and the Acorn Electron:** the site its ROMs come from (elkulator.acornelectron.co.uk) did not answer on 26 December 2026. If roms.bas cannot fetch them, try again another day. The other sites it uses answered.
- **Hexen** has been played only in its demo version.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms. Loading and saving pictures and copying files no longer do this. SPRITE LOADBMP did a little with 8.00.00RC6, and has not been timed again.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **An I2C or Bluetooth mouse** has been checked only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

## The manuals

- **The User Manual:** PLAY TTS in the command listing, and a section Speech in the chapter Sound Output. WEB SCAN before a network is set (Finding the WiFi Networks, in the chapter WiFi and Internet Functions), OPTION RADIO's default on a Generation 3, OPTION WIFI "", "", what the WiFi takes when it is on, and WEB SCAN with Bluetooth on. What GIT PULL does with a name whose capitals have changed. The lists of the programs that come with the firmware (the Introduction, Loadable Programs and Appendix O) have the Atari ST emulator and the speech program and module.
- **The App User Guide:** a new chapter, Text to Speech. The one on the Atari ST came with 8.00.00RC6's zip of 26 December.
- **The App User Guide and Colour Maximite 2 Loadable Programs:** the message for a PicoMite program or module, and in the second con_screen, which keeps the firmware's messages off the screen too.
- **Colour Maximite 2 C Compiler:** the programs zip's new name only.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide, the Stepper reference and The Maximite Orchestra's manual** are unchanged.

## Licences

The firmware's own licence (LICENSE) is unchanged, and no third-party component has been added to the firmware. In the programs zip, PicoTTS and its voices are under the Apache License 2.0 (SVOX AG).
