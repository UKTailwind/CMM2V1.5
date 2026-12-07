# Colour Maximite 2: MMBasic 8.00.00b7 (beta) release notes

*2 December 2026. Compared with 8.00.00b5, the last version released (its .bin as replaced on 26 November). 8.00.00b6 was prepared but not released: what it brought is here, with what has come since.*

*Updated 4 December 2026: the programs zip adds zip, unzip, gzip and tar (the zip folder), and the App User Guide has their chapter. Doom, Heretic, Hexen and Quake are replaced: an arrow held down to walk no longer stops when Shift is pressed to run. Updated 5 December 2026: the programs zip adds CP/M 2.2 (the cpm folder), and the App User Guide has its chapter. Updated 7 December 2026: the programs zip adds the internet radio (the radio folder), and the App User Guide has its chapter. The firmware is unchanged.*

This is the seventh beta of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum. 7.00.00RC6 remains the last release of version 7.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00b7 brings:

- **A web browser.** browser.app shows web pages on the Colour Maximite 2's own screen, with their pictures and layout, and follows links with the mouse. It is NetSurf, a browser made for small computers, and needs a Generation 2 or 3 and the Wi-Fi module. It is in the programs zip, with its own chapter in the App User Guide.
- **curl.** curl.app is the curl of every other computer (8.23.0): it fetches files and pages over HTTP and HTTPS, and sends forms and data. It runs on every generation with the Wi-Fi module.
- **Hexen.** hexen.app plays Hexen: Beyond Heretic from your own hexen.wad, on every generation.
- **zip, unzip, gzip and tar** (added 4 December): .zip, .gz, .tar and .tar.gz archives made and unpacked at the prompt or from a program, on every generation.
- **CP/M 2.2** (added 5 December): cpm.app runs CP/M's programs, with CP/M's own tools, Microsoft BASIC and assemblers on its drive A, the drives being folders on the SD card.
- **Internet radio** (added 7 December): radio.app plays internet radio stations and podcasts through the Colour Maximite 2's own sound, with the Wi-Fi module: the BBC's stations at their best rate, and from up to six hours back, so a concert can be heard from its start.
- **The Wi-Fi under load.** A long download, or a page with many pictures, could stop the network until a restart. The cause, a timing fault on the module's bus, is fixed, and the network keeps going while a loadable program runs.
- **The network's fixes from the WebMite review:** MQTT with no connection, DNS answers that come late, the web server's large pages and split requests, telnet, WEB PING and WEB UDP.
- **Long file names and damaged files.** A path of more than 127 characters is refused with a message, where it could overwrite memory; a damaged PNG, MOD, WAV, FLAC or sprite file is refused instead of being read wrongly.
- **STEPPER arcs at their feed rate** (Generation 2 and 3): an arc went up to 41% faster than programmed, and now also runs up to the slowest axis's maximum speed, not 70% of it.
- **MicroPython's SQL:** a large sort or index no longer runs out of memory, and Ctrl-C stops a long statement.
- **The C compiler** translates more of MMBasic: DIM ... AS, FORMAT$, #DEFINE, PLAY MODSAMPLE's new forms, FRAMEBUFFER CREATE 2 and LAYER TOP, and BLIT RESIZE.
- **LOAD JPG reads progressive JPEG files,** the kind most web sites and many cameras now make.
- **OPTION DEFAULT MODE n, 16:** a default mode in 16-bit colour, for the prompt, EDIT, FM and RUN.
- **SORT is a merge sort:** 20,000 numbers in 80 milliseconds, where they took 38 seconds on a Generation 1, with the same result.
- **THREAD YIELD for CSUBs:** a CSUB can let the other threads run while it works, as on the PicoMite.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE):** how much stack is left, and how much memory a new thread can have.
- **Fixes:** ON KEY after an error, THREAD EXIT in an interrupt routine, a thread's turns when another thread's interrupts come often, LOAD JPG of a greyscale picture, OPTION SD TIMING FAST with a program in memory, the prompt drawn on the status line, the console's port as COM3, THREAD SIZE with its first argument left out, Heretic's saved games, and others below.

## Before you update

**From 8.00.00b5:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved under 8.00.00b5 loads into 8.00.00b7. The options now keep the colour depth of OPTION DEFAULT MODE, so they are of a newer form: keep the file saved under 8.00.00b5 for going back. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept and works as before, and .lib files and flash slots saved by 8.00.00b5 load: no command or function has been added, so no token has moved. The loadable programs' services have grown to version 23 (pictures): every program that ran on 8.00.00b5 runs unchanged.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00b7_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00b7 too.

**Going back to 8.00.00b5:** write it as you wrote this one, and OPTION DISK LOAD the options file saved under 8.00.00b5. The web browser needs 8.00.00b7, and a CSUB that calls CSubYield needs it too.

CMM2_Programs_8.00.00b7.zip holds 8.00.00b5's programs, with new ones: the web browser (the browser folder), curl (the curl folder) and Hexen (the hexen folder); since 4 December, zip, unzip, gzip and tar (the zip folder); since 5 December, CP/M (the cpm folder); and since 7 December, the internet radio (the radio folder). It has new builds of vt100, Heretic, MicroPython and the C compiler too: see The programs.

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

### Hexen

hexen.app is Hexen: Beyond Heretic, from rh1tech's frank-idtech1 (Chocolate Doom's Hexen, made for small computers), on the same screen, keys and sound as Doom and Heretic. The game's data is not in the zip: copy your own hexen.wad (from the CD, or the GOG or Steam release) beside hexen.app, and:

```
CHDIR "A:/hexen"
RUN "hexen.app"
```

It takes about 9 seconds to load, then plays at the game's 35 frames a second on a Generation 2 (about 31 with its music on). It keeps its settings and saved games in an idtech1 folder beside it. The 4-level demo version of hexen.wad works too, but it may not be given out, so it is not in the zip. On a Generation 1 its timed demo, with the sound off, ran at 88 frames a second (110 on a Generation 2); only the demo's levels have been tried there.

### The C compiler

CC translates more of MMBasic, the translator being brought up to the one on the PicoMite computer (PC3):

- **DIM, LOCAL and STATIC ... AS INTEGER a, b** (AS before the type), which was not translated, and under OPTION DEFAULT FLOAT gave a wrong answer.
- **FORMAT$** exactly as the firmware's.
- **#DEFINE,** with #INCLUDE, as the loader has them (an #INCLUDE may name a drive).
- **PLAY MODSAMPLE**'s rate and pan, LOOP, and PLAY MODSAMPLE CHANGE and STOP, run by the firmware as written. LOOP, CHANGE and STOP were taken as variables, so `PLAY MODSAMPLE 10, 1, LOOP` played without looping.
- **FRAMEBUFFER CREATE 2, LAYER TOP, COPY and MERGE** act as in the interpreter: a compiled program's layer is shown over the screen, and MERGE puts framebuffer 2 over F.
- **BLIT RESIZE** is run by the firmware. It was translated wrongly ("BLIT 00,0,...").
- **Print Screen** under OPTION PRINTSCREEN ON saves the screen, as the interpreter does.

### The network

- **The network no longer stops under load.** A long download (curl, or the web browser's pictures) could stop the network until a restart, after anything from 400KB to tens of megabytes. When the processor selected the module, it started the bus's clock while the module's chip was still driving the data line, and now and then the chip took a command wrongly and its firmware stopped. The firmware now waits a microsecond before the clock starts, and the module's bus runs at 24MHz (20MHz on a Generation 1). On a Generation 3, eight downloads of 8MB in a row from a PC on the network, and the web browser loading six sites three times over, ran without a fault, and so did eight such downloads on a Generation 1 and on a Generation 2, and the browser on a Generation 2 (see Tested).
- **The network keeps going while a loadable program runs.** The firmware looks after it every 5 milliseconds while the program computes, so a program that uses the network (the browser, curl) does not lose what arrives while it is busy, and the connection stays up under any program. A BASIC program's WEB interrupts still wait until the program ends.
- **Downloads are faster:** about 1.5MB a second from a PC on the network into a program on a Generation 3, 1.3MB a second on a Generation 1. A Generation 2 with Bluetooth on as well (OPTION RADIO BOTH, its sound on a Bluetooth speaker) managed 0.35 to 0.75MB a second; it was not tried with Bluetooth off.
- **The WebMite review's fixes** (Gerad's review of the PicoMite WebMite 7.00.00, made there first):
  - **MQTT:** PUBLISH, SUBSCRIBE and UNSUBSCRIBE with no connection say "MQTT not connected" (they could stop the firmware); a topic or message too long is refused; a refused subscription is an error; a long message comes whole, with one interrupt.
  - **DNS:** an answer that comes after its lookup has given up is ignored; it could write into memory already freed.
  - **The web server:** a request that comes in several pieces is read whole; WEB TRANSMIT PAGE stops with "Page too large for its buffer" where it overran, and a file it could not open gives a 404; a file left open by an error in a page's {expression} is closed.
  - **Telnet:** its commands are skipped wherever they come, also when a packet is in pieces.
  - **WEB PING** stops at Ctrl-C; **WEB UDP SEND** reads its port before it sends.
  - **OPTION WIFI** refuses an address, mask or gateway too long for its field.
- **A TLS write of more than 2,048 bytes** sent its first part twice. Nothing in the firmware writes that much at once over TLS, so nothing was seen; it was found from the same fault on the PicoMite computer (PicoMite issue #168).

### Files

- **Paths of more than 127 characters,** the length the manual gives, are refused with "Filename > 127 characters" (or "Filename/Pathname > 127 characters" when a folder and a name together are too long). A longer name, from a PC or a deep folder, was copied into buffers without a check, and could overwrite memory or stop the board; CHDIR ".." at a drive's root wrote below its buffer. DIR$, FILES, CHDIR, COPY, KILL, RUN, #INCLUDE, MM.INFO's file functions, the web server and TFTP are checked. With file errors not stopping the program (TFTP, the file manager), a name too long is a file error.
- **Damaged files** are refused: a PNG wider than 16384 pixels, a sprite file taller than 32767 rows, a MOD file whose song is empty, longer than 128 or names a pattern of 128 or more, and a WAV or FLAC file with no channels or a rate of 0. PLAY EFFECT checks its WAV file as PLAY WAV does. BLIT MEMORY's long rows no longer use 16KB of the stack.

### STEPPER

**Arcs (G2, G3) run at their feed rate.** The firmware held the speed of the faster-moving axis to the feed rate, not the speed along the arc, so wherever an arc was not moving along an axis it went faster than programmed: up to 1.41 times the feed at 45° and about 1.11 times on average round a circle (8.00.00b5's notes have it as a known problem; PicoMite issue #161). Each piece of an arc is now timed by its length along the path. A semicircle of radius 50mm at F3000 (50mm/s) now takes 3.40 seconds, about 51mm/s along the arc, where it took 3.10 seconds at up to 70mm/s. No axis goes over its STEPPER AXIS maximum speed, as before.

**An arc is no longer held to 70% of its axes' speed.** It was also held to 70% of the lowest of its axes' maximum speeds, a margin for the uneven steps the fix above has made even; it now goes up to that speed itself (the PicoMite's 067ac2816). With both axes at 6000mm/min and 1000mm/s^2, a semicircle of radius 50mm at F6000 or F9000 takes 1.68 seconds at 100mm/s, where it took 2.33 seconds at 70mm/s. An arc is still held to 70% of sqrt(a x r), so that the axes can turn it: at 200mm/s^2 the same semicircle runs at 70mm/s, as before.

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
- **MM.INFO(STACK FREE)** is the stack left before "Stack overflow", in bytes, in the main program or in the thread that asks: about 19KB at the main program's top level, about 13.5KB at the start of a default thread, and about 1.1KB less for each level of a FUNCTION that calls itself. Near the limit it can read a little below 0, as the check is made as each expression starts.
- **MM.INFO(THREAD FREE)** is the largest block of memory a thread can be given, in bytes: a thread's record always comes from the SDRAM, and its stack too when the processor's own memory has too little to spare, so THREAD START fails with "Not enough memory for a thread" only when this is smaller than what it needs. MM.INFO(HEAP) adds up every free piece of both memories, so it is not the figure to test. (The PicoMite has both too, from its 8.00.00b6, where a thread's memory comes from its SRAM alone.)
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
- **The prompt on the status line.** With the status line on (OPTION STATUS ON, as it is unless turned off), a program that ended on the row above the status line left the prompt, and the cursor, on the status line itself, until the next command. The prompt now always starts above it.
- **Heretic's saved games** could not be saved: the game's saves folder (heretic/saves, beside the game) was never made. It is made at the start (see The programs).
- **The console's port as COM3:** after OPTION CONSOLE SCREEN, a program's OPEN "COM3:..." still said "Serial Console must be disabled", as an old check also tested the saved option, so only OPTION CONSOLE SAVE freed the port. The manual's way now works: OPTION CONSOLE SCREEN in the program, then COM3 at any speed, and the console comes back when the program ends, at its own speed, however it ends.
- **THREAD SIZE , 48** (the stack left out, the locals given) was "Syntax": the argument list makes no empty argument before a leading comma. It is put back, as the PicoMite does, so the first argument may be left out.
- **A sound stopped while it was heard** ended with a click: a "tut" before each note of a tune played by PLAY SAMPLE, whose next note stops the last one in its release, and the same at PLAY STOP, at a new sound started over one playing, and at a program's end. The firmware held the DACs' last value and took it to the midpoint over 2ms; a Generation 3's HDMI sound never had even that ramp, and stepped from the last value, or went straight on into the next sound, so the click was loudest there. The sound itself now fades out over 5ms, on the DACs, HDMI and Bluetooth alike.

## What behaves differently

- **SPI OPEN and SPI2 OPEN's speeds:** the clock is now the fastest the port can make that is not above the speed asked for: on a Generation 2 or 3 24MHz, 12MHz, 6MHz and so on (the 48MHz clock divided by 2 to 256), on a Generation 1 20MHz, 10MHz and so on. 8.00.00b5 often gave half of what was asked (6MHz for 12MHz, 750KHz for 1.5MHz). A device that worked only because its clock was slower than asked may need a lower speed in SPI OPEN. Appendix D lists the speeds.
- **STEPPER arcs** take longer than in 8.00.00b5 wherever they were too fast, and less time where the 70% limit held them back (see STEPPER): a program timed to the old arcs, or a feed rate chosen to make up for them, may need changing.
- **Heretic keeps its settings beside the game** (heretic.cfg in the folder it is started from), not at the card's root: an A:/heretic.cfg from before can be moved into A:/heretic.
- **A path of more than 127 characters** is an error (see Files), where it went on and could overwrite memory.
- **Damaged media files** (see Files) are errors where they were read wrongly.
- **MQTT commands with no connection** say "MQTT not connected"; **WEB TRANSMIT PAGE** of a page too large for its buffer says "Page too large for its buffer"; **OPTION WIFI** with a field too long is refused.
- **A compiled program's FRAMEBUFFER LAYER** is shown over the screen and MERGE puts framebuffer 2 over F, as in the interpreter (see The C compiler); it was merged only by MERGE.
- **JSON$()** reads at most 64 levels of nesting (it was 100). Web services' data nest 3 to 8 levels.
- **A recursive FUNCTION can go deeper again:** the stack check keeps 4.5KB free (it was 6KB in 8.00.00b5), so about 22 levels in the main program with OPTION COMPILE OFF, and 15 in a thread of the default size.
- **THREAD EXIT, and THREAD STOP of its own thread, in an interrupt routine** are errors (see Fixes).
- **The network keeps going while a loadable program runs** (see The network).

## Structural changes

For those who build the firmware or study its source:

- **The Wi-Fi module's bus** (Src/net/cyw43_bus_cmm2.c): chip select held low 1 microsecond before the clock starts (CS_SETUP_NS); every transfer polled, the receive phase paused by the hardware (MASRX) when the processor is late; the chip in its high-speed mode at 24MHz (SPI2_HS_HZ), 12MHz while it starts. SPI1-3's kernel clock stays PLL1Q: 48MHz, 40MHz on a Generation 1 (it was the HSI's 64MHz in development, which put OPTION SD TIMING FAST's SPI3 at 32MHz). A Generation 3 V1.2's on-board module is on SPI6, at 7.5MHz, not yet tried with a module fitted.
- **cyw43-driver** (Middlewares/Third_Party/cyw43-driver, CMM2_SOURCE.md): a read that comes back empty is tried again at the next poll, and the frame dropped after eight; a header mismatch ends the frame. The radio's log (cyw43_log, a 4KB ring read through the debugger) records the driver's warnings with the polls' timing.
- **The network pump for loadable programs** (Src/net/LoaderNet.c, Loader.c, Timers.c): every 5 milliseconds the 1 millisecond tick raises SWPMI1's interrupt, the lowest of all; when the program is in its own code it is sent on through the pump in thread mode, as if it had called net_poll there. The interrupt itself does no network work, and the radio is never polled from an interrupt. Long file reads and writes go in 16KB pieces with the pump between them, and a program's load pumps as it reads.
- **The WebMite's files** (Src/net/picomite): the PicoMite's fixes of the review (its ee2a448) merged in, the Colour Maximite 2's own changes kept (WEB TRANSMIT FILE's streaming, among others).
- **TLS** (Src/net/altcp_tls_mbedtls.c, lwIP's): a write of more than one record goes a record at a time, when TCP has room for all of it; otherwise ERR_MEM with nothing written.
- **Paths** (Src/FileIO.c): FF_MAX_LFN is 128, so the path buffers hold 127 characters and their zero. SplitPath, JoinPath and JoinName check before they copy, in place of eight copies of the split and join; PathResolve serves fullpath, CHDIR and MM.INFO(EXISTS DIR); PathTooLong is a file error.
- **STEPPER** (Src/stepper.c): an arc's pieces are counted in virtual steps, their number from each piece's programmed length, and each axis's steps spread over them; v_axis_cap is the slowest axis's maximum speed, not 70% of it.
- **The prompt loop** (Src/main.c): its top keeps the cursor above the status line.
- **COM3** (Src/Serial.c): ConsoleHandOver alone decides whether the console's port may be opened; the baseline's check of the saved option is gone.
- **THREAD SIZE** (Src/Thread.c): LeadingEmpty, the PicoMite's, puts back the empty first argument.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE)** (Src/MM_Misc.c): __get_MSP() less StackFloor, and LargestFreeOnHeap(). LargestFreeOnHeap (Src/Memory.c) now stops at SbrkFloor, as GetMemoryNull does: below it newlib's arena showed as free pages, so a Generation 1's loadable program, whose room it measures, could be offered more than GetMemoryNull would give. It was not the cause of the known problem with large programs on a Generation 1 below, which a Generation 1 showed again after its test suites.
- **The loader's services, version 23:** picture_info and picture_decode (Inc/cmm2img.h), on LOAD JPG's picojpeg and LOAD PNG's upng. picojpeg has progressive decoding (decodeNextMCUProgressive, its coefficients in a store from the pjpeg_alloc hook); upng decodes from memory (upng_new_from_bytes) with its memory from the caller (upng_alloc, upng_release), and its Huffman tables are in its block, not on the stack.
- **The C compiler's runtime in the flash** (Src/MmbrunImage.c, made by apps/cc/make.py from the FUZIX fork's cmm2 branch, now 07b4c5a) is 108,072 bytes (94,752 before); its flash sector has 18.9KB left.
- **The options record** is layout 6: ModeDepth, OPTION DEFAULT MODE's depth (DefaultDepth() wherever the default mode is set). LoadOptions gives an older record 8, and OPTION DISK LOAD takes a layout 5 file.
- **The display's priority:** the LTDC's read QoS in the AXI interconnect is 15 from the start-up.
- **SORT:** MergeSort in Src/MM_Misc.c (bank 2), the bubble sorts' own comparisons, then the elements moved along the permutation's cycles; tests/cmm2/sortmix.bas checks it against the bubble sort's results.
- **CSubYield** is in the CSUBs' call table at 0x08000384 (ARMCFunctions.h), and at 0x1C0 in the PicoMite's layout (CallTable.h).
- **The stack guards** STACK_GUARD and THREAD_GUARD are 4.5KB; CJSON_NESTING_LIMIT is 64.
- **SPI.c** works out SPI OPEN's divider from the kernel clock (SpiPrescaler).
- **The SD card's timing** (Src/mmc_stm32.c, main.c): SDspeedRun, OPTION SD TIMING as the start found it, in place of Option.SDspeed wherever the driver chooses SPI3 or the bit-banged path.
- **Unchanged:** the tokens (image format 7).

## The programs

CMM2_Programs_8.00.00b7.zip is 8.00.00b5's zip with:

- **browser (new):** browser.app, cacert.pem, res (NetSurf's pages, style sheets and settings) and fonts (eight DejaVu faces). Copy it to A:/browser. It needs a Generation 2 or 3, the Wi-Fi module and 8.00.00b7. Built from apps/browser: NetSurf and its libraries at pinned commits, with the patches in apps/browser/patches.
- **curl (new):** curl.app and cacert.pem (Mozilla's list of certificate authorities, from curl.se). Copy it to A:/curl.
- **hexen (new):** hexen.app. Copy it to A:/hexen with your hexen.wad. Built from apps/hexen: frank-idtech1 at a pinned commit, its Hexen alone, with the patches in apps/hexen/patches.
- **heretic/heretic.app:** the saved games' folder is made (a patch to the game's M_MakeDirectory, which left it to the board it was written for), and the settings are kept beside the game. Loading a saved game could also fault in the drawing of the floors: two of the game's tables were taken from memory as it was found, where the original game has them cleared. They are cleared now, in Heretic and in Hexen (found on the PicoMite, its 04972cd).
- **micropython.app:** SQLite's memory (usqlite, from its own repository, as the firmware's SQL has it): the page cache in slots of its own, so a page no longer takes twice its size; the sorter's least memory a sixteenth of the pool, not 1MB, and its runs at most 256KB, so a large ORDER BY, GROUP BY or CREATE INDEX no longer runs out of memory; Ctrl-C stops a long statement with KeyboardInterrupt; ANALYZE is an error, where it seemed to work and did nothing.
- **cc:** cc.app and its include folder, the translator brought up to the PC3's (see The C compiler); the runtime they need is in the firmware.
- **vt100/vt100.app:** a character left on the row above after a scroll (issue #12), and a double-width line's right half drawn single-width over its text (issue #13), are fixed.
- **zip (new, 4 December):** zip.app, unzip.app, gzip.app and tar.app, for .zip, .gz, .tar and .tar.gz archives. Copy it to A:/zip. They are the PicoMite's programs, built from the same source, and need 7.00.00RC2 or later. They were tested on a Generation 3 with 8.00.00b7: archives made on a PC unpacked, and archives made on the board checked byte for byte on a PC. A path can have at most 127 characters, so extract an archive with very long names into a folder near the root. Built from apps/zip, with miniz 3.1.2 as released.
- **Doom, Heretic, Hexen and Quake (replaced 4 December):** Shift changes the code a held arrow gives, and the games took that for the arrow being let go, so an arrow held down to walk stopped when Shift was pressed to run; and an arrow, Del or F key pressed with Shift already held never reached the game. Each key is now the game's key whatever Shift and Ctrl do, and in Doom the strafe keys , and . go on strafing with Shift held. Found on the PicoMite from a user's report; this is its fix. doom.app and quake.app are now built with this version's SDK, as heretic.app and hexen.app already were. Tested: the key handling on a PC, the keyboard's reports replayed through the old and the new code of all four; on a Generation 3, each game started, and Quake, Heretic and Hexen saved their settings as they ended.
- **cpm (new, 5 December):** cpm.app, CP/M 2.2 on RunCPM, with RunCPM's drive A in cpm/A/0: CP/M 2.2's own programs (STAT, PIP, ED, ASM, DDT, SUBMIT and others), Microsoft BASIC-85, Z80 assemblers, the TE editor, and the ZEXDOC and ZEXALL tests. Copy it to A:/cpm. The screen is an 80 x 24 VT100 terminal, apps/vt100's, or an ADM-3A or a VT52; the arrow keys send WordStar's control keys, and F12 opens a menu to leave or to stop a program. It needs 7.00.00RC6 or later. Tested on a Generation 2: ZEXDOC's 67 tests pass, and DIR, STAT, PIP, SUBMIT, MBASIC with a random file, TE and the three terminals work; and on its USB keyboard the arrows and editing keys, Ctrl-C, the F keys and F12's menu all reach CP/M as they should. Not yet tried on a Generation 1. Microsoft BASIC's LPRINT prints nothing, as RunCPM leaves the BIOS's printer routine empty; PIP LST: prints to a file. Built from apps/cpm: RunCPM at a pinned commit, its files unchanged. A user asked for it.
- **radio (new, 7 December):** radio.app, with curl's cacert.pem beside it: internet radio stations and podcasts through the Colour Maximite 2's own sound, with the Wi-Fi module and OPTION WIFI. Copy it to A:/radio. It finds stations in the radio-browser directory and podcasts in Apple's, keeps your favourites and the volume in stations.txt, and plays a podcast's episode while it downloads it to A:/radio/pod, going on the next time from where you stopped. It plays MP3 and AAC (AAC-LC and HE-AAC; HE-AAC v2 in mono), sent as a plain stream over HTTP or HTTPS or as HLS, at the best rate a station offers: BBC Radio 3 at 320 kbit/s in stereo. On a station that keeps what it has sent, as the BBC's do for about six hours, B goes back by minutes or to a time of day. The screen is in MODE 7, worked from the keyboard or from a terminal on the serial console; an address after the comma plays that station with no screen. It needs 8.00.00b7 or later. Tested on a Generation 2 and a Generation 3, with the sound from the audio socket and through HDMI: a run of 30 minutes on the Generation 3 lost no sound and had no decoding error, and about nine in ten of the directory's stations play. The screen was worked from a terminal on the serial console: it is not yet tried from a keyboard on the machine, or on a Generation 1. It does not play to a Bluetooth speaker. Built from apps/radio of the PicoMite's repository, the same source as the PicoMite's radio.
- **licences:** the browser's, curl's and Hexen's licences are added, miniz's (4 December), RunCPM's (5 December), and dr_mp3's and the Helix AAC decoder's (7 December).
- **README.txt** for this version.

Every other program is the file of 8.00.00b5's zip: none has changed, but for doom.app and quake.app (4 December, above). zeptoforth's console shares the terminal's code, but zeptoforth.app is still 8.00.00b5's: its saved images would have to be made again with a new one, so the terminal's two fixes reach it in a later release. micropython.app is the same build but for usqlite (above).

## Tested

**8.00.00b7's release file** (CMM2_MMBasic_8.00.00b7.bin), written to each board in one session (full erase, write, verify), its options saved first and loaded back after. The Generation 2 and the Generation 1 ran the file as first built, which differs from this one only in how a sound that is stopped fades out (see Fixes); the Generation 3 ran this one:

On a **Generation 2** (480MHz, with the plug-in Wi-Fi module and Bluetooth on; the console at 460800 baud). Its options came back unchanged.

- **The test suites,** in OPTION DEFAULT MODE 1,8: the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2 (117 programs) gave what this board gave that afternoon, apart from the two that print the version; the PicoMite tests the same (the AFFINE and SPAN test picks its cases at random: no wrong pixel); the crash tests all passed. The corpus (247 programs) and the PicoMite's test files (61) gave what the Generation 1 gave under 8.00.00b6, apart from what differs between the boards (their names, free memory, speeds and the size of the SDRAM) and thread8, which now runs to its end (THREAD SIZE's empty first argument, see Fixes); SP Tools 686 of 727, as before.
- **The programs:** the files of the zip that are new or changed since 8.00.00b6's were fetched onto the card by curl.app, and every file of the zip then had its right size. Each program started once from the prompt with no error, Hexen and the web browser among them; the Amiga asked for the Kickstart a user supplies, as its chapter says.
- **curl's tests:** 41 of 41. A first run lost the three that fetch https://example.com to the board's clock: two of the corpus's programs set the date back to early 2026, before the site's certificate, and curl's own clock test puts it right. **The network under load:** eight downloads of 8MB in a row, each in 11.5 to 23.9 seconds, with Bluetooth on.
- **RAM FILE LOAD** from inside a running program, once from a GOSUB in a FOR in a DO and once from a SUB with LOCALs called by a FUNCTION: the program went on as it was, with its loops, its returns, its next DATA item, ON ERROR IGNORE, four OPTIONs, SETTICK, ON KEY, an open file, a sprite and the framebuffer. These are the four open items of a review of the WebMite 7.00.00 (C14 to C17), which the Colour Maximite 2 never had: its RAM FILE LOAD clears nothing.
- **A CSUB with THREAD YIELD,** made by mmb2csub: a counting thread ran 326,328 times during it, and 220 times during the same CSUB without the yield; both totals right.
- **STEPPER:** the Stepper reference's example of a circle of 36 arcs, and of 36 chords, measured again (see The manuals).

On a **Generation 1** (400MHz, with the plug-in Wi-Fi module; the console at 115200 baud), written over 8.00.00b6. Its options came back unchanged.

- **The test suites,** under the board's own options and compared byte for byte with 8.00.00b6's run on it: the thread tests match (OFF, ON and SHADOW); tests/cmm2 112 of 117 the same, the PicoMite tests 4 of 6, the corpus 235 of 245 and the test files 54 of 61; the crash tests all passed; SP Tools 686 of 727. 8.00.00b6's run had other options (DEFAULT MODE 8, MAXCTRLS 20, SD TIMING FAST): under those, every test that differed gave what it gave then, apart from the version, the keyboard's option line, the AFFINE and SPAN test's random cases, the benchmarks' times (all within 3%) and thread8 (as above).
- **The programs:** each started once: Doom, ScummVM, the 386 PC, the C compiler and a program compiled with it, the NES, Heretic, Hexen, the Spectrum, CPC, C64, Atari, Apple //e, TRS-80 and BBC Micro, vt100, zeptoforth (its Generation 1 file), WordGrinder, sc-im, the SQL sample and curl; Quake, the Amiga and the web browser refused with "Needs a G2", as they should. Hexen's timed demo, with the sound off, ran at 88 frames a second. MicroPython, the first program started after the test suites, stopped with "Needs 3500 KB, 2744 KB free in one block"; it started after a restart (the known problem below).
- **curl's tests:** 41 of 41 (a first run lost the same three as on the Generation 2, to the same date). **The network under load:** eight downloads of 8MB in a row, each in 4.6 to 4.7 seconds (about 1.7MB a second).
- **RAM FILE LOAD and the THREAD YIELD CSUB:** as on the Generation 2 (the counting thread 262,283 times with the yield, 330 without).

On a **Generation 3** (480MHz, with the plug-in Wi-Fi module, OPTION SD TIMING FAST, and the picture and sound through HDMI; the console at 115200 baud). Its options came back unchanged.

- **The fade:** the Twinkle, Twinkle of PLAY SAMPLE's example, heard through HDMI, where the click was loudest: much better than under the file as first built.
- **The test suites,** in OPTION DEFAULT MODE 1,8: the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2 (117 programs), the PicoMite tests, the corpus (247 programs) and the PicoMite's test files (61) gave exactly what this board gave that morning under the file as first built, apart from the times and speeds that programs print (all within 3%), the AFFINE and SPAN test's random cases and a Wi-Fi scan's signal strengths; the crash tests all passed; SP Tools 686 of 727, as before.
- **The programs:** the zip's files were written on a PC to a freshly formatted card, and the board found every one the right size. Each program started once from the prompt with no error, Hexen and the web browser among them; the Amiga asked for the Kickstart a user supplies, as its chapter says.
- **curl's tests:** 41 of 41. The check that the list of certificate authorities curl fetches from curl.se is at least 200KB was out of date: curl.se's list became 189KB that morning. **The network under load:** eight downloads of 8MB in a row, each in 3.9 to 4.0 seconds (about 2MB a second).
- **RAM FILE LOAD and the THREAD YIELD CSUB:** as on the Generation 2 (the counting thread 340,753 times with the yield, 379 without).

**8.00.00b6's release file,** which has everything in 8.00.00b7 but the changes since (the network's review fixes, files, STEPPER, TLS, the prompt and the programs' new builds):

On a **Generation 1** (400MHz, with the plug-in Wi-Fi module and OPTION WIFI set: it joined at start-up), written fresh. The options file saved under 8.00.00b5 loaded back unchanged.

- **The test suites,** run under the options 8.00.00b5's run on this board had (OPTION SD TIMING FAST, DEFAULT MODE 8, MAXCTRLS 20) and compared with that run byte for byte:
  - tests/cmm2 (117 programs, one new: the SORT test, which passed). 112 of the other 116 gave exactly what they gave under 8.00.00b5. The other four differ as intended: JSON$() stops at 64 levels where it went to 100, the recursion test goes 20 levels deep where it went 18 (the smaller stack guard), and two print the version.
  - the PicoMite tests (6 programs): the same, apart from the AFFINE and SPAN test, which picks its cases at random (no wrong pixel in either run).
  - the crash tests: all passed.
  - the corpus (212 programs that 8.00.00b5 ran): 202 the same; nine differ only in the times or speeds they print, all within 3%; one is a test that has itself changed since. Of the 33 programs added to the corpus since then (most of them thread tests from the C translator's side), 25 match; three use what the Colour Maximite 2 does not have (the PicoMite's framebuffer 2, a PC's serial ports, FORMAT$'s C formats), three are refused with other words (an error in a thread is reported with its line numbers here), one waits for a second line of input the test runner cannot see is wanted, and one uses `THREAD SIZE , 48`, with the stack left out, which is "Syntax" here.
  - the PicoMite's test files (61 programs): 56 the same, five differing only in times, the version and the free memory (which the thread tests' OPTION COMPILE ON reduces by 1MB until the next restart, as before).
  - SP Tools: 686 of 727, the same results as under 8.00.00b5 (the rest need a USB flash drive).
- **Threads:** the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW.
- **OPTION SD TIMING** with a program in memory: FAST, NORMAL, and OPTION DISK LOAD of options with FAST in them each restart to the prompt with the option set and the program still there.
- **The update from 8.00.00b5,** as a user does it: 8.00.00b5 written fresh, a library (using EOF( LOF( INPUT$( ) loaded and saved to a .lib file, two options set (OPTION COLOURCODE OFF, OPTION DEFAULT MODE 8) and saved with OPTION DISK SAVE; then 8.00.00b6 written without a full erase, and the options loaded. The library was kept and worked, the .lib file loaded and worked, and the options came back (the default mode as 8 with 8-bit colour).
- **curl's tests** (every example of the App User Guide's curl chapter, against a test server on a PC and public sites, its error codes, Ctrl-C and a wrong clock): 41 of 41 passed.
- **The network under load:** eight downloads of 8MB in a row from a PC on the network, through curl.app's bench, each in 5.8 to 6.3 seconds (about 1.3MB a second), the board answering pings after each.
- **The programs,** each started once from the prompt: Doom (with Freedoom), the Apple //e, the CPC, the C64, vt100 and zeptoforth for the G1 started with no error; curl.app printed its version; Quake and the web browser refused with "Needs a G2", as they should.

On a **Generation 3** (V1.1, 480MHz, with the plug-in Wi-Fi module), written fresh. Its options came back unchanged.

- **Threads:** the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW (in OPTION DEFAULT MODE 1,8, as they are written for).
- **tests/cmm2** (117 programs): 108 of the 116 that 8.00.00b5 ran gave exactly what they gave then; JSON$()'s 64 levels, the recursion test's 20 and the version differ as on the Generation 1; the JPEG test now loads the progressive picture that 8.00.00b5 refused; the GPIO names test passes where 8.00.00b5's run had an old copy of it; and the four that check the default mode's size gave 8.00.00b5's output in its DEFAULT MODE 8.
- **The PicoMite tests and the crash tests:** as under 8.00.00b5.
- **curl's tests:** 41 of 41 passed.
- **The network under load:** eight downloads of 8MB in a row, each in 5.0 to 5.4 seconds (about 1.5MB a second).
- **The web browser** (in DEFAULT MODE 18,16): mather.host, its Colour Maximite 2 page, Wikipedia's article on the Maximite, text.npr.org, lite.cnn.com and gnu.org, each loaded in full and the network up after each, in 7.0, 8.7, 11.1, 5.7, 6.0 and 23.3 seconds.

On a **Generation 2** (480MHz, with the plug-in Wi-Fi module and Bluetooth on: OPTION RADIO BOTH; the console at 460800 baud), written over 8.00.00b2. The options file saved under 8.00.00b2 loaded back unchanged.

- **Threads:** the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW.
- **tests/cmm2, the PicoMite tests and the crash tests:** as on the Generation 3, apart from its full colour levels and the board's own name and options.
- **The programs:** the whole zip, fetched onto the card by curl.app from a PC on the network; each started once from the prompt with no error, or asked for the ROMs a user supplies, as its chapter says.
- **curl's tests:** 41 of 41 passed. **The network under load:** eight downloads of 8MB, each in 10.5 to 22.4 seconds (0.35 to 0.75MB a second, with Bluetooth on). **The web browser** (MODE 9,16): the same six sites, in 8.1, 6.2, 16.8, 4.1, 3.8 and 6.3 seconds.

**The changes since, on a Generation 2,** each on its own build:

- **The network's review fixes:** MQTT with no connection; four runs of a lookup given 1ms, their late answers ignored, no restart; WEB NTP; WEB UDP SEND to a missing name, a bad port, then a good one; Ctrl-C in WEB PING; OPTION WIFI's long fields refused; the PicoMite's MQTT test against its broker (a 203-character message whole with one interrupt, a refused subscription, 8 messages at QoS 1, an oversize one refused); its web server test (a POST in two pieces read whole, a page grown by 776 bytes sent whole, a buffer of 0 refused, an {expression} error then three good pages); telnet commands at the start, in the middle and in a subnegotiation.
- **Files:** ordinary paths as before, 127 characters working and 128 refused, long names and deep folders refused at the prompt, in FILES, KILL, DIR$, MM.INFO, RUN, COPY and KILL of a pattern, #INCLUDE from a sub-folder and CHDIR ".." at the root; TFTP with a long name in a deep folder refused and the board still up; crafted WAV, FLAC, MOD, PNG and sprite files refused, and BLIT MEMORY of a 32767-pixel row. Then threads (39 tests, three ways), tests/cmm2 (117, the same as that morning's run), the PicoMite tests, the crash tests and SP Tools (686 of 727) as before.
- **STEPPER:** the semicircle above, 3.40 seconds at F3000; at F6000 an arc reaches 71mm/s, the planner's limit of 70% for arcs.
- **The C compiler:** ten programs that test the new translations (DIM ... AS, structures, #INCLUDE with #DEFINE, single-line IF blocks, PLAY MODSAMPLE, the framebuffers) and the 3,213-line eclipse program each gave the same output compiled as interpreted, byte for byte (the eclipse program 0.93 seconds compiled, 6.24 interpreted); a C example compiled and ran. The PC3's own tests of the translator, 223 of them, passed.
- **Hexen,** with the 4-level demo WAD: loading in 9 seconds, play at 35 frames a second, its timed demo at 110, its settings and saves folder made.
- **Heretic:** its saves folder made at the start.
- **TLS:** a test build that let WEB TCP CLIENT WRITE write 6,000 bytes at a time sent 20,000 bytes to a server on a PC: without the fix 20,861 bytes arrived, wrong from byte 8,192; with it all of them, right.
- **The prompt:** the cursor read through the debugger after each command, over the run of programs that had put it on the status line: always above it.
- **STEPPER's arc limit:** the arc tests at 1000mm/s^2 (above), and the rest as before.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE):** in the main program 19,640 at the top, 13,840 five FUNCTION levels down and 9,480 ten down; in a default thread 13,672, and 7,872 five down; THREAD FREE 15,530,240 (HEAP 15,719,168). A FUNCTION that calls itself until "Stack overflow": the last STACK FREE read before it -272 in the main program (at level 24) and -136 in a thread (at level 17).
- **THREAD SIZE:** `, 48`, `, , 6`, `,48` and `20, , 6` accepted; the thread suite (98 programs with OPTION COMPILE OFF, ON and SHADOW) gave what it gave that morning, and the crash tests all passed.
- **COM3:** with OPTION CONSOLE SCREEN, text both ways on COM3 at the console's speed and at 115200, the console back at 460800 after each program, after an error with COM3 open too; without it, still "Serial Console must be disabled".
- **MicroPython's SQL:** 100,000 rows made on the card; ORDER BY over all of them, which 8.00.00b5's micropython.app failed with "out of memory", in 5.0 seconds; CREATE INDEX in 7.6 seconds; the pool's most in use 330KB of its 2MB; ANALYZE an error; Ctrl-C 3 seconds into a statement that would run for many minutes, caught as KeyboardInterrupt 0.16 seconds later, the database still answering.
- **Heretic:** its settings written in its folder.

## Known problems

- **The web browser is new.** It has been used on a Generation 2 and a Generation 3 with the plug-in Wi-Fi module. Some tearing of the picture remains while a page loads. Some pages put parts over each other: gnu.org's fundraising banner of December 2026 draws its two buttons over its last lines of text. Dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen is new,** and has been played only in its demo version, on a Generation 2 and a Generation 1: saving, loading and the hubs' travel between maps have not yet been tried with a full hexen.wad.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN in a compiled program** stop it with "not available on this machine": the firmware's commands read BASIC arrays, which a compiled program does not have. The interpreter runs them as before.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE) in a compiled program:** CC refuses STACK FREE, and takes THREAD FREE as MM.INFO(THREAD n) with FREE a variable, so it gives a wrong answer without an error (a compiled program has no threads). The translator's next update has both.
- **MM.VER and MM.INFO(VERSION) in a compiled program** are 8.000003, the PicoMite version the translator follows, not the firmware's (8.000007 in the interpreter): the runtime that CC's programs use gives its own. It is to give the firmware's in the next beta.
- **Threads are new.** They have run their tests on all three generations, but few programs have been written for them yet.
- **Loadable programs, the C compiler's programs and MicroPython do not use threads.**
- **A statement that takes a long time holds every thread** until it ends: a COPY of a big file, LOAD PNG, the SD card's and USB drive's transfers.
- **No Generation 3 with the module on its board has been made yet.** Its path has run only in a test build that took a Generation 3 without the module for one with it.
- **Opening the console's own port as COM1 or COM2 under OPTION CONSOLE PORT** in a program has not been tried on a board since 8.00.00b3's OPTION CONSOLE change (COM3, the usual one, has: see Fixes).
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

- **The User Manual** is for 8.00.00b7. New in it: OPTION DEFAULT MODE's depth; LOAD JPG's progressive pictures; SORT's stability, speed and memory; JSON$'s limit of 64 levels; the stack's figures (Subroutines and Functions, Appendix R); THREAD EXIT and THREAD STOP in an interrupt routine; MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and where THREAD START's memory comes from; the network while a loadable program runs, and the web browser and curl (the WiFi chapter, the introduction and Appendix O); Hexen (Loadable Programs, in Using MMBasic, and Appendix O); and SPI OPEN's speeds (Appendix D).
- **The MMBasic Threads User Manual** (before, the Colour Maximite 2 Threads User Manual) covers the PicoMite too, and has THREAD YIELD for CSUBs, THREAD EXIT in an interrupt routine, the new stack figures, and MM.INFO(STACK FREE) and MM.INFO(THREAD FREE) (How much is left, in Memory and Limits).
- **The App User Guide:** Hexen, in the chapter now called Doom, Heretic and Hexen (with its keys, and Heretic's look and fly keys); the new chapter The Web Browser; and curl's chapter brought up to date (Ctrl-C while it prints, option files written by PRINT #, file: addresses, more error codes). Since 4 December: the new chapter Archives: zip, unzip, gzip and tar; since 5 December, the new chapter CP/M; since 7 December, the new chapter Internet Radio.
- **Colour Maximite 2 Loadable Programs:** the services' version 23 (Pictures, in The Screen) and the network while a program runs.
- **The C Compiler guide:** #DEFINE, the four raster commands that a compiled program cannot run, and the zip's name. The 386 PC Emulator guide is unchanged.
- **The Stepper reference:** its example of corner blending measured again, now that arcs keep to their feed rate: a circle of 36 G2 arcs, or of 36 G1 chords, runs at the full feed from the third segment to the last (it said 73 to 98% of the feed for the arcs, 80 to 97% for the chords).

## Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code: the changes to picojpeg, upng, lwIP's TLS layer and the cyw43-driver are noted beside them. The new programs bring their own: the web browser NetSurf (GNU GPL version 2) with its libraries (MIT), FreeType (the FreeType licence), the DejaVu fonts (their own free licence) and nanosvg (the zlib licence); curl (the curl licence), Mbed TLS (Apache 2.0), zlib, and Mozilla's certificate list (MPL 2.0); Hexen, frank-idtech1 and the Chocolate Doom code it is made from (GNU GPL version 2); zip, unzip, gzip and tar (MIT), with miniz (MIT); CP/M: RunCPM (MIT), CP/M 2.2 free to pass on by permission of DRDOS, Inc., and the other programs on its drive A their authors', named in its 1STREAD.ME; and the internet radio (MIT), with dr_mp3 (public domain or MIT No Attribution), RealNetworks' Helix AAC decoder (the RealNetworks Public Source License), the Spleen font (BSD 2-Clause) and curl's libraries. Each is in the zip's licences folder, and the App User Guide's Appendix A lists them. The source of each is named in its folder's make.py in the firmware's repository; the radio's is apps/radio and apps/codecbench of the PicoMite's repository (github.com/UKTailwind/PicoMite). The licences of the WiFi and Bluetooth code in the firmware are as in 8.00.00b5's notes: BTstack's and the cyw43-driver's copy allow use "solely for personal benefit and not for any commercial purpose".
