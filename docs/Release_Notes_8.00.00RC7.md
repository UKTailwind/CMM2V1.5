# Colour Maximite 2: MMBasic 8.00.00RC7 (release candidate) release notes

*Draft: 8.00.00RC7 has not been released. This is what has changed since 8.00.00RC6, as its firmware was replaced on 24 December 2026 at 17:00 (UK time).*

8.00.00RC7 brings:

- **SAVE IMAGE while sound plays** is about 100 times faster, and neither it nor SAVE PNG disturbs the sound.
- **WEB SCAN before a network is set:** a Generation 3 with its WiFi module on the board can list the networks in range from its first start, and any other board after OPTION RADIO WEB.
- **WEB SCAN with Bluetooth on** gives the true signal strengths.
- **A PicoMite program** on the SD card is refused with a message that says what it is.
- **The firmware's messages** are no longer drawn over a loadable program's picture.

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

## What behaves differently

- **A Generation 3 with its module on the board and no network set** starts its WiFi. This takes 128KB of the memory for variables and makes the start about 0.8 seconds longer. OPTION RADIO NONE gives both back.
- **OPTION RADIO WEB or BOTH with no network set** now starts the WiFi on every board. It takes the 128KB, and on a Generation 1 or 2 with the plug-in module also pins 32, 33, 38 and 40 and SPI2.
- **OPTION WIFI "", ""** still turns the WiFi off, except on a Generation 3 with its module on the board. There it forgets the network and leaves the WiFi on.
- **OPTION LIST** on a Generation 3 with its module on the board shows OPTION RADIO NONE, and no longer shows OPTION RADIO WEB, as WEB is the default.
- **Loadable programs that use the network** find the WiFi on but not joined, on such a Generation 3 with no network set. curl waits 15 seconds before it says "Wi-Fi not joined".

## Tested

**WEB SCAN with no network set** was tried on a Generation 3 V1.2: from the first start, after a restart, into an array, with OPTION RADIO NONE, WEB, BLUETOOTH and BOTH, and after OPTION WIFI "", "". It has not been tried on a Generation 1 or 2, or with the USB Wi-Fi adapter.

**WEB SCAN with Bluetooth on** was run eight times on that board before the change and eight times after: 12 of 22 signal strengths were 0 before, and none of 25 after. The radio went back to being shared after a scan, after Ctrl-C in the middle of one, and after one stopped by "Array too small". Not tried: a Bluetooth device in use during a scan, and a scan stopped by another thread of the program.

**The PicoMite's programs** orchestra.app and zip.app, and its module nn.mod, were refused with the new message on a Generation 3.

The conformance suite has not been run with this firmware yet.

## Known problems

- **A Generation 3 that does not find the module on its board** as it starts says "No module on this board: OPTION RADIO NONE" and saves that. If the module is there and only missed one start, OPTION RADIO WEB turns it on again, or OPTION WIFI with a network.
- The known problems of 8.00.00RC6 remain.

## The manuals

- **The User Manual:** WEB SCAN before a network is set (Finding the WiFi Networks, in the chapter WiFi and Internet Functions), OPTION RADIO's default on a Generation 3, OPTION WIFI "", "", what the WiFi takes when it is on, and WEB SCAN with Bluetooth on.
- **The App User Guide and Colour Maximite 2 Loadable Programs:** the message for a PicoMite program or module.
