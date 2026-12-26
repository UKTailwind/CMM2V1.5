# Colour Maximite 2: MMBasic 8.00.00RC7 (release candidate) release notes

*Draft: 8.00.00RC7 has not been released. This is what has changed since 8.00.00RC6, as its firmware was replaced on 24 December 2026 at 17:00 (UK time).*

8.00.00RC7 brings:

- **PLAY TTS speaks in natural voices**, six of them in five languages, while the program goes on. Without the new files on the SD card it is SAM's voice, as before.
- **SAVE IMAGE while sound plays** is about 100 times faster, and neither it nor SAVE PNG disturbs the sound.
- **WEB SCAN before a network is set:** a Generation 3 with its WiFi module on the board can list the networks in range from its first start, and any other board after OPTION RADIO WEB.
- **WEB SCAN with Bluetooth on** gives the true signal strengths.
- **A PicoMite program** on the SD card is refused with a message that says what it is.
- **The firmware's messages** are no longer drawn over a loadable program's picture.
- **Faults put right** that users reported, listed below. For GIT PULL's, copy the new git folder of the programs zip to the card.

## Before you update

**From 8.00.00RC6:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

**OPTION RADIO NONE on a Generation 3 with its module on the board:** give it again after the update if no network is set and you want the WiFi off. 8.00.00RC6 did not save whether NONE was your choice or only the default, and the default is now WEB.

## What is new

### PLAY TTS: natural voices

PLAY TTS has been the voice of SAM, the robot of 1982. With the speech module and the voices on the SD card it now speaks with SVOX PicoTTS, the voices Android phones had until 2013: British and American English, German, French, Spanish and Italian.

```
PLAY TTS "The temperature is " + STR$(t) + " degrees."
PLAY TTS VOICE "fr"
PLAY TTS FILE "A:/histoire.txt", Done
```

- **The program goes on** while the text is said. A text given while another is being said waits its turn, and each can call an interrupt when it is over.
- **The text** can be a string, a LONGSTRING or a text file.
- **PLAY TTS VOICE** sets the voice, its speed and its pitch.
- **PLAY PAUSE, RESUME, STOP and VOLUME** work as for a WAV file.
- **To install it,** copy the folder tts of the programs zip to the card as A:/tts.
- **It takes about 3.2MB of the memory for variables** once it is used, until PLAY TTS CLOSE, RUN or NEW.
- **Without the file A:/tts/tts.mod** PLAY TTS is SAM's, with SAM's parameters. PLAY TTS PHONETIC is always SAM's.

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

### Faults put right

- **GIT PULL and a name that changed only its capitals** (Readme.txt renamed README.txt on GitHub): the file was fetched and then deleted. A file changed or made on the card was overwritten without a word if GitHub's name for it had other capitals. PULL now renames the file, and treats it as any other: changed on both sides, yours is kept and GitHub's is put beside it.
- **GIT PULL and GIT CLONE when the connection breaks:** the file that was arriving was left empty or cut short, and the next GIT PUSH would have sent it. The old file now stays until the new one is complete and its hash is right.

- **INPUT with an expression as its prompt** (INPUT "A" + "B", x$) printed the program's text between the first quote and the last. It prints the result, as LINE INPUT does.
- **IMAGE ROTATE** left out the last row and column, even with an angle of 0. A quarter turn lost other edge pixels too, and changed a few colours by a level. The copy is now exact at 0, 90, 180 and 270 degrees.
- **PLAY OPL with a DRO file of version 0.1** took a recording made for an OPL3 as one for two OPL2 chips, and the other way round.
- **PLAY MIDI, PLAY MIDIFILE and controller 121** (Reset All Controllers) sent with the pedal down: the notes the pedal was holding never ended.

- **EVAL:** the text after a CHR$(0) was lost, and at the prompt the statements after an EVAL could go wrong (PRINT EVAL(a$) : PRINT "next"). A text of more than 253 characters now stops with "String too long".
- **MID$(s$, n) = and LMID(a%(), n) = with no length** wrote the whole of a value too long for the rest of the string, into the variable after it. They stop at the end of the string.
- **MATH AES128 DECRYPT and LONGSTRING AES128 DECRYPT**, CBC and CTR, restarted the CMM2 if the input was empty. They stop with an error.
- **MATH V_PRINT and M_PRINT** could restart the CMM2 with very large numbers.

- **A FUNCTION ... AS FLOAT as the index of an array** or the position in MID$ and the like was not converted: a(two()) = 9 could write to a(0). FUNCTION two!() was right.
- **An expression given where a SUB or FUNCTION wants an array** could restart the CMM2. It stops with "Expected an array".

- **With OPTION BASE 1:** SORT with a start position left out the last element, and with a count of 1 sorted 2; the last bytes of a LONGSTRING were refused by LONGSTRING SETBYTE and LGETBYTE; LINPUT refused to read 0 bytes and the last byte of a full array. With OPTION BASE 0 SETBYTE refused the last byte too.

- **MATH SENSORFUSION MAHONY** turned short: 89.0 degrees for 89.8 in steps of 100 ms. **MADGWICK** lost the turn altogether while the board was exactly level.
- **MATH SCALE, POWER, SHIFT and INTERPOLATE** evaluated their number twice, so a FUNCTION given there ran twice.
- **STR$ with places after the point, and MATH V_PRINT and M_PRINT,** showed a wrong number from 2^63 (9.2E18) on: STR$(1E20, 1, 2) gave -1.00. It gives 1.00e+20.

- **PLAY TTS with the voice of SAM** (without the speech module, and always with PHONETIC): a long word, such as supercalifragilisticexpialidocious, stopped the CMM2 until it was reset. A text of more than 10 seconds was written over the variables of the program. Both are spoken to the end.

- **TURTLE ARCLEFT** turned right, and ARCRIGHT went backwards and turned left. Each does what its name says, forwards, and so does ARC with a negative angle, which went backwards. A turtle that is shown no longer takes away part of what is drawn under it, and it may leave the screen: the program stopped with "Not enough memory for -39336 bytes". POP turns the shown turtle back as well. RUN after a program that left the turtle shown forgets what it stood on, which was freed from the new program's memory (issue 32).

- **CTRLVAL of a caption with ~ in it** erased only the first line of the old text. It erases every line (issue 32).
- **BOX and RBOX with arrays and no fill given** filled every box with black. They leave the inside alone, as one box does and as the manual says. RBOX with arrays and no radius given takes 10, and not 1 (issue 33).
- **MATH ADD** evaluated its value twice, so a function in it was called twice, and with strings the text of the second call was added (issue 34).
- **A PS/2 mouse** of which one byte was missed whole, as can happen while the CMM2 is busy, went on out of step for the next few packets: the pointer jumped and buttons were pressed that nobody had touched. Now only the packet with the missing byte is lost (issue 26).

## What behaves differently

- **PLAY TTS with A:/tts/tts.mod on the card** does not take SAM's speed, pitch, mouth and throat: a program that gives them stops with an error. Rename or delete tts.mod to run such a program with SAM's voice.
- **A Generation 3 with its module on the board and no network set** starts its WiFi. This takes 128KB of the memory for variables and makes the start about 0.8 seconds longer. OPTION RADIO NONE gives both back.
- **OPTION RADIO WEB or BOTH with no network set** now starts the WiFi on every board. It takes the 128KB, and on a Generation 1 or 2 with the plug-in module also pins 32, 33, 38 and 40 and SPI2.
- **OPTION WIFI "", ""** still turns the WiFi off, except on a Generation 3 with its module on the board. There it forgets the network and leaves the WiFi on.
- **OPTION LIST** on a Generation 3 with its module on the board shows OPTION RADIO NONE, and no longer shows OPTION RADIO WEB, as WEB is the default.
- **Loadable programs that use the network** find the WiFi on but not joined, on such a Generation 3 with no network set. curl waits 15 seconds before it says "Wi-Fi not joined".
- **TURTLE ARCLEFT, ARCRIGHT, and ARC with a negative angle** draw another picture than before (see *Faults put right*). A program that was written to look right with the old directions must be changed.

## Tested

**PLAY TTS** was tried on a Generation 3 with `apps/tts/test/playtts.bas`: 28 checks, all passed. They cover texts in turn in two voices, the interrupts, PLAY STOP, PAUSE and RESUME, a LONGSTRING, a file, wrong parameters, and SAM with and without the module. The six voices' test sentences gave the same files on the board as on a PC.

While it spoke BASIC ran at 79% of its speed and was never held up for more than 2.5 ms. The speech had no gaps beside file reads and writes, COPY, SORT, an SQL query, drawing, SAVE IMAGE, SAVE PNG, PAUSE and two busy threads. The sound was measured and not judged by ear. It has not been tried on a Generation 1 or 2.

**SAVE IMAGE and SAVE PNG with sound** were run again and again on that board while a WAV, MP3, FLAC and MOD file, a tone and PLAY TTS played. SAVE IMAGE was tried in 8 and 16-bit colour, SAVE PNG in 8-bit (and in 16-bit with PLAY TTS alone). The sounds kept their speed, and each picture was the same as one saved in silence. A MOD file kept its speed during COPY as well, and the copy was right. The board's card is on SPI. The same change for a card on SDIO has not been tried.

**WEB SCAN with no network set** was tried on a Generation 3 V1.2: from the first start, after a restart, into an array, with OPTION RADIO NONE, WEB, BLUETOOTH and BOTH, and after OPTION WIFI "", "". It has not been tried on a Generation 1 or 2, or with the USB Wi-Fi adapter.

**WEB SCAN with Bluetooth on** was run eight times on that board before the change and eight times after: 12 of 22 signal strengths were 0 before, and none of 25 after. The radio went back to being shared after a scan, after Ctrl-C in the middle of one, and after one stopped by "Array too small". Not tried: a Bluetooth device in use during a scan, and a scan stopped by another thread of the program.

**The PicoMite's programs** orchestra.app and zip.app, and its module nn.mod, were refused with the new message on a Generation 3.

**GIT PULL** was tried on a Generation 3 with `apps/git/test/pull.bas`, which reads GitHub's replies from the card and breaks off a transfer: 20 checks, all passed. Not tried with GitHub itself.

**INPUT, IMAGE ROTATE, the DRO files and controller 121** were seen to be wrong on that board before the change and right after it. The sound was checked by reading the player's state, not by ear.

**EVAL, MID$, LMID, AES128 DECRYPT and MATH V_PRINT** have a new test, `tests/cmm2/pastend.bas`: 18 checks, all passed on a Generation 3. The empty input and a number of 1.5E300 restarted that board before the change.

**AS FLOAT as an index and an expression for an array** have a new test, `tests/cmm2/funindex.bas`, right on a Generation 3. The expression restarted that board before the change.

**OPTION BASE 0 and 1 with SORT, LONGSTRING SETBYTE, LGETBYTE and LINPUT** have a new test, `tests/cmm2/optbase1.bas`: 56 checks, all passed on a Generation 3.

**MATH and STR$** have a new test, `tests/cmm2/math30.bas`: 30 checks, all passed on a Generation 3. 16 of them failed before the change.

**PLAY TTS PHONETIC** has a new test, `tests/cmm2/samlong.bas`: 18 checks, all passed on a Generation 3. SAM was also run on a PC with 3,017 texts: 924 hung it before the change and none after, and those that were right before gave the same samples.

**TURTLE** has a new test, `tests/cmm2/turtlearc.bas`: 38 checks, all passed on a Generation 3. 30 of them failed before the change. The caption was checked by its pixels.

**BOX and RBOX with arrays** have a new test, `tests/cmm2/boxarray.bas`: 18 checks, all passed on a Generation 3. 13 of them failed before the change.

**MATH ADD** has a new test, `tests/cmm2/mathadd.bas`: 12 checks, all passed on a Generation 3. 7 of them failed before the change.

**The PS/2 mouse** was moved by hand on a Generation 3 for 70 seconds, with 1 byte in 40 lost on purpose by a test build, the old rule and the new one by turns. The old one gave 388 wrong packets of 1,416, 295 of them with wrong buttons, and the new one none of 1,540. Slower mice, whose bytes are up to 2.8 ms apart, were tried in a simulation on a PC only.

The conformance suite has not been run with this firmware yet.

## Known problems

- **A Generation 3 that does not find the module on its board** as it starts says "No module on this board: OPTION RADIO NONE" and saves that. If the module is there and only missed one start, OPTION RADIO WEB turns it on again, or OPTION WIFI with a network.
- The known problems of 8.00.00RC6 remain.

## The manuals

- **The User Manual:** PLAY TTS in the command listing, and a section Speech in the chapter Sound Output.
- **The User Manual:** WEB SCAN before a network is set (Finding the WiFi Networks, in the chapter WiFi and Internet Functions), OPTION RADIO's default on a Generation 3, OPTION WIFI "", "", what the WiFi takes when it is on, and WEB SCAN with Bluetooth on.
- **The App User Guide and Colour Maximite 2 Loadable Programs:** the message for a PicoMite program or module.
