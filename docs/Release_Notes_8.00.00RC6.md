# Colour Maximite 2: MMBasic 8.00.00RC6 (release candidate) release notes

*24 December 2026. Compared with 8.00.00RC5, the last version released (its programs zip as replaced on 22 December).*

This is the sixth release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

**The firmware has been replaced twice, on 24 December,** and all three files say 8.00.00RC6. If you downloaded CMM2_MMBasic_8.00.00RC6.bin before 17:15 (UK time) on that day, download it again. The SHA-256 checksum of the file here now begins 7739e81e.

- **The second** (from 13:13, 313853cc) stopped a picture opened from the file manager closing again at once, as it did in the first (aa720b9d).
- **The third** (from 17:00, 7739e81e) keeps music playing while a picture loads, has a new LOAD GIF, and opens GIF files from the file manager. The User Manual was replaced with it.

**The programs zip and the App User Guide were replaced on 26 December.** The zip has a new program, an Atari ST emulator for the Generation 2 and the Generation 3, and a correction to the Amiga emulator (see The programs). **They were replaced again that afternoon:** the Atari ST is now shown at 50 Hz, and can have up to 4 MB, so if you took the zip that morning, download it again. The firmware has not changed since 24 December.

8.00.00RC6 brings:

- **A start-up that does not wait for the WiFi.** The command prompt, or the program that OPTION AUTORUN starts, is there at once, and the network is joined in the background for as long as it takes. If a program of yours restarts the Colour Maximite 2 when it has no address, read Before you update.
- **Secure connections that open several times faster** with the WiFi module: about half a second or less, where they took three seconds.
- **FIELD$ splits words:** a space can be a delimiter.
- **The file manager asks before it replaces a file,** and comes back to the file it was on.
- **Pictures:** music goes on while one loads. LOAD GIF has a new decoder, which a damaged file does not hang, and the file manager opens GIF files, animations included.
- **Fixes:** a crash with a USB Wi-Fi adapter, a Bluetooth dongle and OPTION RADIO BOTH; long lines that overran the memory when they were listed; WEB SCAN beside a Bluetooth dongle; INPUT$, PULSIN and SPRITE( with a function among their arguments.
- **The internet radio** starts with a station playing, joins a station again when it drops, and dims its screen.

## Before you update

**From 8.00.00RC5:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC5's, so the file loads as it is, and goes back to 8.00.00RC5 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC5 load: no command has been added, so no token has moved. The loadable programs' services are still version 27: the programs of 8.00.00RC5's zip run as they are.

**Take a CPU RESTART loop out of a program that starts by itself.** The User Manual used to suggest this for a program started by OPTION AUTORUN:

```
TIMER = 0
DO WHILE MM.INFO(IP ADDRESS) = "0.0.0.0"
  IF TIMER > 10000 THEN CPU RESTART
LOOP
```

Every restart now begins the joining again, so with a weak signal the network might never be joined. A program needs nothing in its place: see A start-up that does not wait for the WiFi.

**The USB Wi-Fi adapter's firmware is version 0.6.** With 0.5, a scan that a join had cut off stopped every later one, so WEB SCAN listed nothing until the adapter was unplugged. Load 0.6 on an adapter that you have already: hold down its BOOTSEL button while plugging it into a PC, and copy usbwifi_adapter_picow_v0.6.uf2 (a Pico W) or usbwifi_adapter_pico2w_v0.6.uf2 (a Pico 2 W) to the drive that appears.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00.md, the notes of every 8.00 version): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC6 too.

**Going back to 8.00.00RC5:** write it as you wrote this one, and OPTION DISK LOAD the options file.

## What is new

### A start-up that does not wait for the WiFi

With OPTION WIFI set, the start-up used to wait for the network before it gave the prompt or started a program. Now it starts the joining and goes on.

- **At the prompt** "WiFi connected" and the address are printed when the network has been joined. After 30 seconds without it "WiFi not connected yet: still trying" is printed, and the joining goes on for as long as it takes. If the router refuses the password three times running, "WiFi not connected: wrong password" is printed and the joining stops until OPTION WIFI or WEB CONNECT.
- **A program started by OPTION AUTORUN** starts at once. Its first WEB command, or the first time it uses MM.INFO(IP ADDRESS), MM.INFO(WIFI STATUS) or MM.INFO(TCPIP STATUS), waits until the network has been joined or 30 seconds have passed since the start. Ctrl-C ends the wait. After that a WEB command that needs the network stops with "WIFI not connected" while the joining goes on. Nothing about the WiFi is printed into a program's output.
- **To wait for as long as it takes,** use DO WHILE MM.INFO(TCPIP STATUS) <> 3 : PAUSE 1000 : LOOP.
- **Loadable programs** (curl, the internet radio, the web browser) wait in the same way the first time they use the network.
- **The TCP, Telnet, TFTP and UDP servers** start when the network has been joined.
- **The clock,** with OPTION TIMEZONE set, is set by the time server when the network has been joined. A program started by OPTION AUTORUN is held for that only if the clock had lost its time.
- **WEB CONNECT** waits up to 30 seconds and says how it went. If there is no connection by then the joining goes on in the background.

### FIELD$ splits words

A space can now be one of FIELD$'s delimiters. The fields are then words: a run of spaces is one delimiter, spaces at the start or end of the string are ignored, and spaces next to another delimiter are part of it. FIELD$("MOVE   3  4", 3, " ") is "4", and FIELD$("a, b c", 3, ", ") is "c". With no space among the delimiters the answers are as they were.

### The file manager

- **Copy, Duplicate and Move to another drive** replaced a file of the same name without a word. They now ask: Y replaces it, N leaves it and goes on, A replaces it and the rest without asking again, and Esc stops.
- **New File (N)** emptied a file that had the name already. It now highlights the file instead, ready for F4.
- **After a program** FM comes back to the file it was on by its name, where it had gone by its place in the list: a program that added or deleted a file brought FM back with another file highlighted, and F4 after an error opened that one.
- **Pictures:** a .bmp, .jpg, .jpeg or .png file opened with Enter closed again as soon as it had loaded. It now stays until a key is pressed.
- **GIF files** open with Enter too. An animated one plays until a key is pressed.

### LOAD GIF

LOAD GIF has a new decoder, libnsgif, which the web browser program uses too.

- **A damaged file, or one cut short,** could hang the Colour Maximite 2 until it was switched off. As much of the picture as the file has is now drawn, or LOAD GIF stops with "Invalid GIF file".
- **GIF87a files** load. Only GIF89a files did.
- **It is quicker:** a 640 by 480 picture took 105 ms, where it had taken 303.
- **An animation** is read into memory whole, so it does not keep a file open or read the SD card while it plays.

### WEB SCAN

- **Each access point has its own line,** by its MAC address. A network with a repeater showed only whichever of the two answered first, and all the networks that hide their names showed as one.
- **It waits for the scan to finish,** for up to five seconds, where it listened for half a second. With a USB Bluetooth dongle beside a USB Wi-Fi adapter it often listed nothing.
- **It stops a sound playing through a Bluetooth speaker** first. The next sound starts the speaker's stream again.

### Fixes

- **A crash with no WiFi module and Bluetooth on:** on a board with OPTION RADIO BOTH, a USB Wi-Fi adapter and a USB Bluetooth dongle, a program with a large array could write over Bluetooth's memory, and the Colour Maximite 2 crashed or lost Bluetooth until a restart. With OPTION RADIO's Bluetooth half on, its 64KB is now kept from the start whether a module is there or not. OPTION RADIO WEB gives it back when there is no dongle.
- **RUN with a Bluetooth speaker playing** stops the sound and the speaker's stream, as it stops everything else.
- **Music while pictures load:** the sound's buffers were not refilled while the SD card was read, so MOD music stuttered during LOAD PNG and LOAD BMP, and in a program that opened files often. On a Generation 3 a MOD file kept 79% of its speed during LOAD PNG, 29% during LOAD BMP and 3% while files were opened and closed; it now keeps 99% or more in all three.
- **Long lines:** a program line is held in a short form, and listing it writes ? as Print and adds spaces, so a line that fitted when it was typed could be more than 255 characters when it was listed, and was written past the end of its memory. LIST FLASH, FLASH LIST, RAM LIST, LIBRARY LIST, LIBRARY SAVE and OPTION PROFILING's listings were affected; plain LIST was not. Such a line is now listed in a short form, with ? for Print and without the spaces that are not needed, which is the same line.
- **INPUT$ and PULSIN** with a function among their arguments could stop with "Internal fault 3(sorry)", and **SPRITE(B** and **SPRITE(ST** then gave the wrong answer.
- **FIELD$** with an opening quote as the string's last character returned one character too many.
- **Bluetooth messages:** with OPTION RADIO's Bluetooth on but no radio running, BLUETOOTH and OPTION AUDIO BLUETOOTH say "Bluetooth not available", where they said that it was off.
- **BLUETOOTH FORGET** ends a connection to the speaker that is being made before it deletes the pairing.
- **A Bluetooth speaker through a USB dongle** lost up to three seconds of sound each time a secure connection was opened, and while a WEB command waited. It is now kept supplied.
- **After a restart, a USB Wi-Fi adapter's old connection** is not taken for the new one. It had said "Connected" at once, and then nothing answered for about three seconds.

## What behaves differently

- **The start-up's messages:** "WiFi connected" and the address, after the prompt, take the place of "Connected" and the address before it. A program on a PC that waits for the old line needs changing. WEB CONNECT still says "Connected".
- **A program that has started by itself** may be running before the network is joined, as above.
- **FIELD$ with a space among its delimiters** gives other answers than before wherever two delimiters are side by side. The manual had said that a space could not be used.
- **WEB SCAN** can list a network more than once.
- **FM** asks a question where it asked none.
- **LOAD GIF** needs memory for the whole file and 4 bytes for each pixel of the picture (8 for some animations). An animation keeps it until it is stopped.
- **A GIF's delay of less than 20 ms** between two pictures is taken as 100 ms, as web browsers do.
- **Secure connections with the module** support the curves that web servers use: P-256, P-384, P-521 and X25519. The 192 and 224 bit curves, secp256k1 and the Brainpool curves are no longer there. (The USB Wi-Fi adapter makes its own secure connections and has not changed.)

## Structural changes

For those who build the firmware or study its source:

- **The joining** is a state machine polled with the network (Src/net/picomite/WiFi.c), the PicoMite's. WifiJoinWait is the wait that the WEB commands, MM.INFO and the loadable programs' services share.
- **mbedTLS** is built with the NIST curves' own reduction and the big numbers' multiply in assembler (Inc/net/mbedtls_config.h).
- **NetYield,** the network commands' wait, polls Bluetooth too, once a millisecond at most. The acknowledgements sent through the USB Wi-Fi adapter no longer wait for it.
- **LOAD GIF** is Src/Gif.c, with libnsgif in Middlewares/Third_Party/libnsgif; gifdec.c is gone. tests/host/gif_host.c runs it on a PC.
- **routinechecks(0),** which the SD card's driver calls, leaves the rest of the checks due, where it had marked them all as done.
- **Unchanged:** the tokens (image format 7), the options (layout 9) and the loadable programs' services (version 27).

## The programs

CMM2_Programs_8.00.00RC6.zip is 8.00.00RC5's zip, as last replaced on 22 December, with:

- **atarist** (new on 26 December): an Atari ST with its sound, at its own speed, for the Generation 2 and the Generation 3. Its colour screen is 720 x 576 at 50 Hz, with the ST's border, so games made for 50 Hz move smoothly; -60 shows it in 640 x 480 at 60 Hz. It has 1 MB, or 512 KB, 2 MB or 4 MB. It reads .st, .msa, .stx, .dim and .img disks, and a folder of the SD card can be its hard disk. EmuTOS, a free operating system for the ST, comes with it. Atari's own TOS and the ST's software do not: the App User Guide says which TOS to use, and where to look for them.
- **amiga** (26 December): the sky in F17 Challenge is in its right place. It was 12 pixels to the left.
- **radio:** -play and a station's name after the program's name starts it with that station playing, so AUTORUN.BAS can make the Colour Maximite 2 a radio. A station that drops, or goes quiet, is joined again by itself, for as long as it takes. When nobody has touched the screen or pressed a key for a minute the picture goes dim, to spare the screen, and the next key or touch brings it back.
- **README.txt** for this version.

Posted with the firmware:

- **usbwifi_adapter_picow_v0.6.uf2** and **usbwifi_adapter_pico2w_v0.6.uf2:** the USB Wi-Fi adapter's firmware, for a Pico W and a Pico 2 W.
- **usbwifi_adapter_LICENCES.txt,** and Realtek's **rtl8761bu_fw.bin** and **rtl8761bu_config.bin** for a USB Bluetooth dongle with their licence, **LICENCE.rtlwifi-firmware.txt:** as with 8.00.00RC5.

## Tested

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) was run with this firmware on all three generations, the network's modules (curl, GIT, TFTP and the WEB client) passing through each one's WiFi:

- **Generation 1** (400MHz) with a USB Wi-Fi adapter: 87 modules, 2,192 checks passed and none failed. Six checks of pins, serial ports and services that need wiring this bench does not have were skipped.
- **Generation 2** with a USB Wi-Fi adapter: 87 modules, 2,194 checks passed and none failed, 4 skipped. The neural network test failed at first, as its module on the card was not one that this firmware could load; with the right file there it passed.
- **Generation 3 V1.2** with its own module: 87 modules, 2,198 checks passed and none failed, none skipped. Two runs before it were cut short by an SD card that was not making contact, and one by a fault of the test bench's own.

These three ran the first firmware. The second, whose one difference is FM's pictures, was run on a Generation 3 with a USB Wi-Fi adapter: 87 modules, 2,194 checks passed and none failed, 4 skipped. The test of the keyword list was run again by itself, as the WiFi's messages had been printed in the middle of the list. The third, the one here now, was run on the same Generation 3 with the same result: 87 modules, 2,194 checks passed and none failed, 4 skipped. The second and third have not been run on a Generation 1 or a Generation 2.

**Pictures in FM** were tried on that Generation 3 from the serial console: seven files in BMP, JPG and PNG, from 8x8 to 1024x1024, stayed until a key was pressed, also with Enter repeating while they loaded. Two animated GIFs played until a key was pressed, also with music playing. Not tried with a USB keyboard.

**LOAD GIF** was run on a PC with 3,000 GIF files made for it, every frame compared, and about 18,000 damaged or cut short: none hung it or wrote outside its memory. On the Generation 3 it was run 480 times in a row with music playing, one file in the round cut short, and left the memory as it was.

**Music while pictures load** was timed on the Generation 3 with a MOD file, over LOAD PNG, JPG, BMP and GIF, the two SPRITE loads and the two saves. A WAV file was tried too; MP3 and FLAC files were not.

**The background joining** was tried on a Generation 2 with the USB Wi-Fi adapter: joined 10 to 12 seconds after a restart, with the prompt or OPTION AUTORUN's program there before it; WEB PING and an address asked for before the adapter was found; Ctrl-C in those waits; the TCP, Telnet, UDP and TFTP servers reached from a PC with a program running; and the radio playing 11 seconds after a restart, started by AUTORUN.BAS. A Generation 1 with the adapter gave the prompt in under 3 seconds and had joined after 11. A Generation 3 V1.2 joined with its own module 7 seconds after a restart. Not tried: a weak signal.

**Secure connections** were timed on a Generation 3 V1.2 with its own module: 0.11 to 0.46 seconds to eight web sites, where one had taken 3.17. An HTTPS download with a tone playing through a Bluetooth speaker left a longest gap of 0.44 seconds in the sound, where it had been 3.3.

**WEB SCAN, RUN and the crash** were tried on a Generation 2 with a Pico W adapter, a TP-Link UB500 and a Bluetooth speaker: ten scans, each straight after a tone, listed 3 to 6 networks; and a program with a 64KB array, a tone, ten secure connections and a 1.4MB download ran twice with the speaker playing.

**The Atari ST emulator** was run on a Generation 3 with this firmware and Atari's TOS 1.04: eleven free programs and three other disks, one of them with its copy protection, for a minute or more each. They ran at full speed, and only the SD card being read or written could break the sound for a moment. Five of them have also been run on the 50 Hz screen, and two with 2 MB or 4 MB. With EmuTOS, as it comes in the zip, its desktop and one game were tried there. **The Amiga emulator's** correction was tried on the same Generation 3, with F17 Challenge driven for 80 seconds. Neither has been run on a Generation 2.

**FIELD$** gave the answers expected of it in 52 cases. **The file manager** passed 64 checks with the SD card on a Generation 2, opened as A: and as B:. It was not tried with a USB flash drive.

**Long lines:** every BASIC line in this repository and the PicoMite's, 57,776 of them, lists as it did, checked on a PC. On a Generation 2, five lines that would list as 264 to 402 characters were listed, run, and run from the library after two LIBRARY SAVEs. The profiling listings were not tried on the board.

## Known problems

- **The USB Wi-Fi adapter** has been restarted by its own watchdog, but not pulled out and put back while in use. A static address (OPTION WIFI with an IP address) has not been tried with it, nor WEB TLS CA with a large bundle such as cacert.pem.
- **WEB TCP CLIENT STREAM** overwrites the oldest data that the program has not read when its buffer is full, and the network does not wait for the program. With the module of a Generation 3 at full speed, a 64KB buffer lost data on downloads of 2MB, and a 512KB buffer did not. This is as it has always been, and as on the PicoMite.
- **The USB Bluetooth dongle** has been tried only on a Generation 2 and a Generation 3, and only with the TP-Link UB500: not with a Classic keyboard, a mouse, a game controller or a serial device.
- **The four new emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial, and they have not been run on a Generation 2. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **After OPTION DISK LOAD's restart the WiFi sometimes did not join** with 8.00.00RC5. A join that fails is now tried again by itself, but the cause was not found.
- **The plug-in WiFi module's chip stopped answering** twice on one Generation 2 on 11 December, each time after the test bench's USB power had been tripped. The network then stops, though MM.INFO(IP ADDRESS) still gives the address, and programs run more slowly. A restart (CPU RESTART) brings it back.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some tearing of the picture remains while a page loads, some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen** has been played only in its demo version.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms. LOAD and SAVE of pictures no longer do this. Copying a large file still does (the music runs at about half speed), and SPRITE LOADBMP does a little.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **An I2C or Bluetooth mouse** has been checked only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

## The manuals

- **The User Manual** is for 8.00.00RC6. In the chapter WiFi and Internet Functions: the background joining, its messages, what a program needs to do, and the CPU RESTART loop taken out. FIELD$'s spaces; WEB CONNECT, WEB SCAN, OPTION WIFI and the MM.INFOs of the network; LIST FLASH's short form; FM's questions and GIF files; LOAD GIF's memory and shortest delay; what RUN and WEB SCAN do to a Bluetooth speaker; and when a program waits for the clock.
- **The App User Guide:** a chapter on the Atari ST emulator (26 December); the radio's -play, its joining again and its dim screen; starting a program at switch-on; the zip's name.
- **Colour Maximite 2 Loadable Programs:** which network services wait after a start, under The Services.
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide, the Stepper reference and The Maximite Orchestra's manual** are unchanged.

## Licences

The firmware's own licence (LICENSE) is unchanged. One third-party component has been added since 8.00.00RC5: libnsgif, NetSurf's GIF decoder, under the MIT licence (Middlewares/Third_Party/libnsgif/COPYING). It takes the place of gifdec. In the programs zip, the Atari ST emulator is under the MIT licence and EmuTOS under the GNU GPL version 2.
