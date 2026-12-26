# Colour Maximite 2: MMBasic 8.00.00RC7, the seventh release candidate of version 8

**https://github.com/UKTailwind/CMM2V1.5/releases/tag/v8.00.00RC7**

The seventh release candidate of version 8 of MMBasic for the Colour Maximite 2 is on GitHub. It is the latest release, and takes over from 8.00.00RC6. One firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

## What is new since 8.00.00RC6

- **PLAY TTS speaks in natural voices.** There are six: British and American English, German, French, Spanish and Italian. Your program goes on while the text is said, and it can read out a text file. Copy the **tts** folder of the new programs zip to the root of the SD card to have them. Without it PLAY TTS is the robot's voice, as before.
- **Saving a picture while sound plays is about 100 times faster.** SAVE IMAGE of an 800x600 screen took half a minute with music playing, and now takes a fraction of a second. SAVE IMAGE, SAVE PNG and COPY no longer slow a MOD file down either.
- **WEB SCAN lists the WiFi networks before you have set one,** so you can use it to find yours. A Generation 3 with its WiFi module on the board does it from the first start. On any other board give OPTION RADIO WEB first.
- **The firmware's messages,** such as a USB device being plugged in, are no longer drawn over a game's or an emulator's picture.
- **A PicoMite program on the SD card** is refused with a message that says what it is.

Two lines are enough to hear it:

```
PLAY TTS VOICE "fr"
PLAY TTS "Bonjour tout le monde."
```

## Fixed

More than thirty faults have been put right. Most of them were reported on GitHub by TomSchimana, who has my thanks. The ones that matter most:

- **Nine that could write over a program's variables, or stop or restart the Colour Maximite 2.** They were in MID$( ) = and LMID( ) = with no length, EVAL with a very long text, AES128 DECRYPT with an empty input, MATH V_PRINT and M_PRINT, the robot's voice with a long word or a long text, and a few more.
- **GIT PULL could lose a file** when only the capitals of its name had changed, or when the connection broke. Copy the **git** folder of the new programs zip to the card: the correction is there and not in the firmware.
- **SORT, LONGSTRING and LINPUT with OPTION BASE 1** left out or refused the last element or byte.
- **IMAGE ROTATE** lost the last row and column. It is now exact at 0, 90, 180 and 270 degrees.
- **A PS/2 mouse** no longer jumps, or presses buttons by itself, after a byte is missed.

## What to watch for

- **TURTLE ARCLEFT and ARCRIGHT now turn the way they say.** ARCLEFT turned right, and ARCRIGHT went backwards. If you wrote a program to look right with the old directions, change it.
- **BOX and RBOX with arrays and no fill** no longer paint the inside black. Give 0 as the fill if you want that.
- **PLAY TTS with the new voices** does not take the robot's speed, pitch, mouth and throat. A program that gives them stops with an error: use PLAY TTS VOICE, or rename A:/tts/tts.mod to have the robot back.
- **On a Generation 1 the new voices need OPTION COMPILE OFF,** which is the default.
- **A Generation 3 with its WiFi module on the board** now starts the WiFi even when no network is set, which takes 128KB of memory. OPTION RADIO NONE turns it off. If you had given that before, give it again after the update.

## The programs zip

New: **tts**, with the voices and a program that says what you type. Changed: **git**. If your copy of RC6's zip is from before 26 December, **atarist** (the Atari ST emulator) and **amiga** (the sky in F17 Challenge) are new to you too. Nothing else has changed.

## Before you update

Save the options first, and the program in memory to the SD card:

```
OPTION DISK SAVE "A:/myoptions"
```

Write the firmware, then:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved under RC6 loads into RC7 as it is, and the flash library comes back with it. The console runs at 115200 baud until the options are loaded. Coming from version 7, read "Before you update" in 8.00.00b1's notes (in Release_Notes_8.00.00RC7_full.md) first.

## Tested

The conformance suite passed on a Generation 1, a Generation 2 and a Generation 3, with more than 2,160 checks on each and no failures. The new voices were run on all three as well, but they have been measured and not judged by ear, and have not been tried over HDMI or Bluetooth, so please tell me how they sound.

One thing to look out for: during the tests the WiFi of a Generation 3 stopped once until the board was restarted. It did not happen again and I have not found the cause. If you see it, please say so.

The full release notes are in the next post and on GitHub, with every fault that was put right, how it was tested and the known problems. Please report problems here, or as an issue at https://github.com/UKTailwind/CMM2V1.5/issues.
