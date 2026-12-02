# Colour Maximite 2: MMBasic 8.00.00b6 (beta) release notes

*28 November 2026. Compared with 8.00.00b5, the last version released (its .bin as replaced on 26 November).*

This is the sixth beta of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum. 7.00.00RC6 remains the last release of version 7.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00b6 brings:

- **A web browser.** browser.app shows web pages on the Colour Maximite 2's own screen, with their pictures and layout, and follows links with the mouse. It is NetSurf, a browser made for small computers, and needs a Generation 2 or 3 and the Wi-Fi module. It is in the programs zip, with its own chapter in the App User Guide.
- **curl.** curl.app is the curl of every other computer (8.23.0): it fetches files and pages over HTTP and HTTPS, and sends forms and data. It runs on every generation with the Wi-Fi module.
- **The Wi-Fi under load.** A long download, or a page with many pictures, could stop the network until a restart. The cause, a timing fault on the module's bus, is fixed, and the network keeps going while a loadable program runs.
- **LOAD JPG reads progressive JPEG files,** the kind most web sites and many cameras now make.
- **OPTION DEFAULT MODE n, 16:** a default mode in 16-bit colour, for the prompt, EDIT, FM and RUN.
- **SORT is a merge sort:** 20,000 numbers in 80 milliseconds, where they took 38 seconds on a Generation 1, with the same result.
- **THREAD YIELD for CSUBs:** a CSUB can let the other threads run while it works, as on the PicoMite.
- **Fixes:** ON KEY after an error, THREAD EXIT in an interrupt routine, a thread's turns when another thread's interrupts come often, LOAD JPG of a greyscale picture, OPTION SD TIMING FAST with a program in memory, and others below.

## Before you update

**From 8.00.00b5:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved under 8.00.00b5 loads into 8.00.00b6 (and one saved under 8.00.00b2 did, on a Generation 2). The options now keep the colour depth of OPTION DEFAULT MODE, so they are of a newer form: keep the file saved under 8.00.00b5 for going back. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept and works as before, and .lib files and flash slots saved by 8.00.00b5 load: no command or function has been added, so no token has moved. The loadable programs' services have grown to version 23 (pictures): every program that ran on 8.00.00b5 runs unchanged.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00b6_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00b6 too.

**Going back to 8.00.00b5:** write it as you wrote this one, and OPTION DISK LOAD the options file saved under 8.00.00b5. The web browser needs 8.00.00b6, and a CSUB that calls CSubYield needs it too.

CMM2_Programs_8.00.00b6.zip holds 8.00.00b5's programs, with two new ones, the web browser (the browser folder) and curl (the curl folder), and a new vt100.app: see The programs.

## What is new

### The web browser

browser.app shows web pages from the internet on the Colour Maximite 2's own screen. It is NetSurf, a browser written for small computers, with the Colour Maximite 2's screen, keyboard, mouse and network, and it needs a Generation 2 or 3, the Wi-Fi module and OPTION WIFI. Copy the browser folder from the zip to A:/browser, set a mode with 16-bit colour, and run it:

```
MODE 9,16
RUN "A:/browser/browser.app"
```

It opens with mather.host; RUN "A:/browser/browser.app", address goes straight to another page. Links are followed with the mouse, the wheel and the keys scroll, forms and search boxes work, and a link to a file saves it in A:/downloads. Ctrl-C, or the button at the right of its bar, ends it.

- **It draws** pages written in HTML and CSS, including the CSS that sites use today (CSS variables, flexible boxes, calc(), clamp(), min() and max()), and pictures in JPEG (progressive too), PNG, GIF, BMP and SVG. Its text is in the DejaVu fonts, read from the card into the display memory.
- **It has no JavaScript.** Pages built by JavaScript show little or nothing; Wikipedia, mather.host and many news and information sites work well.
- **It has about 20MB for a page.** A page that needs more is stopped with a page that says so, and the browser carries on.
- **It decodes JPEG and PNG pictures with the firmware's own decoders,** LOAD JPG's and LOAD PNG's, through the new services below.

The App User Guide's new chapter The Web Browser has the rest. mather.host, the browser's home page, has been made to look right in it.

### curl

curl.app is curl 8.23.0, the command-line tool of almost every other computer, with the same options: `RUN "A:/curl/curl.app", -o page.html https://example.com/` saves a page; forms, uploads, headers, cookies, resumed downloads and option files (-K) work as elsewhere. HTTPS sites are checked against cacert.pem, beside it. It runs on every generation with the Wi-Fi module and firmware 8.00.00b2 or later. Its chapter in the App User Guide has examples, curl's error codes and what it leaves out (FTP and the other protocols, HTTP/2).

### The network

- **The network no longer stops under load.** A long download (curl, or the web browser's pictures) could stop the network until a restart, after anything from 400KB to tens of megabytes. When the processor selected the module, it started the bus's clock while the module's chip was still driving the data line, and now and then the chip took a command wrongly and its firmware stopped. The firmware now waits a microsecond before the clock starts, and the module's bus runs at 24MHz (20MHz on a Generation 1). On a Generation 3, eight downloads of 8MB in a row from a PC on the network, and the web browser loading six sites three times over, ran without a fault, and so did eight such downloads on a Generation 1 and on a Generation 2, and the browser on a Generation 2 (see Tested).
- **The network keeps going while a loadable program runs.** The firmware looks after it every 5 milliseconds while the program computes, so a program that uses the network (the browser, curl) does not lose what arrives while it is busy, and the connection stays up under any program. A BASIC program's WEB interrupts still wait until the program ends.
- **Downloads are faster:** about 1.5MB a second from a PC on the network into a program on a Generation 3, 1.3MB a second on a Generation 1. A Generation 2 with Bluetooth on as well (OPTION RADIO BOTH, its sound on a Bluetooth speaker) managed 0.35 to 0.75MB a second; it was not tried with Bluetooth off.

### Pictures

- **LOAD JPG reads progressive JPEGs.** A progressive picture is read into memory whole before it is drawn: about 3 bytes for each pixel of a colour picture, so a 1920 x 1080 photograph needs about 6MB of free memory ("Not enough memory for this progressive JPEG" if it is not there). Baseline JPEGs load as before.
- **Loadable programs can decode JPEG and PNG pictures** with the firmware's own decoders (services version 23: picture_info and picture_decode), a row at a time, scaled down 2, 4 or 8 times for a JPEG. The Loadable Programs guide describes them.

### OPTION DEFAULT MODE n, 16

OPTION DEFAULT MODE now takes the colour depth as well: `OPTION DEFAULT MODE 9,16` makes the default mode 1024x768 in 16-bit colour. The prompt, EDIT, the file manager, RUN and the start-up then use it, so a program that draws in 16-bit colour (the web browser) needs no MODE of its own, and the monitor is not switched twice for every run. OPTION LIST shows `Default mode 9,16`. The depth is 8, as before, when it is left out; modes 15 and 16 take 8 only.

The display is now given the memory bus first, ahead of the processor and the DMA2D, so a loadable program running from the SDRAM tears the picture much less in the 16-bit modes.

### SORT

SORT is now a stable merge sort. 20,000 numbers take about 80 milliseconds (20,000 floats took 38 seconds on a Generation 1), strings about the same, and 100,000 numbers less than half a second. The result is the same as before, element for element, and the index array the same. It takes 8 bytes an element from the free memory while it works; without that, it sorts as before.

### Threads

- **THREAD YIELD for CSUBs.** A CSUB is one statement, so the other threads waited until it returned. A CSUB can now call CSubYield (at 0x08000384 in the Colour Maximite 2's table, 0x1C0 in the PicoMite's layout) to let them run, as on the PicoMite. It does nothing when there are no threads, inside THREAD HOLD or in an interrupt routine.
- **The MMBasic Threads User Manual** (the new name of the Threads User Manual) covers the PicoMite's threads as well, with the differences marked.

### Fixes

- **ON KEY k** stayed armed after a program stopped with an error, so the key typed at the prompt went missing, and a later program with no ON KEY of its own stopped at that key with "Invalid character" (issue #8). It now ends with the program, however it ends, and RUN starts without it.
- **THREAD EXIT in an interrupt routine,** or THREAD STOP of the routine's own thread, left the interrupt unfinished: no other thread ran and no interrupt came for the rest of the run (issue #14). Both are now "Invalid in an interrupt routine"; a routine ends its thread by setting a flag that the thread's loop tests. THREAD STOP of another thread from a routine works as before.
- **A thread whose interrupts came often** (SETTICK 1 or 2) could take the others' turns, and the main program's PAUSE never ended (issue #15). The turns now go round in order, whatever is run out of turn, and an interrupt's routine gives the thread it interrupted the rest of its turn.
- **A program stopped inside an interrupt routine handed to a thread** could leave the threads' records in use for the next RUN.
- **LOAD JPG of a greyscale picture** came out garbled and could write past its memory. It now matches other decoders.
- **LOAD PNG** uses 5.6KB less of the stack (its tables are in its memory block), and small files load 10-14% faster.
- **OPTION SD TIMING FAST** typed with a program in memory, or OPTION DISK LOAD of options with it on a board set to NORMAL, hung the board at the restart (in every version since 8.00.00b1). The restart writes the program in memory to the card, and the new timing reached the card at once, through a port not yet set up for it. The program was lost, and a reset brought the board back with the option set. The card now keeps its timing until the restart, and the program is there after it.
- **SPI OPEN and SPI2 OPEN** chose the clock from a table made for another clock, and often gave half the speed asked for (12MHz asked gave 6MHz). They now give the fastest of the port's speeds that is not faster than the speed asked (see What behaves differently).

## What behaves differently

- **SPI OPEN and SPI2 OPEN's speeds:** the clock is now the fastest the port can make that is not above the speed asked for: on a Generation 2 or 3 24MHz, 12MHz, 6MHz and so on (the 48MHz clock divided by 2 to 256), on a Generation 1 20MHz, 10MHz and so on. 8.00.00b5 often gave half of what was asked (6MHz for 12MHz, 750KHz for 1.5MHz). A device that worked only because its clock was slower than asked may need a lower speed in SPI OPEN. Appendix D lists the speeds.
- **JSON$()** reads at most 64 levels of nesting (it was 100). Web services' data nest 3 to 8 levels.
- **A recursive FUNCTION can go deeper again:** the stack check keeps 4.5KB free (it was 6KB in 8.00.00b5), so about 22 levels in the main program with OPTION COMPILE OFF, and 15 in a thread of the default size.
- **THREAD EXIT, and THREAD STOP of its own thread, in an interrupt routine** are errors (see Fixes).
- **The network keeps going while a loadable program runs** (see The network).

## Structural changes

For those who build the firmware or study its source:

- **The Wi-Fi module's bus** (Src/net/cyw43_bus_cmm2.c): chip select held low 1 microsecond before the clock starts (CS_SETUP_NS); every transfer polled, the receive phase paused by the hardware (MASRX) when the processor is late; the chip in its high-speed mode at 24MHz (SPI2_HS_HZ), 12MHz while it starts. SPI1-3's kernel clock stays PLL1Q: 48MHz, 40MHz on a Generation 1 (it was the HSI's 64MHz in development, which put OPTION SD TIMING FAST's SPI3 at 32MHz). A Generation 3 V1.2's on-board module is on SPI6, at 7.5MHz, not yet tried with a module fitted.
- **cyw43-driver** (Middlewares/Third_Party/cyw43-driver, CMM2_SOURCE.md): a read that comes back empty is tried again at the next poll, and the frame dropped after eight; a header mismatch ends the frame. The radio's log (cyw43_log, a 4KB ring read through the debugger) records the driver's warnings with the polls' timing.
- **The network pump for loadable programs** (Src/net/LoaderNet.c, Loader.c, Timers.c): every 5 milliseconds the 1 millisecond tick raises SWPMI1's interrupt, the lowest of all; when the program is in its own code it is sent on through the pump in thread mode, as if it had called net_poll there. The interrupt itself does no network work, and the radio is never polled from an interrupt. Long file reads and writes go in 16KB pieces with the pump between them, and a program's load pumps as it reads.
- **The loader's services, version 23:** picture_info and picture_decode (Inc/cmm2img.h), on LOAD JPG's picojpeg and LOAD PNG's upng. picojpeg has progressive decoding (decodeNextMCUProgressive, its coefficients in a store from the pjpeg_alloc hook); upng decodes from memory (upng_new_from_bytes) with its memory from the caller (upng_alloc, upng_release), and its Huffman tables are in its block, not on the stack.
- **The options record** is layout 6: ModeDepth, OPTION DEFAULT MODE's depth (DefaultDepth() wherever the default mode is set). LoadOptions gives an older record 8, and OPTION DISK LOAD takes a layout 5 file.
- **The display's priority:** the LTDC's read QoS in the AXI interconnect is 15 from the start-up.
- **SORT:** MergeSort in Src/MM_Misc.c (bank 2), the bubble sorts' own comparisons, then the elements moved along the permutation's cycles; tests/cmm2/sortmix.bas checks it against the bubble sort's results.
- **CSubYield** is in the CSUBs' call table at 0x08000384 (ARMCFunctions.h), and at 0x1C0 in the PicoMite's layout (CallTable.h).
- **The stack guards** STACK_GUARD and THREAD_GUARD are 4.5KB; CJSON_NESTING_LIMIT is 64.
- **SPI.c** works out SPI OPEN's divider from the kernel clock (SpiPrescaler).
- **The SD card's timing** (Src/mmc_stm32.c, main.c): SDspeedRun, OPTION SD TIMING as the start found it, in place of Option.SDspeed wherever the driver chooses SPI3 or the bit-banged path.
- **Unchanged:** the tokens (image format 7).

## The programs

CMM2_Programs_8.00.00b6.zip is 8.00.00b5's zip with:

- **browser (new):** browser.app, cacert.pem, res (NetSurf's pages, style sheets and settings) and fonts (eight DejaVu faces). Copy it to A:/browser. It needs a Generation 2 or 3, the Wi-Fi module and 8.00.00b6. Built from apps/browser: NetSurf and its libraries at pinned commits, with the patches in apps/browser/patches.
- **curl (new):** curl.app and cacert.pem (Mozilla's list of certificate authorities, from curl.se). Copy it to A:/curl.
- **vt100/vt100.app:** a character left on the row above after a scroll (issue #12), and a double-width line's right half drawn single-width over its text (issue #13), are fixed.
- **licences:** the browser's and curl's licences are added.
- **README.txt** for this version.

Every other program is the file of 8.00.00b5's zip: none has changed. zeptoforth's console shares the terminal's code, but zeptoforth.app is still 8.00.00b5's: its saved images would have to be made again with a new one, so the terminal's two fixes reach it in a later release. micropython.app is the same build (its source has not changed since 18 November).

## Tested

**The release file on a Generation 1** (400MHz, with the plug-in Wi-Fi module and OPTION WIFI set: it joined at start-up), written fresh. The options file saved under 8.00.00b5 loaded back unchanged.

- **The test suites,** run under the options 8.00.00b5's run on this board had (OPTION SD TIMING FAST, DEFAULT MODE 8, MAXCTRLS 20) and compared with that run byte for byte:
  - tests/cmm2 (117 programs, one new: the SORT test, which passed). 112 of the other 116 gave exactly what they gave under 8.00.00b5. The other four differ as intended: JSON$() stops at 64 levels where it went to 100, the recursion test goes 20 levels deep where it went 18 (the smaller stack guard), and two print the version.
  - the PicoMite tests (6 programs): the same, apart from the AFFINE and SPAN test, which picks its cases at random (no wrong pixel in either run).
  - the crash tests: all passed.
  - the corpus (212 programs that 8.00.00b5 ran): 202 the same; nine differ only in the times or speeds they print, all within 3%; one is a test that has itself changed since. Of the 33 programs added to the corpus since then (most of them thread tests from the C translator's side), 25 match; three use what the Colour Maximite 2 does not have (the PicoMite's framebuffer 2, a PC's serial ports, FORMAT$'s C formats), three are refused with other words (an error in a thread is reported with its line numbers here), one waits for a second line of input the test runner cannot see is wanted, and one uses `THREAD SIZE , 48`, with the stack left out, which is "Syntax" here.
  - the PicoMite's test files (61 programs): 56 the same, five differing only in times, the version and the free memory (which the thread tests' OPTION COMPILE ON reduces by 1MB until the next restart, as before).
  - SP Tools: 686 of 727, the same results as under 8.00.00b5 (the rest need a USB flash drive).
- **Threads:** the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW.
- **The suites under this board's own options of today** (MODE 1, NORMAL SD timing, no MAXCTRLS), on the first build of 8.00.00b6 (the release file adds only the SD timing fix): the same, apart from the tests that need MAXCTRLS 20 or DEFAULT MODE 8 (the GUI controls and two that check a mode's size), which gave 8.00.00b5's output once those options were set.
- **OPTION SD TIMING** with a program in memory: FAST, NORMAL, and OPTION DISK LOAD of options with FAST in them each restart to the prompt with the option set and the program still there.
- **The update from 8.00.00b5,** as a user does it: 8.00.00b5 written fresh, a library (using EOF( LOF( INPUT$( ) loaded and saved to a .lib file, two options set (OPTION COLOURCODE OFF, OPTION DEFAULT MODE 8) and saved with OPTION DISK SAVE; then 8.00.00b6 written without a full erase, and the options loaded. The library was kept and worked, the .lib file loaded and worked, and the options came back (the default mode as 8 with 8-bit colour).
- **curl's tests** (every example of the App User Guide's curl chapter, against a test server on a PC and public sites, its error codes, Ctrl-C and a wrong clock): 41 of 41 passed, with the zip's curl.app. The board's clock had to be set first (WEB NTP): it was months behind, and HTTPS refuses a certificate that has not yet started.
- **The network under load:** eight downloads of 8MB in a row from a PC on the network, through curl.app's bench, each in 5.8 to 6.3 seconds (about 1.3MB a second), the board answering pings after each.
- **The programs,** each started once from the prompt: Doom (with Freedoom), the Apple //e, the CPC, the C64, vt100 and zeptoforth for the G1 (left by `bye` back to the prompt) started with no error; curl.app printed its version; Quake and the web browser refused with "Needs a G2", as they should. The other programs in the zip are 8.00.00b5's files, and the loader's services have only grown.

**The release file on a Generation 3** (V1.1, 480MHz, with the plug-in Wi-Fi module), written fresh. Its options came back unchanged.

- **Threads:** the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW. They are written for an 8-bit default mode (OPTION DEFAULT MODE 1,8). Left in this board's 16-bit default mode, three of them failed: one with "Colour mismatch with framebuffer" when it changed to MODE 1,8 with a 16-bit framebuffer open, and two on their timing.
- **tests/cmm2** (117 programs, the SORT test new and passing): 108 of the 116 that 8.00.00b5 ran gave exactly what they gave then. JSON$()'s 64 levels, the recursion test's 20 and the version differ as on the Generation 1; the JPEG test now loads the progressive picture that 8.00.00b5 refused; the GPIO names test passes where 8.00.00b5's run had an old copy of it; and the four that check the default mode's size gave 8.00.00b5's output in its DEFAULT MODE 8.
- **The PicoMite tests and the crash tests:** as under 8.00.00b5 (the AFFINE and SPAN test picks its cases at random, with no wrong pixel); the crash tests all passed.
- **curl's tests:** 41 of 41 passed.
- **The network under load:** eight downloads of 8MB in a row from a PC on the network, each in 5.0 to 5.4 seconds (about 1.5MB a second), the board answering pings after each.
- **The web browser** (in DEFAULT MODE 18,16, 1024x600 in 16-bit colour): mather.host, its Colour Maximite 2 page, Wikipedia's article on the Maximite, text.npr.org, lite.cnn.com and gnu.org, each loaded in full and the network up after each: the pages done in 7.0, 8.7, 11.1, 5.7, 6.0 and 23.3 seconds, using at most 5MB of the browser's heap. On the first build of 8.00.00b6 the same six ran three times over (18 loads) with the same times.

The first build of 8.00.00b6 ran curl's tests, the downloads and the browser on this board as well, with the same results.

**The release file on a Generation 2** (480MHz, with the plug-in Wi-Fi module and Bluetooth on: OPTION RADIO BOTH, its sound on a Bluetooth speaker; the console at 460800 baud), written over 8.00.00b2. The options file saved under 8.00.00b2 loaded back unchanged (OPTION COMPILE ON, the baud rate, the radio and the rest).

- **Threads:** the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW: the first time threads have run on a Generation 2.
- **tests/cmm2** (117 programs) gave what the Generation 3 gave, apart from the Generation 3's full colour levels (three programs), the GUI test (this board has OPTION MAXCTRLS 20) and the two that print the board's name and options. **The PicoMite tests:** the same as the Generation 3's but for the board's name. **The crash tests:** all passed.
- **The programs:** the whole zip, fetched onto the card by curl.app itself from a PC on the network (261 files, 115MB, in about five minutes, each of the right size). Each started once from the prompt: MicroPython, Doom, ScummVM, the 386 PC (which booted FreeDOS), the C compiler (it compiled an example, which ran), the NES, Heretic, the Spectrum, the CPC, the C64, the Atari 8-bit, the Apple //e, vt100, zeptoforth, Quake, the BBC Micro, WordGrinder and sc-im started with no error; the SQL example printed its results; curl.app printed its version. The Amiga and the TRS-80 asked for the ROMs a user supplies, as their chapters say.
- **curl's tests:** 41 of 41 passed (the board's clock set by WEB NTP first: it was months behind).
- **The network under load:** eight downloads of 8MB in a row from a PC on the network, each in 10.5 to 22.4 seconds (0.35 to 0.75MB a second), the board answering pings after each.
- **The web browser** (MODE 9,16): the six sites of the Generation 3's test, each loaded in full and the network up after each, the pages done in 8.1, 6.2, 16.8, 4.1, 3.8 and 6.3 seconds.

## Known problems

- **STEPPER arcs (G2, G3) run faster than their feed rate** wherever they are not moving along an axis. The firmware holds the speed of the faster-moving axis to the feed rate, not the speed along the arc. Along an axis an arc goes at the feed rate; elsewhere it goes faster, up to 1.41 times the feed at 45° and about 1.11 times on average round a circle. No axis goes over its STEPPER AXIS maximum speed, but a cutter, laser or pen moves along an arc faster than programmed. Straight moves (G0, G1) are not affected. On a Generation 3, a semicircle of radius 50 mm at F3000 (50 mm/s) reached 70.3 mm/s and took 3.10 s, where a G1 line of the same length went at 49.7 mm/s and took 3.41 s. The STEPPER code is the PicoMite's, which has the same fault (PicoMite issue #161); it will be corrected there first and then here. The arc figures in Stepper_Reference.pdf (a circle of 36 G2 arcs at 73-98% of the feed) include this overspeed.
- **The web browser is new.** It has been used on a Generation 2 and a Generation 3 with the plug-in Wi-Fi module. Some tearing of the picture remains while a page loads. Some pages put parts over each other: gnu.org's fundraising banner of December 2026 draws its two buttons over its last lines of text. Dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Threads are new.** They have run their tests on all three generations, but few programs have been written for them yet.
- **Loadable programs, the C compiler's programs and MicroPython do not use threads.**
- **A statement that takes a long time holds every thread** until it ends: a COPY of a big file, LOAD PNG, the SD card's and USB drive's transfers.
- **No Generation 3 with the module on its board has been made yet.** Its path has run only in a test build that took a Generation 3 without the module for one with it.
- **Opening the console's own port as COM3** (or COM1 or COM2 under OPTION CONSOLE PORT) in a program has not been tried on a board since 8.00.00b3's OPTION CONSOLE change.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms without letting the MOD player in.
- **FRAMEBUFFER WARPV a column at a time over a whole 800 x 600 page** is slow, and so is AFFINE of a large page in the 12 and 16-bit depths on a Generation 1.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **A Bluetooth keyboard does not type into a loadable program,** and a Bluetooth speaker does not play its sound.
- **The Bluetooth serial device:** a Bluetooth LE module passes on only part of a long burst at 115200 baud (the module's limit): send in pieces or more slowly.
- **MicroPython on a Generation 1** has about 1.6MB for Python; two of the book's games can run out of memory after the examples before them in one long session (each runs after Ctrl-D).
- **The WebMite's own example programs** have not all been tried yet.
- **A Generation 3 can reset when its HDMI cable is unplugged.** The next board has a fix.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

## The manuals

- **The User Manual** is for 8.00.00b6. New in it: OPTION DEFAULT MODE's depth; LOAD JPG's progressive pictures; SORT's stability, speed and memory; JSON$'s limit of 64 levels; the stack's figures (Subroutines and Functions, Appendix R); THREAD EXIT and THREAD STOP in an interrupt routine; the network while a loadable program runs, and the web browser and curl (the WiFi chapter, the introduction and Appendix O); and SPI OPEN's speeds (Appendix D). It was built again from every chapter and reference section.
- **The MMBasic Threads User Manual** (before, the Colour Maximite 2 Threads User Manual) covers the PicoMite too, and has THREAD YIELD for CSUBs, THREAD EXIT in an interrupt routine and the new stack figures.
- **The App User Guide:** the new chapter The Web Browser, and curl's chapter brought up to date (Ctrl-C while it prints, option files written by PRINT #, file: addresses, more error codes).
- **Colour Maximite 2 Loadable Programs:** the services' version 23 (Pictures, in The Screen) and the network while a program runs.
- **The C Compiler guide:** the zip's name. The 386 PC Emulator guide and the Stepper reference are unchanged.

## Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code: the changes to picojpeg, upng and the cyw43-driver are noted beside them. The new programs bring their own: the web browser NetSurf (GNU GPL version 2) with its libraries (MIT), FreeType (the FreeType licence), the DejaVu fonts (their own free licence) and nanosvg (the zlib licence); curl (the curl licence), Mbed TLS (Apache 2.0), zlib, and Mozilla's certificate list (MPL 2.0). Each is in the zip's licences folder, and the App User Guide's Appendix A lists them. The source of each is named in its folder's make.py in the firmware's repository. The licences of the WiFi and Bluetooth code in the firmware are as in 8.00.00b5's notes: BTstack's and the cyw43-driver's copy allow use "solely for personal benefit and not for any commercial purpose".
