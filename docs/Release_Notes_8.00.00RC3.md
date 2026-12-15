# Colour Maximite 2: MMBasic 8.00.00RC3 (release candidate) release notes

*12 December 2026. Compared with 8.00.00RC2, the last version released.*

*Updated 13 December 2026: the release's .bin is replaced by one with the PS/2 mouse fixed, and the cursor that follows the mouse in a 12-bit mode (see Fixes), and these notes with it. Nothing else in the firmware changed. The new .bin is built from v8-dev 5061d90; the tag v8.00.00RC3 stays at the first .bin's source (5bd4395).*

*Updated 15 December 2026: four more emulators in the programs zip, the Jupiter Ace, the Dragon 32 and 64, the MSX and the Acorn Electron (see The programs), with a chapter on each in the App User Guide. The zip, the App User Guide, the User Manual and these notes are replaced. The firmware is the same file as on 13 December, and no other program has changed.*

This is the third release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC3 brings:

- **Neural networks.** Six new MATH commands, SIGMOID, TANH, SOFTMAX, V_OUTER, CONV2D and POOL, with which a BASIC program can run a neural network, and train one, at the firmware's speed.
- **The NN command** runs networks trained on a PC, up to the size of Google's MobileNet, through an engine loaded from the SD card (TinyMaix, A:/nn/nn.mod). MobileNet names one of 1,000 kinds of object in a photograph in 106 ms on a Generation 2 or 3.
- **Four more home computers** (15 December): emulators of the Jupiter Ace, the Dragon 32 and 64, the MSX and MSX2, and the Acorn Electron, in the programs zip.
- **A new nn folder in the programs zip:** draw a digit and a network says which it is, watch a network learn, and four ready-trained networks for NN.
- **A new chapter in the User Manual, Neural Networks,** and one in the App User Guide.
- **MATH CLAMP** takes any limits with floating point arrays: MATH CLAMP a(), 0, 1E300, a() stopped with "Number too large".
- **The SD card on SDIO,** four bits wide at 50 MHz, for the Generation 3 board after the V1.2. The firmware finds such a card by itself; on every other board nothing changes.
- **COPY and INPUT$ from a file are faster.**
- **A board whose 8 MHz crystal does not start** now runs, from the processor's own oscillator, and says so. It used to start with no console.

The PicoMite gets the same six MATH commands, and the nn folder's programs with nn.mod as a USER module, in its 8.00.00RC5.

## Before you update

**From 8.00.00RC2:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC2's, so the file loads as it is, and goes back to 8.00.00RC2 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC2 load: NN has been added at the end of the commands, so no token has moved. The loadable programs' services are unchanged (version 26): the programs of 8.00.00RC2's zip run as they are.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00RC3_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC3 too.

**Going back to 8.00.00RC2:** write it as you wrote this one, and OPTION DISK LOAD the options file. A program that uses NN or one of the six new MATH commands stops with an error there.

CMM2_Programs_8.00.00RC3.zip holds 8.00.00RC2's programs, with the new nn folder: see The programs.

## What is new

### Neural networks

A neural network is a program that has learned to do something from examples: to name a handwritten digit, say, or what is in a photograph. The User Manual's new chapter, Neural Networks, explains how they work and how to write one in MMBasic, and the App User Guide's chapter of the same name how to use the nn folder's programs.

**In BASIC, with MATH.** A layer of a network is MATH V_MULT (the inputs times the weights), MATH C_ADD (the biases) and an activation. The new commands are the activations and what training and image networks need:

```
MATH SIGMOID in(), out()
MATH TANH in(), out()
MATH SOFTMAX in(), out()
MATH V_OUTER a(), b(), out()
MATH CONV2D in(), kernel(), out() [, stride]
MATH POOL in(), size, out() [, AVERAGE | MAX]
```

- **SIGMOID, TANH and SOFTMAX** apply the activation to every element of a floating point array of any shape. 'out()' can be 'in()', and either can be a member of an array of structures. SOFTMAX's results add up to 1, and it takes the largest element off first so that nothing overflows. ReLU, the other common activation, is MATH CLAMP in(), 0, 1E300, out().
- **V_OUTER** is the outer product, out(i, j) = a(i) * b(j), in the shape MATH V_MULT takes a layer's weights in: in training, MATH V_OUTER inputs(), errors(), change() gives the change to a layer's weights.
- **CONV2D** is two-dimensional convolution as a convolutional network does it (the kernel not turned round, no padding), and **POOL** the largest or the average of each square of 'size' by 'size'.

A 784-64-10 network that names a handwritten digit takes 7 ms in BASIC on a Generation 3.

**Networks trained on a PC: the NN command.**

```
NN OPEN file$
NN RUN in(), out()
NN RUN SCREEN x, y, w, h, out()
NN RUN PICTURE file$, out()
NN INFO w, h, c, n
NN READ file$, array() [, FLOAT | DOUBLE | BYTE [, offset]]
NN TIME ms
NN STAT
NN CLOSE
```

- **NN OPEN** loads a model (a TinyMaix INT8 .tmdl file) and, the first time, the engine, A:/nn/nn.mod from the nn folder, with as much of the heap as the model needs. NN CLOSE gives it all back, and RUN, NEW and CHAIN close it too. One model is open at a time.
- **NN RUN** gives the model its input from a floating point array, from an area of the screen or from a JPEG or PNG file, which it scales to the model's size, and puts the model's outputs in 'out()'. MATH(MAX out(), i%) then gives the answer's index in i%. Ctrl-C stops it between two layers.
- **NN INFO** gives the size of the model's input and its number of outputs, **NN READ** loads a file's numbers into an array quickly (a picture's bytes or a network's weights), **NN TIME** the time the last NN RUN took and **NN STAT** prints the model's layers.
- **A program can have its own USER module, SQL and NN** at the same time: each has a module slot of its own.

The answers are the same, to the last bit, as the same network gives on a PC. The four networks in the nn folder, on a Generation 2 or 3:

| Network | What it does | Input | NN RUN |
|---|---|---|---|
| mnist | Names a handwritten digit | 28 x 28 grey | 0.3 ms |
| cifar10 | Names one of ten kinds of thing | 32 x 32 colour | 23 ms |
| vww96 | Says whether there is a person in the picture | 96 x 96 colour | 71 ms |
| mbnet128 | MobileNet v1 (0.25): names one of 1,000 kinds of object | 128 x 128 colour | 106 ms |

A Generation 1 takes about a third longer (138 ms for mbnet128). MobileNet takes 645KB of the heap. NN RUN PICTURE of a 224 x 224 JPEG takes 247 ms with MobileNet, the network 105 ms of it.

To run a network of your own, train it with Keras (TensorFlow 2.14 or earlier), convert it to an INT8 .tflite file, and that to a .tmdl file with TinyMaix's tflite2tmdl (github.com/sipeed/TinyMaix).

### The SD card on SDIO

The Generation 3 board after the V1.2 will have its SD card on the processor's SDMMC1, four bits wide, in place of SPI. This firmware drives it:

- **At 50 MHz in High Speed mode,** about 21MB a second read and 11.6MB a second written through the file system, measured on a test rig with the card wired to SDMMC1.
- **The firmware finds the card by itself** as it starts, from the pull-ups an SDIO board has on two of the card's lines. On every other board the card is on SPI as before.
- **Card detect and write protect** work as on SPI: the board keeps the same full-size socket.
- **OPTION SD TIMING** is ignored for a card on SDIO.
- **Reads ahead:** a read of one sector that follows the one before brings the next eight with it.

### Faster file reads

On every board:

- **COPY** finds where the source file lies on the card once, at the start, rather than at every cluster, and copies in 32KB pieces when the heap has room (4KB when not). With the card on SDIO a copy of 32MB took 4.7 seconds, where it took 17.9.
- **INPUT$ from a file** reads its characters at one go: INPUT$(255) over a 1.48MB file took 0.27 seconds on the SDIO rig, where it took 1.66.

The SPI card's times have not been measured.

### Fixes

- **MATH CLAMP with floating point arrays** stopped with "Number too large" for a limit at or past about 9.2E18, as it turned both limits into integers whatever the arrays were: ReLU's MATH CLAMP y(), 0, 1E300, y(). The limits are now made integers only for integer arrays, where a limit past the integers' range is the range's end.
- **A board whose 8 MHz crystal does not start** came up with no console, and its screen stalled the processor. Its clocks now come from the processor's own oscillator, divided down to the same 8 MHz, so every clock is as it would have been, and it says "Warning: the 8 MHz crystal did not start, the clocks are from the HSI" as it starts.
- **A PS/2 mouse** (13 December) could print an "x" on the screen in place of moving the cursor, and end a program as if the right button had been pressed when it had not, the more often the faster the mouse moved. A test print left in the mouse's interrupt has gone. A byte that arrives damaged now drops its packet and the bytes after it until the next packet starts, so that no movement is read as a button. A short dip in the mouse's clock as it rises is no longer read as a bit. The mouse is asked for 100 reports a second (it was 200), which leaves a gap between packets for the decoder to start again in, and its interrupt has the highest priority an interrupt has.
- **GUI CURSOR LINK MOUSE in a 12-bit mode** (13 December): the cursor did not follow the mouse, whatever the kind of mouse, unless the program was writing page 1. It now follows whatever page the program writes.

## What behaves differently

- **MATH CLAMP** with floating point arrays accepts limits of any size.
- **At power up every board looks for an SDIO card,** driving two of the card's lines (PC9 and PC10) low for a moment. On a board with the card on SPI they are then left to SPI as before.
- **With the card on SDIO** OPTION SD TIMING is ignored.
- **A PS/2 mouse** sends 100 reports a second, PS/2's default (it was 200).
- **A cursor hidden by GUI CURSOR HIDE** stays hidden when the mouse it is linked to moves; it used to be shown again.

## Structural changes

For those who build the firmware or study its source:

- **The six MATH commands** are one routine, math_nn (Src/MATHS.c), which cmd_math calls first, so that the PicoMite's MATHS.c can take it as it is (tools/port_maths.py). It is in flash bank 2.
- **NN** (cmd_nn, Src/User.c beside USER) loads A:/nn/nn.mod into a third module slot, LOADER_MOD_NN, beside SQL's and USER's (Inc/Loader.h), with the heap the model's header asks for: no new service. LoaderModuleDrop calls a non-SQL module's forget() on the main stack. NN is appended to the end of the command table.
- **nn.mod** (apps/nn: nnmod.c, make.py) is TinyMaix built with the SDK at a pinned commit, its faster layers (TM_OPT1) and its ARM DSP loops written with compiler intrinsics (arch_arm_simd.h), and without fused multiply-adds, so that its outputs are the PC's to the bit (apps/nn/ref/nnref.c). nnmod.c is the same file in the PicoMite's repository, where PMIMG_API_VERSION leaves out RUN SCREEN and RUN PICTURE.
- **The SD card on SDMMC1** (Src/sdio_stm32.c) is the PicoMite's misc/SDIO.c with its PIO replaced by SDMMC1: PC8 to PC11 the data, PC12 the clock, PD2 the command. The processor moves the data through the FIFO with hardware flow control: no DMA and no cache maintenance. sdio_detect, just after the board's version is read, drives PC9 and PC10 low and lets them go: an SDIO board's pull-ups bring them back within 10 us. CMD is driven high between commands; the kernel clock, PLL1Q or PLL2R, is chosen at each mount for the faster card clock; the read-ahead buffer is 4KB in the DTCM. OPTION SDIO TEST is a development command, for the test rig.
- **The clocks** (SystemClock_Config, Src/main.c): the HSE is started on its own first; if it does not become ready every PLL takes the HSI divided by 8 (PllRefDiv), and ltdc.c's PLL3 divider follows.
- **COPY** (Src/FileIO.c) gives the source a cluster map (FatFs's fast seek, 256 entries); **INPUT$** (Src/SerialFileIO.c) takes its characters in one f_read.
- **The PS/2 mouse** (Src/mouse.c, 13 December): its interrupt (EXTI3) is at IRQ_PRI(0), as the timers' and the LTDC's (it was IRQ_PRI(2)). An edge of the clock counts only if the clock is still low 1-2 us later (PS2ClockLow), the pending flag then cleared. After a bad byte (PS2Bad: parity, stop bit or a byte left unfinished) nothing is stored until a gap of 3 ms or more (Timer5), where the packet starts again at byte 0. CursorFollowMouse (Src/MM_Misc.c) moves the cursor with hidecursor(1) and showcursor(1), as GUI CLICK x, y does.
- **Flash:** bank 1 has 340 bytes free (436 in the first .bin), bank 2 5,432 and the network's sectors 2,720.
- **Unchanged:** the tokens (image format 7), the options (layout 9) and the loadable programs' services (version 26).

## The programs

CMM2_Programs_8.00.00RC3.zip is 8.00.00RC2's zip with:

- **nn** (new): nn_digits.bas, which says which digit you have drawn, with its network's weights (nn_digits.bin, trained on MNIST) and 200 test digits (nn_dtest.bin and nn_dtest.txt: RUN "nn_digits", TEST); nn_xor.bas, a network that learns XOR while you watch, trained in BASIC; nn.mod, the NN command's engine; and models, the four networks above, with the names of the things cifar10 and mbnet128 recognise. Copy the folder to A:/nn. nn_xor.bas and NN need this firmware; nn_digits.bas runs on 8.00.00RC2 as well. Built from apps/nn of the firmware's repository (9a40cae).
- **licences:** TinyMaix's (Apache 2.0) and MNIST's notice (Creative Commons Attribution-Share Alike 3.0).
- **README.txt** for this version.

Added on 15 December 2026, each in a folder of its own, on every generation:

- **ace** (new): the Jupiter Ace, Jupiter Cantab's home computer of 1982, which runs Forth. It is pico-jupiter-ace by Blair Leduc, with tapes, snapshots and its own menu. The Ace's ROM is built in.
- **dragon** (new): the Dragon 32 and Dragon 64. It is XRoar 1.13.1 by Ciaran Anscomb, with tapes, DragonDOS disks, the Dragon's sound and a menu. No Dragon ROM comes with it: it needs d64rom1.rom and d64rom2.rom, or d32.rom, and ddos10.rom for disks, and its chapter in the App User Guide says where they can be found. blank.vdk is an empty disk.
- **msx** (new): the MSX and the MSX2. It is esp32msx by Robert Lucencic, with the PSG and SCC sound, two disk drives, a hard disk and cartridges. A free BIOS, C-BIOS 0.34, is built in, so cartridge games run with nothing else. MSX BASIC and nearly all disks need an MSX's own BIOS, which you provide: its chapter says where it can be found.
- **electron** (new): the Acorn Electron. It is esp32electron by Robert Lucencic, with tapes, the ADFS and DFS disc systems, and the Plus 1's cartridges and joystick. No Electron ROM comes with it: it needs os and basic.rom, and adfs.rom, dfs.rom and plus1.rom for discs and joysticks, and its chapter says where they can be found.
- **licences:** the Ace ROM's letter, esp32msx's, C-BIOS's and esp32electron's.

They are built from apps/ace, apps/dragon, apps/msx and apps/electron of the firmware's repository. The first two came from the PicoMite, whose 8.00.00RC5 programs zip has had them since 14 December.

Every other program is the file of 8.00.00RC2's zip: none has changed.

## Tested

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) was run on a Generation 1, a Generation 2 and a Generation 3 V1.2 with the firmware of 2ffdacc, this release's code but for its version string: the commits since change only the version, the manuals, the programs and a comment. Its 97 modules now include the new MATH commands (nnmath, and nnbase1 under OPTION BASE 1) and NN (nn):

- **Generation 1** (400MHz): 2,150 checks passed, 7 skipped, in 3.5 minutes.
- **Generation 2** (480MHz): 2,152 passed, 5 skipped, in 4.4 minutes.
- **Generation 3 V1.2:** 2,152 passed, 5 skipped, in 3.3 minutes.

On each, one check failed: the suite's own list of the firmware's commands, taken from the source before NN was added, did not have NN. The skipped checks are those of 8.00.00RC2: four need a wire between GP0 and GP1, and one is PIN(TEMP), which the Colour Maximite 2 does not have; on the Generation 1 also a loadable program's 2MB realloc.

**The released file** is the clean build of this release's commit. After the release was published it was written to five boards, two Generation 1s, a Generation 2 and two Generation 3s, each in one session (erase, write and verify), and MM.VER gave 8.000053 on each. Four had their options file loaded back, and OPTION LIST was the same as before but for the version; on one Generation 3 the file had been saved under 8.00.00b7. The fifth, a Generation 1 erased whole first, started with the default options. Its 8 MHz crystal does not start, and it runs on this release's fallback clocks, with the warning as it starts.

**Tested by hand,** on a Generation 3 V1.2, as the changes were made:

- **The MATH commands:** tests/cmm2/nnmath.bas 51 of 51, a 2-4-1 network trained on XOR for 1,000 rounds giving the outputs of the same network in Python to 1e-6; nnbase1.bas 7 of 7; math.bas 58 of 58 with CLAMP's eight new checks.
- **NN:** apps/nn/nn_check.bas 23 of 23 (an array, a PNG and JPEGs, the screen in 16-bit and 256 colours, errors, a USER module beside NN, and the heap given back); nn_models.bas, every output of the four networks for 14 pictures the PC's to the bit; twenty opens, reads and pictures with no heap lost; tests/user's three programs.
- **The nn folder:** nn_digits.bas TEST, 197 of 200 test digits right, every answer the PC's; digits drawn with the keys, each named right; nn_xor.bas's 1,500 rounds in 6.9 seconds.
- **NN on a Generation 1:** MobileNet in 138 ms.

**The SD card on SDIO** was run on the test rig (a CoreH743I with the card wired to SDMMC1, a microSD card): 20 times 4MB of random data written, read back and checked, COPY and INPUT$ checked byte for byte, and write protect and card detect; the merged firmware was run there again. The board it is for is not made yet.

**The replaced file** (13 December) is a build of 5061d90. It was written to a Generation 3 V1.2 in one session (erase, write and verify), and the board's options were loaded back. With it, Peter's program, a cursor linked to a PS/2 mouse in MODE 1,12, followed the mouse at every speed, and the right button ended it. A build of the same code with counters added took 841 packets with no damaged byte, and set 46 dips of the clock aside. The conformance suite on that board: 2,152 checks passed and 5 skipped, in 11 minutes as every file was sent to its card for the first time, with the one failure above, the suite's list without NN.

**The four emulators** (15 December) were run on the released firmware on a Generation 1, and before that on a Generation 1 and a Generation 3 with the development firmware that follows it. Each ran at its machine's own speed on both, with this much of the processor to spare:

| Emulator | Generation 1 | Generation 3 |
|---|---|---|
| Jupiter Ace | 90% | 92% |
| Dragon 64 | 9 to 25% | 24 to 37% |
| MSX, in a game | 43 to 75% | 46 to 79% |
| Acorn Electron | 73 to 76% | 77 to 79% |

They were worked from the serial console: BASIC or Forth, graphics, tapes and disks written and read back on the Dragon and the Electron, and two free cartridge games and a third of 1.2MB on the MSX. Each chapter in the App User Guide lists what has been tried on its program. On a Generation 2 they have not been run.

**Xbox controllers:** a user has tried the wired Xbox controller driver with a genuine controller, and it works.

## Known problems

- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **After OPTION DISK LOAD's restart the WiFi sometimes does not join** ("failed to connect"), seen twice in five on a Generation 1 straight after the firmware was written. WEB CONNECT, or the next restart, joins.
- **The plug-in WiFi module's chip stopped answering** twice on one Generation 2 on 11 December, each time after the test bench's USB power had been tripped, while the Colour Maximite 2 ran on. The network then stops, though MM.INFO(IP ADDRESS) still gives the address, and programs run more slowly, as the firmware goes on asking the chip. A restart (CPU RESTART) brings it back.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some tearing of the picture remains while a page loads, some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen** has been played only in its demo version.
- **The four new emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms.
- **Bluetooth game controllers** have not been tried with a real controller yet. **A Bluetooth keyboard** does not type into a loadable program, and a Bluetooth speaker does not play its sound.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **The mouse changes** of 8.00.00RC1 were tried with a USB mouse; a PS/2 mouse only with a cursor linked to it (see Tested), and an I2C or Bluetooth mouse only by reading the code. **A COM port's character interrupt** was tried on COM1, COM2 and a USB serial device.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

## The manuals

- **The User Manual** is for 8.00.00RC3. New in it: the chapter Neural Networks (what a network is, a layer in MMBasic, loading weights from a file, training with MATH V_OUTER, convolution and pooling, and the NN command: the models, their times, the memory and training one's own); MATH SIGMOID, TANH, SOFTMAX, V_OUTER, CONV2D and POOL and NN in the reference, and CLAMP's ReLU; NN in Appendix N; and the apps' lists in Using MMBasic and Appendix O with every program of the zip.
- **The App User Guide:** the chapter Neural Networks, the nn folder in the Introduction and Appendix A's licences, and the zip's name. Since 15 December, chapters on the Jupiter Ace, the Dragon, the MSX and the Acorn Electron too.
- **Colour Maximite 2 Loadable Programs:** for firmware 8.00.00RC3 (services version 26, unchanged).
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and the Stepper reference** are unchanged.

## Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code: Src/sdio_stm32.c comes from the PicoMite's misc/SDIO.c, written from the SD Physical Layer Simplified Specification with no other driver's code, under the firmware's licence. nn.mod, in the programs zip, has TinyMaix in it (Sipeed, Apache License 2.0), and the example networks come from TinyMaix's examples; nn_digits.bin is trained on the MNIST database by Yann LeCun, Corinna Cortes and Christopher J.C. Burges (Creative Commons Attribution-Share Alike 3.0). The Jupiter Ace and the Dragon emulators are under the GNU GPL version 3, the MSX's and the Electron's under the MIT licence, and C-BIOS under the BSD 2-Clause licence. The App User Guide's Appendix A and the zip's README.txt list them.
