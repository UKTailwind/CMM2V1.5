# Colour Maximite 2: MMBasic 8.00.00RC5 (release candidate) release notes

*18 December 2026. Compared with 8.00.00RC4, the last version released (its programs zip as replaced on 17 December).*

This is the fifth release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC5 brings:

- **WiFi for a board without the module: a USB Wi-Fi adapter,** on a Generation 1 or 2, or a Generation 3 made before V1.2. A Raspberry Pi Pico W or Pico 2 W, given the adapter's firmware that is posted with this release, plugged into the USB socket. The WEB commands, GIT, TFTP, Telnet and the loadable programs' networking (curl, the internet radio, the web browser) work as they do with the module.
- **Bluetooth through a USB Bluetooth dongle,** such as the TP-Link UB500. It is a second radio, so an internet radio station plays through a Bluetooth speaker with the WiFi on, and a Colour Maximite 2 without the module has Bluetooth too.
- **Bluetooth in loadable programs.** A Bluetooth keyboard types into them, and their sound plays through a Bluetooth speaker.
- **WEB TFTP GET and PUT,** a TFTP client, the PicoMite's.
- **Fixes:** FM's M moves the marked files; a Bluetooth speaker that has forgotten its pairing can be paired again; two faults in the USB host; a Generation 1 whose crystal does not start; the SD card on SDIO.

The PicoMite's source has the USB Wi-Fi adapter (its HDMIUSBWIFI build, for the Pico Computers), the USB Bluetooth dongle and the TFTP client too, for its next release: its 8.00.00RC6, of 16 December, does not have them.

## Before you update

**From 8.00.00RC4:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC4's, so the file loads as it is, and goes back to 8.00.00RC4 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC4 load: no command has been added, so no token has moved. The loadable programs' services are still version 27: the programs of 8.00.00RC4's zip run as they are.

**A paired Bluetooth speaker** that calls between the update and OPTION DISK LOAD finds the pairing gone and drops its own. The console then says "Bluetooth speaker has forgotten this pairing: use BLUETOOTH CONNECT", and BLUETOOTH CONNECT pairs it again without its pairing mode.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00.md, the notes of every 8.00 version): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC5 too.

**Going back to 8.00.00RC4:** write it as you wrote this one, and OPTION DISK LOAD the options file. There the USB Wi-Fi adapter and the USB Bluetooth dongle are not used, and WEB TFTP is an error.

CMM2_Programs_8.00.00RC5.zip holds 8.00.00RC4's programs, with the radio and the Amiga emulator updated: see The programs.

## What is new

### The USB Wi-Fi adapter

A Generation 1 or 2 without the WiFi module, or a Generation 3 made before V1.2 (which has none on its board), can use a USB Wi-Fi adapter instead: a Raspberry Pi Pico W or Pico 2 W running the adapter's firmware. The adapter does the networking itself, the encryption of secure connections included, and the Colour Maximite 2 gives it its work over the USB. The WEB commands, options and functions are the same as with the module, and a program does not know which it has.

- **To make one,** hold down the Pico's BOOTSEL button while plugging it into a PC, and copy the adapter's firmware to the drive that appears: usbwifi_adapter_picow_v0.5.uf2 for a Pico W, usbwifi_adapter_pico2w_v0.5.uf2 for a Pico 2 W. Both are posted with this release. The same adapter works with the PicoMite's HDMIUSBWIFI build, from its next release.
- **Plug it in** to the USB socket, or to a hub with the keyboard. While it sends it can take a few hundred milliamps from the USB, so a hub with its own power supply is the safer choice. It uses none of the rear I/O connector's pins: pins 32, 33, 38 and 40 and SPI2 stay free.
- **OPTION WIFI** is set as for the module. At start-up the module is looked for first, and if one answers it is used and the adapter is left alone. Without a module the Colour Maximite 2 prints "WiFi module not found", then "WiFi on the USB adapter", and joins as usual. An adapter that is still starting is looked for again five seconds later, while the Colour Maximite 2 carries on to the prompt; if there is none then either it prints "WiFi not found". An adapter plugged in after that is used from the next start.
- **Speed:** downloads at about 450KB a second with or without encryption, on a Pico W or a Pico 2 W. A secure connection takes about half a second to open.
- **Secure connections** are made on the adapter: they, and the certificates that WEB TLS CA loads, take none of the Colour Maximite 2's memory.
- **If the adapter restarts** (it has a watchdog of its own), the Colour Maximite 2 joins the network again by itself, in about five seconds. Connections that were open are lost, and the program's next WEB command on them gives an error. The web server, Telnet and TFTP carry on. Certificates loaded by WEB TLS CA are lost too: the next secure connection stops with "Run WEB TLS CA again: the Wi-Fi adapter has started again".
- **No Bluetooth** comes from the adapter: Bluetooth needs the module or a USB Bluetooth dongle.

### A USB Bluetooth dongle

- **The module's one radio** shares its time between the WiFi and Bluetooth, which is enough for a keyboard but not for an internet radio station played through a Bluetooth speaker. A USB Bluetooth dongle is a second radio: with one plugged in, all of the Bluetooth goes through it and the module is left to the WiFi. A Colour Maximite 2 without the module can use Bluetooth through a dongle too.
- **Plug it in** to the USB socket, or to a hub beside the keyboard: "USB Bluetooth dongle connected" is shown. No option is needed. OPTION RADIO WEB, which OPTION WIFI gives, is the best setting with one, as it leaves the module's own Bluetooth off.
- **The dongle tested** is the TP-Link UB500. It and others with Realtek's RTL8761B need two files in the folder btfw of the SD card, A:/btfw/rtl8761bu_fw.bin and A:/btfw/rtl8761bu_config.bin, which are loaded into the dongle each time it starts. They are Realtek's, from the Linux firmware collection (linux-firmware, folder rtl_bt), and are posted with this release. Without them the dongle is not used, and the message "USB Bluetooth dongle not used" names the file it needs. Other dongles that follow the Bluetooth standard need no files and should work, but have not been tried.
- **Which to buy:** one with Realtek's RTL8761B, the UB500's chip, also listed as RTL8761BU or RTL8761BUV. Other dongles with it, such as the ASUS USB-BT500 and the TP-Link TL-UB250, use the same two files and should work, but have not been tried. Leave the TP-Link UB500 Plus and Bluetooth 5.3 or 5.4 dongles alone until one has been tried: their chips are not known, and a Realtek chip of another family is not given its firmware.
- **With both:** if the module's Bluetooth is on, it is used while there is no dongle. Plugging a dongle in moves Bluetooth to it, and pulling it out moves it back. Each radio keeps its own pairings. The first line of BLUETOOTH STATUS says which is in use.
- **Memory:** Bluetooth's 64KB is taken from the memory for variables when a dongle is plugged in, if OPTION RADIO has not taken it at start-up, and kept until the next restart. If a program is using that memory then, the dongle starts when the program ends.

### Bluetooth in loadable programs

Bluetooth now carries on while a loadable program (a .app file) runs, with the WiFi or without it. A Bluetooth keyboard types into the program, and its sound plays through the Bluetooth speaker, with OPTION AUDIO BLUETOOTH. With the module's own Bluetooth the sound goes to the speaker only while the WiFi is not connected, as the two would share one radio; with a dongle it always does. The messages that a device has connected or disconnected, and the saving of a new pairing, wait until the program ends.

### WEB TFTP GET and PUT

```
WEB TFTP GET server$, remote$ [, local$] [, ASCII]
WEB TFTP PUT server$, local$ [, remote$] [, ASCII]
```

The Colour Maximite 2 can now be the client: it fetches a file from a TFTP server or sends one to it. server$ is an IP address or a name, on port 69. Left out, either file name is the last part of the other.

- **Binary** unless ASCII is given. With ASCII the server converts a text file's line ends: one from a Linux server arrives with CR LF and goes back with LF.
- **A GET** writes the file with ".part" added to its name and renames it only when all of it has come, so a GET that fails or is stopped leaves a file of the same name as it was.
- **A server that stops answering** is given up after about 12 seconds ("TFTP timeout"), and one that refuses says why ("TFTP server error: File not found"). Ctrl-C stops a transfer and tells the server.
- **The Colour Maximite 2's own TFTP server** is unchanged and works at the same time. OPTION TFTP OFF turns off only the server.

### Fixes

- **FM's M** moved the file under the cursor whatever was marked; Y and DEL acted on the marked files. M now moves the marked ones too. A directory cannot go to another drive: if one is marked nothing is moved. It stops at the first file that cannot be moved and says why. The manual said that M never moves to another drive: files always could.
- **A Bluetooth speaker that had lost its pairing** with the Colour Maximite 2 (as after an update, which erases the options) could not connect again: each try timed out. The console now says so, and BLUETOOTH CONNECT pairs it again without its pairing mode.
- **The USB host:** a transfer that ended in a short packet could take the first packet of the next one with it, and the USB interrupt could meet a new transfer being set up. Both are put right. A USB serial adapter at high speed and the USB Wi-Fi adapter are what showed them.
- **A Generation 1 whose crystal does not start** (a fault of the board, not something that happens in normal use) hung at power-up with no console: the crystal's ready flag can be set by the video's edges alone. The clock is now trusted only once the PLL has locked to it. Otherwise the board starts on its internal clock and says "Warning: the 8 MHz crystal did not start, the clocks are from the HSI".
- **The SD card on SDIO:** the mount ended at the first reply lost while the card was getting ready. Four in a row are now allowed, and the mount is tried up to four times in a second.

## What behaves differently

- **A board with OPTION WIFI and no module** (a Generation 1 or 2, or a Generation 3 before V1.2) now looks for the USB Wi-Fi adapter: without one it prints "WiFi not found" about five seconds after "WiFi module not found". The network's 128KB is given back only then, where 8.00.00RC4 gave it back at once.
- **A USB Bluetooth dongle takes Bluetooth over** from the module's own while it is plugged in, and a device must be paired once with each.

## Structural changes

For those who build the firmware or study its source:

- **The USB Wi-Fi adapter:** Src/net/USBWiFi_cmm2.c is the PicoMite's net/USBWiFi.c, its stand-ins for lwIP's, mbedTLS's and the radio's calls named uw_... (Inc/net/usbwifi_names.h). Each of those calls is wrapped by the linker (62 -Wl,--wrap in CMakeLists.txt) and goes to the stand-in or the real one by WifiOnAdapter (Src/net/uw_dispatch.c), so lwIP and the network code are unchanged. WebStart (Src/net/WebMite_cmm2.c) looks for the module, then the adapter, then the adapter again from WebPoll five seconds later. The adapter's firmware is usbwifi/dongle in the PicoMite's repository (protocol 4: socket messages in CDC-NCM blocks, numbered and checked, with lwIP and mbedTLS on the adapter), with the design in usbwifi/README.md and the CMM2's port in usbwifi/CMM2_Plan.md.
- **Bluetooth:** BTController.c and USBBluetooth.c, shared with the PicoMite and copied by tools/port_bt.py, take the place of btstack_cyw43.c, btstack_hci_transport_cyw43.c and btstack_run_loop_cmm2.c. Bluetooth is polled while a loadable program runs, from its own polls and from the network's 5 ms pump (Src/net/LoaderNet.c), and a program's sound goes to the speaker through BtRing (Src/Loader.c).
- **The CYW43's firmware** is raw LZMA behind an ARM Thumb filter (tools/fwpack.py), unpacked by Src/net/unlzma.c in place of puff: 124,648 bytes, not 146,165.
- **TinyUSB's DWC2 host driver** (slave mode): a channel is armed again on RX_DATA only after a whole packet, hcd_edpt_xfer runs with the USB interrupt masked, and a bulk IN that waits is tried once a frame (hcd_dwc2_edpt_pace). Middlewares/Third_Party/tinyusb/README.md lists the changes.
- **WEB TFTP:** Src/net/picomite/MMtftpclient.c, the PicoMite's, taken by tools/port_net.py with one rule of the CMM2's own (a GET's ".part" file is named from the path with its drive, as the CMM2's drives are all FatFS).
- **The clock:** SystemClock_Config (Src/main.c) waits for PLL1 to lock to the HSE before it trusts it, and turns the PLL off if it does not.
- **Flash:** bank 1 has 1,464 bytes free (2,292 in 8.00.00RC4), bank 2's sectors 0 and 1 1,928 (2,296), .net 6,284 and .xip 18,816.
- **Unchanged:** the tokens (image format 7), the options (layout 9) and the loadable programs' services (version 27).

## The programs

CMM2_Programs_8.00.00RC5.zip is 8.00.00RC4's zip, as replaced on 17 December, with:

- **radio:** a podcast's episodes are listed up to the newest 100, not 20. With a USB Bluetooth dongle and OPTION AUDIO BLUETOOTH the radio plays through the Bluetooth speaker. A station with a long playlist, as the BBC's are (six hours of it), no longer holds the radio up between its frames: through a Bluetooth speaker it had played with gaps.
- **amiga:** the emulator reads .ipf disk images, the Software Preservation Society's format, which holds an original disk's own format and copy protection. They are used just as .adf files, by name or from the disk menu, once out of any .zip they came in, and are always write-protected. -slowdisk reads them at a real drive's speed, for a game that does not load otherwise. Two faults of the emulated 68000 that copy protections showed are put right.
- **wordgrinder** and **scim:** Shift with the arrow keys, pressed quickly while the screen was still being drawn, could be taken as an odd character, which WordGrinder typed over the selected text. It no longer is; nor are Shift with Delete and with F1 to F12. On a French keyboard the pound and micro keys type their characters in both programs.
- **quest:** ScummVM no longer stops at the start of Full Throttle's motorcycle race, with those copies of the game whose videos of it are not compressed. When memory is short, any of its SCUMM games now discards what it can load again and carries on, where a video or a sound that asked for memory ended it. When a game does end with an error, the error is shown on the screen for five seconds; it went only to the serial console. Later fixes of ScummVM's own are in it too, most of them for Full Throttle: scripts no longer start with stray values, the game cannot be saved while a video plays, skipping the video in which Ben starts his bike no longer skips the first fight, a mouse button no longer sticks in the rides, and the fights follow the original more closely. In Sam & Max, Day of the Tentacle and the older games, characters turn the way they did in the original.
- **README.txt** for this version.

**The zip was replaced on 22 December** with the Amiga emulator above, and three times more that day: with WordGrinder and sc-im, and then twice with ScummVM. Its other programs are the same files: if you have the zip of 18 December, only amiga, wordgrinder/wordgrinder.app, scim/scim.app and quest/scummvm.app need copying again.

Posted with the firmware:

- **usbwifi_adapter_picow_v0.5.uf2** and **usbwifi_adapter_pico2w_v0.5.uf2:** the USB Wi-Fi adapter's firmware, for a Pico W and a Pico 2 W.
- **usbwifi_adapter_LICENCES.txt:** the licences of what the adapter's firmware is built from.
- **rtl8761bu_fw.bin** and **rtl8761bu_config.bin:** Realtek's files for a USB Bluetooth dongle with an RTL8761B, such as the TP-Link UB500. Copy them to the folder btfw of the SD card (A:/btfw).
- **LICENCE.rtlwifi-firmware.txt:** Realtek's licence for those two files.

## Tested

**The released file** was written to a Generation 1, a Generation 2, a Generation 3 V1.2 and a Generation 3 V1.0 (which has no module on its board), the options kept. MM.VER gave 8.000055 on all four. The Generation 3 V1.2 joined its WiFi through its own module, the others through a USB Wi-Fi adapter: the Generation 1 and the Generation 2 a Pico W, the Generation 3 V1.0 a Pico 2 W, with its USB serial adapter, Bluetooth dongle and touch panel beside it on the same USB.

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) was then run on all four, the network's modules (curl, GIT, TFTP and the WEB client) passing through each one's WiFi:

- **Generation 1** (400MHz) with the Pico W adapter: 87 modules, 2,183 checks passed and none failed, in 11 minutes. Six checks of pins, serial ports and services that need wiring this bench does not have were skipped.
- **Generation 2** with the Pico W adapter and no module: 87 modules, 2,178 checks passed and none failed, 4 skipped, in 8.5 minutes. The saved variables' test failed the first time with "Saved VARS corrupt - memory cleared", as the board had just been updated from 7.00.00b1 and held 7.00's leftovers; run again, it passed.
- **Generation 3 V1.2** with its own module: 87 modules, 2,166 checks passed and none failed, in 12 minutes. The neural network test was skipped, as its files were not on the card.
- **Generation 3 V1.0** with the Pico 2 W adapter: 87 modules, 2,162 checks passed and none failed, 5 skipped, in 12 minutes. One check of the suite's own failed at first, as it took the board's default font to be font 1 where this board's 1024x600 default mode has another; with the test put right it passed.

**The USB Wi-Fi adapter** was tried on a Generation 1 with a Pico 2 W and on a Generation 2 with a Pico W and a Pico 2 W: HTTPS downloads at 360 to 475KB a second, every byte checked; curl.app 2,000,000 bytes exact; the internet radio on BBC Radio 3; GIT CLONE, with the certificate checked on the adapter, and a CA bundle that does not cover a site refused; the web server sending to a PC at 700 to 810KB a second; WEB SCAN, WEB NTP, WEB PING, Telnet and TFTP; the adapter restarted by its watchdog (back in five seconds); an adapter that comes after "WiFi not found"; and a module and an adapter together on a Generation 2, where the module was used.

**WEB TFTP** was tried on a Generation 1 through the adapter against a PC's server: files of 0 bytes, 512 bytes, 256KB and 1MB both ways, byte for byte; ASCII both ways; 15% of the packets lost; the errors; Ctrl-C; ON ERROR SKIP; the Colour Maximite 2's own server busy at the same time; and 40 transfers in a program with no memory lost. Between a Generation 2 (the adapter) and the Generation 3 (its module), each the other's server, every file arrived exact both ways.

**The USB Bluetooth dongle** was tried on a Generation 3 with a TP-Link UB500 on a hub and a Bluetooth speaker: BBC Radio 3 at 320kbit/s for three minutes, the radio's screen with searches and changes of station, a MOD, tones and speech, Doom for a minute, the dongle pulled out and put back, and a Bluetooth keyboard at the prompt and in a program.

**The programs zip's radio** played BBC Radio 3 (AAC at 322kbit/s) for a minute on the Generation 3 V1.0 through its Pico 2 W adapter, and quit cleanly. The zip's other programs, but for the Amiga emulator, WordGrinder, sc-im and ScummVM, are 8.00.00RC4's, unchanged, and run on the same services (version 27); they were not each started again on this firmware.

**The Amiga emulator's .ipf disks** were tried on a Generation 2 with this firmware: Arkanoid, Bubble Bobble, Lemmings (with its change of disk), Lotus Turbo Challenge 2, Test Drive and Turrican, each for a minute or more, at 50 frames a second. In all 207 frames compared, the picture was the same as the emulator's on a PC. The games were not played through. An .adf demo, Mental Hangover, showed the same picture as on a PC and ran no slower than before. Not tried: .ipf files made with the newer SPS encoder, and disks with weak bits.

**The USB host's fix** was tried on a Generation 3: a USB serial adapter looped back at 921,600 baud, 5MB both ways exact, with the Bluetooth dongle and the touch panel as before.

## Known problems

- **The USB Wi-Fi adapter** has been restarted by its own watchdog, but not pulled out and put back while in use. A static address (OPTION WIFI with an IP address) has not been tried with it, nor WEB TLS CA with a large bundle such as cacert.pem.
- **WEB TCP CLIENT STREAM** overwrites the oldest data that the program has not read when its buffer is full, and the network does not wait for the program. With the module of a Generation 3 at full speed, a 64KB buffer lost data on downloads of 2MB, and a 512KB buffer did not. This is as it has always been, and as on the PicoMite.
- **The USB Bluetooth dongle** has been tried only on a Generation 3, and only with the TP-Link UB500: not with a Classic keyboard, a mouse, a game controller or a serial device.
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
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **An I2C or Bluetooth mouse** has been checked only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

## The manuals

- **The User Manual** is for 8.00.00RC5. New in it: The USB Wi-Fi Adapter, in the chapter WiFi and Internet Functions, and the other chapters that named only the module now name the adapter too; WEB TFTP GET and PUT, under File Transfer; A USB Bluetooth Dongle, and Bluetooth in loadable programs, in the chapter Bluetooth. In the reference, WITH THE WIFI ONLY (the WEB commands, GIT and the network's options and MM.INFOs: the module or the adapter) and WITH BLUETOOTH ONLY (the module or a dongle) take the place of WITH THE WIFI MODULE ONLY, which stays on OPTION RADIO (Appendix M).
- **The App User Guide:** the zip's name, and the radio's 100 episodes and its Bluetooth speaker through a dongle. It was replaced on 22 December (its title page says 22 December), with the Amiga emulator's .ipf disks.
- **Colour Maximite 2 Loadable Programs:** for firmware 8.00.00RC5, whose services are still version 27.
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide, the Stepper reference and The Maximite Orchestra's manual** are unchanged.

## Licences

The firmware's own licence (LICENSE) is unchanged. Src/net/unlzma.c, which replaces puff, is the firmware's own code, written from the LZMA specification (Igor Pavlov, public domain). The USB Wi-Fi adapter's own code (usbwifi/dongle in the PicoMite's repository) is under MMBasic's licence, and its firmware is built with the Raspberry Pi Pico SDK (BSD 3-clause), TinyUSB (MIT), lwIP (BSD), Mbed TLS (Apache 2.0) and the CYW43 driver, whose licence lets it be used and given out with Raspberry Pi's own chips, as here; usbwifi_adapter_LICENCES.txt, posted with it, gives each licence in full. Realtek's two files for the dongle are posted as they are in the Linux firmware collection (linux-firmware), with Realtek's licence, LICENCE.rtlwifi-firmware.txt, which lets them be given out unchanged.
