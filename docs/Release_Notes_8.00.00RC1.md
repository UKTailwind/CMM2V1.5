# Colour Maximite 2: MMBasic 8.00.00RC1 (release candidate) release notes

*7 December 2026. Compared with 8.00.00b7, the last version released.*

*Updated 8 December 2026: the programs zip's cc.app is replaced: CC translates a BASIC program on a Generation 1 with Bluetooth on, where it stopped with "mmbc: out of memory". The firmware is unchanged.*

This is the first release candidate of MMBasic 8.00 for the Colour Maximite 2, after seven betas. It is a full release, and it takes over from 7.00.00RC6 as the latest. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC1 brings:

- **The Generation 3 with the Wi-Fi module on its board.** The firmware finds the module on the board by itself, and talks to it at 30MHz: downloads from a PC on the network run at about 2.3MB a second. The rear connector's pins and SPI2 stay free for other uses.
- **A USB mouse's interrupts.** CONTROLLER MOUSE OPEN's left and right button interrupts, and MOUSE INTERRUPT ENABLE's, never ran with a USB or Bluetooth mouse. They do now, and a program written for a mouse on another channel runs with a USB mouse as it is.
- **OPTION DEFAULT MODE n, bits, font:** the default mode in a built-in font of your choice, for example mode 16 (1920 x 1080) in font 1 for 240 x 90 characters.
- **A library written in lower case.** A flash library's OPEN f$ For Input (and other words a command reads as text) was refused with "File access mode" unless it was typed in capitals.
- **The C compiler** brought up to the PicoMite computer's (PC3) again: MM.VER is the firmware's, DIM ... LENGTH with initial values, and programs with more than 1,024 names.
- **The internet radio** in the programs zip (radio.app): the first zip with it, though 8.00.00b7's notes announced it on 7 December.
- **Fixes:** the prompt's font and width after an option's restart, a loadable program's paths of more than 127 characters, a TLS connection's last part, and others below.

## Before you update

**From 8.00.00b7:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved under 8.00.00b7 loads into 8.00.00RC1. The options now keep OPTION DEFAULT MODE's font as well, so they are of a newer form: keep the file saved under 8.00.00b7 for going back. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options: OPTION DISK LOAD gives it back. .lib files and flash slots saved by 8.00.00b7 load: no command or function has been added, so no token has moved. A library loaded from files written in lower case should be loaded again from its files (LIBRARY LOAD), so that it has the fix below; one saved before keeps its text as it was. The loadable programs' services are still version 23: every program that ran on 8.00.00b7 runs unchanged.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00RC1_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC1 too.

**Going back to 8.00.00b7:** write it as you wrote this one, and OPTION DISK LOAD the options file saved under 8.00.00b7.

CMM2_Programs_8.00.00RC1.zip holds 8.00.00b7's programs, with a new build of the C compiler and the internet radio (the radio folder), which the zip posted with 8.00.00b7 did not yet have: see The programs.

## What is new

### The Generation 3 with the Wi-Fi module on its board

The Generation 3 now has the Wi-Fi and Bluetooth module on the board. The firmware tells it from a Generation 3 without it, and from the earlier boards, by a pin the board ties to ground, and needs no option for it.

- **The module's bus** is the processor's SPI6, at 15MHz while the module starts and 30MHz once it is running. Eight-megabyte downloads from a PC on the network came at about 2.3MB a second, against about 0.75MB a second at the 7.5MHz that 8.00.00b7 set. The plug-in module of a Generation 1 or 2 runs at 24MHz on SPI2 (20MHz on a Generation 1), as before.
- **None of the connector's pins:** pins 32, 33, 38 and 40 stay free with the Wi-Fi on, and SPI2 can be used with it.
- **Built without its module:** the first start that looks for it says "WiFi module not found" and "No module on this board: OPTION RADIO NONE", and the board carries on to the prompt without looking again.
- **Its clock started again.** STM32CubeProgrammer, connected to a running board through an ST-Link, stops the module's bus by turning off its clock (it rewrites a register the firmware set). The firmware now starts the clock again when it finds it stopped, so the network carries on, but see Known problems.

### Mouse interrupts with a USB or Bluetooth mouse

- **CONTROLLER MOUSE OPEN's interrupts** (left button, right button and left button up) and **MOUSE INTERRUPT ENABLE's** never ran with a USB or Bluetooth mouse: the firmware looked at the mice's interrupts only while a PS/2 or I2C mouse was open. They run now.
- **Any channel means the USB or Bluetooth mouse** while one is connected: CONTROLLER MOUSE OPEN and CLOSE and MOUSE() on channel 0 or 3 act on it, where OPEN 0 or 3 was an error, so a program written for a PS/2 mouse on 0 or an I2C mouse on 3 runs as it is. The GUI controls and a Bluetooth mouse follow it too.
- **MOUSE() goes on** reading a USB or Bluetooth mouse the program has used after it is unplugged, until the program ends, instead of stopping with "Not open".
- **MOUSE INTERRUPT ENABLE's routine** runs on a button of a PS/2 or I2C mouse as well.
- **A program's mouse interrupts end with it:** END, Ctrl-C and the next RUN clear every channel's interrupts, and MOUSE INTERRUPT ENABLE's routine, which were left set.

### OPTION DEFAULT MODE n, bits, font

OPTION DEFAULT MODE takes a font as its third value: `OPTION DEFAULT MODE 16,,1` makes the default mode 1920 x 1080 in font 1, 240 characters by 90, where the mode's own font 3 gives 120 by 45. The font is used wherever the firmware sets the default mode: at the start, at the prompt, for RUN, after END, after an error, after NEW, in EDIT and FM, and after OPTION PICOMITE NONE in a program. A program's own MODE gives the mode's own font, as always. The font is 1 to 9 (a # may come before it), and `bits` can be left empty. OPTION LIST shows `Default mode 16,8,1`.

The editor keeps its own font: OPTION EDIT FONT, which OPTION DEFAULT MODE sets for the mode. For small text in the editor too, type OPTION EDIT FONT after OPTION DEFAULT MODE.

### The C compiler

CC's translator is brought up to the PicoMite computer's (PC3) again:

- **MM.VER and MM.INFO(VERSION)** in a compiled program are the firmware's (8.000051 for this one). They were 8.000003, the version the translator followed.
- **DIM a$(n) LENGTH m = (...)** with initial values is translated; it stopped CC with "expected ')'".
- **A program of more than 1,024 names** compiles; the compiler stopped with "narg".
- **WEB SCAN** is accepted, but see Known problems.
- **A Generation 1 with Bluetooth on** (cc.app of 8 December): CC translates a BASIC program there. The translator asked for 3MB in one block or stopped with "mmbc: out of memory", and with Bluetooth's 64KB taken from the heap a Generation 1 had a few hundred bytes too little. It now takes the most there is, from 3MB down to 1MB, and CC says so when a program is too big for that.

The headers in cc/include go with it: copy the whole cc folder.

### The network

- **A TLS connection's last part.** A TLS connection of WEB's TCP client sends a record that the TLS layer still holds only when it is polled, and nothing polled it: each connection is now polled every second (PicoMite issue #168, as on the PicoMite). A write is held to one TLS record, which the build now checks.

### Fixes

- **A library written in lower case.** The lines of a library loaded from its files (LIBRARY LOAD) were kept as written, while a program's and the prompt's are put in capitals but for their strings, so a word that a command reads as text was not recognised: OPEN f$ For Input As #1 in a library stopped with "File access mode". A library's lines are now put in capitals as a program's are. Load such a library again from its files.
- **The prompt after an option's restart.** After OPTION DEFAULT MODE, or any option that restarts the board, the prompt came up in the font of the prompt the command was typed at, not the default mode's, until a program had run. It now has the default mode's font at once.
- **The console's width after an option list.** After OPTION LIST, NEW or an error in another font than the saved one, LIST, HELP, EDIT and FM wrapped at the saved width. The width is worked out again with the height.
- **The first start after an update** kept OPTION DEFAULT MODE but not its colour depth, though the manual says the setting is kept: it keeps the depth and the font now.
- **OPTION LIST** had no Default mode line for mode 1, so OPTION DEFAULT MODE 1,16 did not show. It shows now, as 1,16, and with a font as n,d,f.
- **A loadable program's paths of more than 127 characters** were cut short without a word, so a program made, removed or renamed a file under a shorter name (tar's long names in a deep folder). They are refused now, with the error the program's C library gives as EINVAL, as BASIC refuses them.

## What behaves differently

- **CONTROLLER MOUSE OPEN 0 or 3, and MOUSE() on 0 or 3,** with a USB or Bluetooth mouse connected act on that mouse, where they were an error.
- **A program's mouse interrupts** are cleared when it ends; MOUSE INTERRUPT ENABLE's routine also runs for a PS/2 or I2C mouse.
- **OPTION DEFAULT MODE** sets all three values each time: one without a font clears the font.
- **A compiled program's MM.VER** is the firmware's (8.000051), not 8.000003.
- **A loadable program's path of more than 127 characters** is an error, where it was cut short.
- **A library's lines are in capitals** in LIBRARY LIST, as a program's are in LIST.

## Structural changes

For those who build the firmware or study its source:

- **The on-board Wi-Fi module's bus** (Src/net/cyw43_bus_cmm2.c): SPI6 from pclk4 (120MHz), divided to SPI6_NORMAL_HZ (15MHz) while the chip is in the gSPI's normal mode and SPI6_HS_HZ (30MHz) once it is in high-speed mode; write_reg_u32_swap switches either bus. spi6_clock_back: a transfer that fails with SPI6EN clear in RCC APB4ENR starts the clock again, resets SPI6, sets it up afresh (spi6_setup) and makes the transfer once more; the command a read keeps in its receive buffer is cleared only after the last try. SPI6's MASRX stops are counted as SPI2's are.
- **WEB's TCP client** (Src/net/picomite/MMTCPclient.c, the PicoMite's 7d8f707): altcp_poll(pcb, NULL, 2) at every connection; TCP_CLIENT_WRITE_MAX (1,024), checked against MBEDTLS_SSL_OUT_CONTENT_LEN when the firmware is built.
- **The default mode** (Src/ltdc.c): DefaultModeSet(first, force), in bank 2, is the one place the default mode is set; it asks setmode for the font through ModeReqFont, as PicoMode.c asks for the PicoMite's. setmode's same-mode shortcut gives the mode's own font (ownfnt) unless one is asked for.
- **The options record** is layout 7: ModeFont, OPTION DEFAULT MODE's font (in the CSUBs' copy of the record too, at its end). LoadOptions gives an older record 0 (the mode's own font), and OPTION DISK LOAD takes a layout 6 file. LoadOptions keeps the font in use (Option.DefaultFont) across a reload; OptionsFrom works out the console's width as well as its height.
- **The mouse** (Src/USBMouse.c, .extra): PointerMouse, MouseReadChannel, MouseButtons and MouseProgramEnd; IntScan's gate (Src/MM_Misc.c) takes a USB or Bluetooth mouse.
- **The library** (Src/Library.c): LibNextLine puts each line through ProgramLineUpper, as the program loader does.
- **The loader** (Src/Loader.c, bank 2): ld_path returns -FR_INVALID_NAME for a path over 127 characters.
- **The C compiler's runtime in the flash** (Src/MmbrunImage.c, made by apps/cc/make.py from the FUZIX fork's cmm2 branch, now bc771edc5) is 108,160 bytes (108,072 before). mm_ver() asks the firmware for MM.VER through the basic_eval service.
- **Unchanged:** the tokens (image format 7) and the loadable programs' services (version 23).

## The programs

CMM2_Programs_8.00.00RC1.zip is 8.00.00b7's zip with:

- **cc:** cc.app, and cc/include's mmb_net.h, mmb_runtime.h and mmb_webs.h, the translator brought up to the PC3's (see The C compiler); the runtime they need is in the firmware. Built from apps/cc: the FUZIX fork's branch cmm2 at bc771edc5, the PC3's branch merged in. **Replaced on 8 December:** cc.app alone, built from the fork's cmm2 at 41ff8dfad, for the translator's memory on a Generation 1 with Bluetooth on (see The C compiler); the headers are the same.
- **radio (new in the zip):** radio.app, with curl's cacert.pem beside it: internet radio stations and podcasts with the Wi-Fi module (8.00.00b7's notes describe it), and its licences: dr_mp3's and the Helix AAC decoder's. 8.00.00b7's notes said that zip had it from 7 December, but the zip posted with 8.00.00b7 was not replaced: this is the first to have it.
- **README.txt** for this version (and for cc.app of 8 December).

Every other program is the file of 8.00.00b7's zip: none has changed.

## Tested

**8.00.00RC1's firmware,** written to each board in one session (full erase, write, verify), its options saved first and loaded back after.

On a **Generation 3 with the Wi-Fi module on its board** (480MHz, the picture through HDMI; the console at 115200 baud). Its options came back unchanged. This is the first such board; it was compared with 8.00.00b7's runs on a Generation 3 with the plug-in module.

- **The test suites,** in OPTION DEFAULT MODE 1,8: the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2 (117 programs) gave what 8.00.00b7 gave, apart from two that list the pins, where pins 32, 33, 38 and 40 are now free (the plug-in module reserved them), the board's own options, and the version; the PicoMite tests the same (the AFFINE and SPAN test picks its cases at random: no wrong pixel); the crash tests all passed. The corpus (248 programs, one new): 235 the same, the rest only in the times and speeds they print (within 1%), a Wi-Fi scan's signal strengths, and two that read files the other card had. The PicoMite's test files (61): 57 the same, three only in their times and the version, and FishFeeder, which now gets as far as BACKLIGHT, a PicoMite command the Colour Maximite 2 does not have, where it stopped before on a pin the plug-in module had reserved. SP Tools 686 of 727, as before.
- **The programs:** the whole zip fetched onto the card by its own curl.app from a PC on the network (354 files, 119MB, in 141 seconds), every file the right size. Each program started once from the prompt with no error, the web browser, Hexen, CP/M and the internet radio among them; the Amiga asked for the Kickstart a user supplies, as its chapter says.
- **The C compiler:** twelve test programs compiled; eleven gave the interpreter's output byte for byte, among them MM.VER (8.000051 both ways) and DIM ... LENGTH with initial values; the twelfth, with 1,100 names, compiled and gave the right answer, where the interpreter itself stops at its 1,025th with "Not enough Global variable memory". The guide's shapes.c compiled and ran.
- **curl's tests:** 41 of 41. **The network:** nine downloads of 8MB in a row at about 2.2MB a second, the board answering pings after each, and a 1MB file of random bytes sent by TFTP and read back identical. Before, on the build with the module's bus at 30MHz alone: 30 such downloads at 2.3MB a second with no error on the bus. **TLS:** WEB OPEN TLS CLIENT to example.com and WEB TCP CLIENT REQUEST brought the whole page.
- **Bluetooth** on the module on the board: BLUETOOTH SCAN found the two Bluetooth audio devices nearby.
- **A library** with `Open f$ For Input As #9` in lower case loaded and ran.
- **An ST-Link connection** (see the module's clock, above): one while the network was idle, and one every 1.5 seconds through a restart, each with the network carrying on.

On a **Generation 2** (480MHz, with the plug-in Wi-Fi module and Bluetooth on: OPTION RADIO BOTH, its sound to a Bluetooth speaker; the console at 460800 baud), written over 8.00.00b7. Its options came back unchanged.

- **The test suites,** in OPTION DEFAULT MODE 1,8, compared with 8.00.00b7's run on a Generation 2: the thread tests match (OFF, ON and SHADOW); tests/cmm2 115 of 117 the same (the other two print the version); the PicoMite tests the same (the AFFINE and SPAN test's random cases: no wrong pixel); the crash tests all passed; the corpus 236 of 247 the same, the rest only in their times (within 1.5%), a Wi-Fi scan's signal strengths and a file from the card; the test files 57 of 61 the same, the rest in their times and the version (RamImageSlotTest loaded its picture into RAM in 66ms, where it took 60); SP Tools 686 of 727.
- **The programs:** the zip fetched onto the card by curl.app (in 184 seconds), every file the right size. Each program started once from the prompt with no error, the web browser, Hexen, CP/M and the internet radio among them; the Amiga asked for the Kickstart a user supplies.
- **The C compiler:** as on the Generation 3, eleven of the twelve test programs gave the interpreter's output byte for byte, and the one with 1,100 names compiled and gave the right answer.
- **curl's tests:** 41 of 41. **The network,** with Bluetooth on: nine downloads of 8MB at about 0.5MB a second, the board answering pings after each; the 1MB file sent by TFTP and read back identical.

On a **Generation 1** (400MHz, with the plug-in Wi-Fi module and Bluetooth on: OPTION RADIO BOTH; OPTION COMPILE ON; the console at 115200 baud). Its options came back unchanged.

- **The update from 8.00.00b7,** as a user does it: 8.00.00b7 written fresh, this board's options file (saved under 8.00.00b2) loaded, a library (using EOF( LOF( INPUT$( ) loaded and saved to a .lib file, OPTION DEFAULT MODE 1,16 set, and the options saved; then 8.00.00RC1 written without a full erase. The library was back once the options file was loaded, and worked; the .lib file loaded and worked; the options came back with the default mode as 1,16 (8.00.00b7's colour depth in the new form). The library's function that opens a file, written in lower case, gave "File access mode" under 8.00.00b7 and from the library kept through the update, and worked once the library was loaded again from its file.
- **The test suites,** under the board's own options, compared with 8.00.00b7's run on a Generation 1 with Wi-Fi only: the thread tests match (OFF, ON and SHADOW); tests/cmm2 115 of 117 the same (the other two print the options and the version); the PicoMite tests the same; the crash tests all passed; the corpus 236 of 247 the same, the rest only in their times (within 2%), a Wi-Fi scan's signal strengths and a file from the card; the test files 55 of 61 the same, three differing only in the free memory that Bluetooth takes (64KB), the rest in their times; SP Tools 686 of 727.
- **The programs:** the zip fetched onto the card by curl.app (in 342 seconds), every file the right size. Each program started once with no error, zeptoforth with its Generation 1 file; Quake, the Amiga and the web browser refused with "Needs a G2", as they should. MicroPython, the first started after the card was filled, stopped with "Needs 3500 KB, 2674 KB free in one block", and started after a restart (the known problem below).
- **curl's tests:** 41 of 41. **The network,** with Bluetooth on: nine downloads of 8MB at about 0.46MB a second, the board answering pings after each; the 1MB file sent by TFTP and read back identical.
- **The C compiler:** with Bluetooth on, the cc.app first posted stopped a BASIC program with "mmbc: out of memory", 8.00.00b7's cc.app too. With Bluetooth off it compiled DIM ... LENGTH's test, and the program ran right.
- **cc.app of 8 December,** on this board: with Bluetooth on, a small program, which the cc.app first posted stopped, and one of 4,254 lines (106KB) compiled, and each gave the interpreter's output; with Bluetooth off (OPTION RADIO WEB) both compiled again, and the compiled programs gave the same output. CC as a statement in a program compiled the small one too.

## Known problems

- **The web browser is new.** It has been used on a Generation 2 and a Generation 3. Some tearing of the picture remains while a page loads. Some pages put parts over each other. Dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen is new,** and has been played only in its demo version: saving, loading and the hubs' travel between maps have not yet been tried with a full hexen.wad.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN in a compiled program** stop it with "not available on this machine": the firmware's commands read BASIC arrays, which a compiled program does not have. The interpreter runs them as before.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE) in a compiled program:** CC refuses STACK FREE, and takes THREAD FREE as MM.INFO(THREAD n) with FREE a variable, so it gives a wrong answer without an error (a compiled program has no threads).
- **WEB SCAN in a compiled program** prints "Performing wifi scan" and finds nothing: a compiled program has no way to the firmware's network yet.
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; the firmware starts it again, and the network carries on, but a connection made in the middle of a busy download can leave it needing a restart (two of five tries survived one).
- **Threads are new.** They have run their tests on all three generations, but few programs have been written for them yet.
- **Loadable programs, the C compiler's programs and MicroPython do not use threads.**
- **A statement that takes a long time holds every thread** until it ends: a COPY of a big file, LOAD PNG, the SD card's and USB drive's transfers.
- **Opening the console's own port as COM1 or COM2 under OPTION CONSOLE PORT** in a program has not been tried on a board since 8.00.00b3's OPTION CONSOLE change.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms without letting the MOD player in.
- **FRAMEBUFFER WARPV a column at a time over a whole 800 x 600 page** is slow, and so is AFFINE of a large page in the 12 and 16-bit depths on a Generation 1.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **A Bluetooth keyboard does not type into a loadable program,** and a Bluetooth speaker does not play its sound.
- **The Bluetooth serial device:** a Bluetooth LE module passes on only part of a long burst at 115200 baud (the module's limit): send in pieces or more slowly.
- **MicroPython on a Generation 1** has about 1.6MB for Python; two of the book's games can run out of memory after the examples before them in one long session (each runs after Ctrl-D).
- **The WebMite's own example programs** have not all been tried yet.
- **The mouse changes** were tried with a USB mouse on a Generation 2; a PS/2, I2C or Bluetooth mouse only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

## The manuals

- **The User Manual** is for 8.00.00RC1. New in it: OPTION DEFAULT MODE's font (OPTION DEFAULT MODE, OPTION LIST and MODE), and CONTROLLER MOUSE, MOUSE INTERRUPT and MOUSE() with a USB or Bluetooth mouse on any channel (the commands, the functions, the chapter Keyboard, Mouse and Gamepad and the chapter Bluetooth).
- **The App User Guide:** the chapter Internet Radio, and the zip's name.
- **Colour Maximite 2 Loadable Programs** and **the C Compiler guide:** the version and the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and the Stepper reference** are unchanged.

## Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code: the TCP client's change is the PicoMite's. The programs' licences are as in 8.00.00b7's notes; the internet radio's (MIT), dr_mp3's (public domain or MIT No Attribution) and the Helix AAC decoder's (the RealNetworks Public Source License) are in the zip's licences folder, and the App User Guide's Appendix A lists them. The licences of the WiFi and Bluetooth code in the firmware are as in 8.00.00b5's notes: BTstack's and the cyw43-driver's copy allow use "solely for personal benefit and not for any commercial purpose".
