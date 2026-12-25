# Conformance testing for the PicoMite and the CMM2: a plan

10 December 2026. Peter: "develop a core testing mechanism that can run in a reasonable time to ensure all MMBasic
functionality is intact. There should be a standalone app that exercises the loader and system services as part of
the test for applicable builds ... an approach that is both useful and does not require multifarious builds and
peripherals."

This is a plan for one conformance suite shared by the PicoMite firmware (D:\Dropbox\PicoMite\PicoMite, `main` at
67c3811, 8.00.00RC3) and the Colour Maximite 2 firmware (this tree, branch `threads` at 68c7592). Nothing here has
been built. The facts come from a read of both trees on 10 December; file and line references are to those commits.
Paths that begin `tools/`, `tests/`, `Src/`, `Inc/` or `docs/` are in this tree; those that begin `core/`, `misc/`,
`loader/`, `Bas/` or `Testfiles/`, and `AllCommands.h` and `CMakeLists.txt` with line numbers, are in the PicoMite's.
Times marked *target* are design goals, not measurements; figures marked *to measure* are not known yet.

The plan covers the two source trees because the test assets already cross between them: the CMM2's `tools/goldens.py`
is a port of the PicoMite's, `tools/rbtest.py` runs the PicoMite's `Bas/bench/rb*.py` in place, and both read the same
corpus. A pointer to this file is in the PicoMite's `docs/Conformance_Test_Plan.md`.

## What is wrong with what there is

1. **Nothing means "pass".** Both runners compare a program's output with the same board's previous run, and a person
   sorts the differences. The `.expected` files do not help: the latest PC3 run of the corpus scored 115 MATCH of 212
   (20 DIFF, 66 ERROR, 10 NO-EXPECTED, 1 TIMEOUT); the committed CMM2 G2 baseline is 36 MATCH of 112. There is no list
   of expected failures, so every release repeats the triage of version strings, free memory, speeds and random cases.
2. **The main corpus belongs to another project.** `tools/goldens.py:45` here and `Bas/bench/goldens.py:22` on the
   PicoMite read 248 programs from `\\wsl.localhost\Ubuntu\home\peter\src\FUZIX\Applications\mmb2c\tests`. Their
   `.expected` files are the mmb2c translator's output, so most errors are dialect differences, not faults.
3. **The time goes on repetition.** On the CMM2 every program is run twice, only to set a `deterministic` flag
   (`goldens.py:498-513`); the thread list runs 98 programs in each of OPTION COMPILE OFF, ON and SHADOW; the harness
   costs about 4.5 s a program before the program does anything. That is about 1,200 BASIC runs a board, on three
   boards. The one chained PicoMite run on record (`Bas/bench/results/pc3a_progress.txt`, 11 October) took 2 h 47 min
   on one PC3, of which 1 h 50 min was the 55 compiler-internals scripts.
4. **A printed FAIL is not read.** `goldens.py` looks for the word `Error` only. A self-checking program with no
   `.expected` is classed NO-EXPECTED whatever it reports.
5. **Coverage is upside down.** Structures and arrays are tested in three suites. A search of `tests/cmm2`,
   `tests/picomite` and `tests/threads` finds no mention of MKDIR, CHDIR, RMDIR, RENAME, SEEK, FLUSH, POLYGON, RBOX,
   TRIANGLE, ACOS, ASIN, DEG, RAD, CWD$, DIR$ or LOC (checked by grep on 10 December); EOF, LOF, FORMAT$ and BASE$
   appear in a handful of programs as helpers, with no test of their own. On the PicoMite the corpus's pin, I2C, SPI
   and PWM programs all end in "Invalid pin" on the PC3, so none of that is tested.
6. **The PicoMite has no test cycle.** `tools/release_preflight.py` checks that the artefacts exist and are current,
   and runs nothing on a board. The results on file are nearly all from a PC3; there are none for the PicoCalc, the
   RP2350 VGA build, the MIN build or the Bluetooth builds.
7. **Starting a program proves that it starts.** The checklist's "each program in the zip starts on each generation"
   (32 starts a board) asserts nothing about the services the programs use. There is no test program for the loader.
   A program's exit code is printed ("ended with code N") and cannot be read from BASIC. The PicoMite's
   `PMIMG_API_VERSION` is still 1 (`loader/pmimg.h:43`) although services were added after RC2, so the "needs a newer
   firmware" check cannot fire for them.
8. **Tests depend on each other and on the board's state.** `rtest` reads a file that `wtest` writes; two corpus
   programs set the date back and broke three of curl's TLS tests; OPTION settings and MODE leak from one program to
   the next; 17 of `tests/cmm2` use TIMER and several print MM.VER, the heap or the stack depth.

## What actually varies

The problem is smaller than the build list suggests.

- **The PicoMite has 20 builds**, not 38 (`CMakeLists.txt:6-27`; the 38 is 19 UF2 files and 19 BIN files). All are one
  source set, `COMMON_SOURCES`, compiled with different flags.
- **The interpreter core has three shapes:** RP2040 (software doubles, -Os), RP2350 (the DCP, the compiler of OPTION
  COMPILE, PSRAM, a different variable record), and RP2040 MIN (the only build without structures, FM, HELP and
  regular expressions). `STRUCTENABLED` (47) and `rp2350` (42) account for 89 of the 146 `#if` lines in
  `core/MMBasic.c`.
- **The rest is a set of feature flags** that add or remove commands: `PICOMITEVGA`, `HDMI`, `PICOMITEWEB`,
  `USBKEYBOARD`, `GUICONTROLS`, `LOADER`, the Bluetooth pair, `RAYCASTER`, `HDMICUTDOWN`. Of 231 command entries 184
  are in every build; of 126 token entries 112 are.
- **The CMM2 is one binary.** G1, G2 and G3 are told apart at run time (straps PF9 and PF6, the MS7210 probe); what
  differs is memory (8 MB against 32 MB), MODE 16, the 32-bit modes, HDMI, and where a loaded program's memory comes
  from.
- **Everything else is board support:** pin maps, panel initialisation, keyboards. A wrong panel init is a fault, but
  it is not a fault in MMBasic, and no test bench short of one board per panel finds it. It is out of this plan's
  scope and stays with the beta testers. The release notes say so (see *Not machine-tested*).

So the suite tests **capabilities**, each on at least one station, and a static check covers the **shape of every
build** without a board.

## The stations

Fixed, always connected. The compile mode is assigned so that each mode and each memory layout is met once; it is not
multiplied across stations.

| Station | Build | Core | OPTION COMPILE | Loader | WiFi | What only it covers |
|---|---|---|---|---|---|---|
| Pico | PICO | RP2040 | (none) | no | no | The LCD personality on RP2040, full GUI, software doubles |
| Pico W | WEB | RP2040, LOWRAM | (none) | no | yes | WEB on RP2040, the MX170 GUI subset, the low-memory code paths |
| Pico 2 | VGARP2350 | RP2350, no PSRAM | ON | no | no | VGA; the compiled stream held in flash |
| PicoCalc | PICOCALC | RP2350 + PSRAM | SHADOW | yes | yes | The loader on a buffered panel (ST7365P), SQL, USER modules |
| Palm Pico | PICORP2350 | RP2350 + PSRAM | OFF | no | no | The buffered SSD1963, MAP on a panel |
| PC3 | PC3 | RP2350B + PSRAM | ON | yes | yes | HDMI, USB host, Bluetooth host, every loader service |
| CMM2 G1 | the one binary | 8 MB | ON | yes: relocated, borrows the heap | dongle | The G1's memory limits; the 3 MB heap under OPTION COMPILE |
| CMM2 G3 | the one binary | 32 MB | SHADOW | yes: fixed 8 MB | on board | HDMI and its sound; the on-board radio |

The two RP2040 stations have no compiler, so they are the text interpreter by necessity. SHADOW runs the text and the
compiled forms of every statement and stops on a difference (`core/Stream.c:4148-4188`), so the two SHADOW stations
are the cross-check that the three-mode runs were for.

## The suite

### Where it lives

In a repository of its own beside the two firmware trees (decision 1 below), so that neither firmware owns it and
both agents read the same files. Called `<suite>` from here on.

```
<suite>/
  preamble.bas          the assert routines, put in front of every module by the runner
  kernel/k00.bas        the one golden-compared program: what the preamble itself relies on
  probe.bas             prints the station's capabilities
  core/                 tier 1 modules
  cap/                  tier 2 modules
  native/               svctest.c, the CSUB test, the USER module test, their BASIC drivers
  net/                  tier 4 modules and the host's peer
  fixtures/             small data files: pictures, text, a database
  stations/             one profile a station
  surface/              each build's command and function list, by release
  xfail.toml            the known failures, each with its reason
  manual.toml           the keywords that cannot be machine-tested, each with its reason
  mmct.py               the runner
```

### A module

A module is one BASIC program of a few hundred lines that tests one area and ends. About 50 modules replace about
430 programs; fewer, larger programs remove most of the harness's time.

Its first lines say what it needs and what it tests:

```
' REQ: FILE
' DIALECT: any
' COVERS: MKDIR CHDIR RMDIR CWD$( RENAME KILL COPY DIR$(
```

- `REQ` names capabilities (below). A module whose requirements the station lacks is not sent to it.
- `DIALECT` is `any`, `picomite` or `cmm2`. Where the two differ in a detail (drive letters, a path's length), the
  preamble gives a constant set for the platform, so that most modules stay `any`.
- `COVERS` names the keywords the module asserts something about. The coverage ledger is built from these lines.

It reports in lines the runner reads:

```
#CT BEGIN fsops 1
#CT OK 1 mkdir creates
#CT FAIL 2 cwd after chdir | got=A:/ want=A:/ct/x
#CT SKIP 3 long names | no SD card
#CT END fsops pass=1 fail=1 skip=1
```

A module that prints BEGIN and no END has crashed or hung, and fails. An MMBasic error message outside an
`ON ERROR SKIP` fails it. Nothing else in the output is compared with anything.

### Rules for a module

- It prints no version, device name, free memory, stack depth or time.
- It checks a time only against a tolerance, and counts events (a SETTICK fired 5 times) where it can.
- It uses RND only for its range and spread: RANDOMIZE does nothing on the RP2350 (`core/Functions.c:1253`), so a
  seeded sequence is not portable.
- It compares a float with a tolerance: the RP2040's and the RP2350's doubles are different implementations.
- It creates what it reads, in `A:/ct/<module>/`, and removes it. No module depends on another having run.
- It leaves the clock, the options, the mode, the font and the pins as it found them.
- It tests graphics by `PIXEL()` at computed points and by a CRC of a small region, into a framebuffer or a virtual
  display where the build has one, so that the result does not depend on the panel. A CRC over text is kept to one
  built-in font and is marked in the module as the first thing to look at when a font changes.

### The preamble and the kernel

`preamble.bas` holds `ct_begin`, `ct_ok`, `ct_eq_i`, `ct_eq_f` (with a tolerance), `ct_eq_s`, `ct_err` (the last
statement under ON ERROR SKIP gave this error), `ct_skip` and `ct_end`. It uses only what every build has: no
structures, no regular expressions, no long strings. The runner puts it in front of each module before sending, so
the suite relies on no include or library command.

`kernel/k00.bas` tests what the preamble relies on (PRINT, IF, integer and string comparison, a SUB call,
concatenation, STR$) by printing fixed text that the runner compares with `k00.expected`. It is the one golden file
the suite keeps for good (the borrowed programs below are golden only until they are replaced). If it fails on a
station, the station's run stops there.

### Two kinds of test, for the move

- `assert`: the kind described above. All new work is of this kind.
- `golden`: a program taken from the present corpus whose output is compared with a committed `.expected`. Allowed
  only where the output is byte-identical on every station the program runs on. A golden program that differs between
  stations is rewritten as an assert module or dropped. This lets the deterministic part of the corpus (about 115
  programs on the PicoMite) be used from the first day, and it shrinks as modules replace it.

### Known failures

`xfail.toml` lists test, station (or `all`), reason and date. The runner's verdict:

- a failure that is not listed: red;
- a listed failure: reported, not red;
- a listed test that passes: reported as "fixed: remove from xfail", so that the list cannot rot.

This file replaces the triage. A release's notes quote it.

## The runner

`mmct.py`, one program for both firmwares, made from `tools/goldens.py` (the `Board` class, ZMODEM, `run_program`,
the ST-Link recovery) and the PicoMite's `Bas/elite_tools/pc3.py` and `Bas/bench/flash.py`, `flash7.py`, `fwsum.py`.

**A station's profile** (`stations/pc3.toml`):

- how to find it: the serial adapter's USB serial number or VID:PID, not a COM number (the present COM-port to
  ST-Link table is hard-coded and breaks when a port moves);
- baud rate and console kind (USB CDC, UART);
- how files are sent: XMODEM to A: on the PicoMite (with the exact length restored, because the loader refuses a
  padded file), ZMODEM batches to the SD card on the CMM2;
- how it is reset: `CPU RESTART`, the watchdog, ST-Link on the CMM2;
- its build's name, for the surface check and for flashing;
- the setup lines sent after a flash (the options that make the station what it is);
- capabilities that cannot be probed: `LOOP` (a jumper between two named pins), `WIFI` (joined to the bench's access
  point), `AUDIO`, a free pin's number;
- its OPTION COMPILE mode.

**A run** on one station:

1. Find the station; read MM.VER and MM.DEVICE$; refuse if the firmware is not the build the profile names.
2. Run `probe.bas` and `LIST COMMANDS` / `LIST FUNCTIONS`; build the capability set: `RP2040`, `RP2350`, `CMM2`,
   `G1`, `G3`, `PSRAM`, `SD`, `DISPLAY`, `FRAMEBUFFER`, `STRUCT`, `LOADER`, `COMPILE`, and `CMD:name` / `FUN:name` for
   every keyword the firmware lists.
3. Compare the listed keywords with `surface/<release>/<build>.txt` (tier 0). A difference is a failure of the
   station's run, reported before any module is sent.
4. Send what is missing or changed, once.
5. Run the kernel, then each module the capabilities allow: put the station in its clean state (the profile's
   lines: the default mode, OPTION settings that persist, NEW), RUN, read to `#CT END` or the module's time limit.
6. A module that overruns: Ctrl-C twice; if there is no prompt, the reset the profile names; the module fails as
   HUNG and the run goes on. Each module also arms the watchdog at its start and disarms it at its end, so that a
   board that stops answering restarts itself.
7. Write `results/<release>/<station>.json` and a one-page summary; exit 0 only if nothing is red.

**All eight stations run at once**, one process each, from one command. The wall time of a release's run is the
slowest station's, not the sum.

The runner prints nothing that needs reading when the result is green.

## The tiers

| Tier | Where | What | Target |
|---|---|---|---|
| 0 Static | The PC | The surface of every build, the coverage ledger, the services' layout, host unit tests | 2 min |
| 1 Core | All 8 stations | The language and its file system | 5 min |
| 2 Capability | Stations that have it | Graphics, GUI, threads, interrupts, program storage, pins | 5 min |
| 3 Native | Loader stations; CSUBs on all | `svctest`, the CSUB call table, a USER module, two real programs | 2 min |
| 4 Network | The 5 WiFi stations | TCP, UDP, DNS from BASIC and from a program, against the runner | 2 min |
| 5 Human | Stations with a screen or sound | One picture, one tone, one key | 5 min in all |

Target for a station: under 15 minutes. Target for the bench: about 20 minutes.

### Tier 0: static, no board

**The surface of every build.** A build step preprocesses `AllCommands.h` with each of the 20 builds' definitions
and writes the build's commands and functions, in table order, to `surface/<release>/<build>.txt`; the CMM2's comes
from `tools/manual/inventory.py`, which already reads `Inc/allcommands.h`. Three uses:

- The difference from the previous release's files is the list of keywords added, removed or moved, for all 20
  builds, with no board. It goes in the release notes.
- A change in table order is a change in token values, which is the checklist's "if the token table changed" (section
  3, `IMAGE_FORMAT`): it becomes a check, not a memory.
- A station's `LIST COMMANDS` must equal its build's file.

A first thing for it to settle: `Draw3D`, `Turtle` and `Tilemap(` are not registered on PICOCALC or WEBUSBRP2350
(`AllCommands.h:646`, `687`, `916` test `PICOMITEHDMIWEB`, which those builds do not define), while
`docs/PicoCalc_Build_Review.md` lists Turtle as in the build (decision 3).

**The coverage ledger.** `inventory.py` lists every command, function and sub-keyword from the source (it follows
`checkstring()` two calls deep). It is ported to the PicoMite. Joined with the modules' `COVERS` lines and
`manual.toml`, it gives, for each firmware:

- covered by a module;
- classed as not machine-testable, with the reason (EDIT's screen, UPDATE FIRMWARE, a sensor);
- neither: the work list, in order.

"All MMBasic functionality is intact" is then a count that a release quotes, and a new command with no test shows
the day it is added.

**The services' layout.** A header of `_Static_assert(offsetof(struct cmm2_services, x) == n)` lines, generated at
each release from the released header, compiled into the firmware. Moving or removing a service then fails the
build. "The services only grow" (checklist section 3) stops being a line to remember.

**Host unit tests.** `tests/host` as it is (`Zone.c`, `Clock.c`, `Warp.c` under gcc): seconds.

### Tier 1: core, every station

Each line is one module. The names are provisional; the ledger decides the final contents.

| Module | Covers |
|---|---|
| `tokens` | Literals (decimal, &H, &O, &B, exponent), line continuation, comments, case, the longest line |
| `expr` | Precedence, integer and float mixing, 64-bit edges, shifts, AND OR XOR NOT INV, `\`, MOD, `^` with negatives |
| `numfun` | ABS SGN INT FIX CINT SQR EXP LOG, SIN COS TAN ATN ASIN ACOS ATAN2, DEG RAD PI, MAX MIN, RND's range |
| `convert` | VAL STR$ HEX$ OCT$ BIN$ BASE$ FORMAT$ CHR$ ASC BIN2STR$ STR2BIN |
| `strings` | LEFT$ RIGHT$ MID$ (and as a command), INSTR LCASE$ UCASE$ SPACE$ STRING$ FIELD$ LEN, comparison, the 255 limit |
| `longstr` | LONGSTRING and its functions |
| `vars` | DIM, the types, OPTION EXPLICIT / DEFAULT / BASE, CONST, STATIC, LOCAL, scope, name length, ERASE, BOUND |
| `arrays` | Dimensions to the build's limit, whole-array operations, arrays as arguments, SORT |
| `flow` | IF, SELECT CASE, DO and its forms, FOR with STEP, EXIT, CONTINUE, GOTO, GOSUB, ON GOTO |
| `subfun` | SUB, FUNCTION, BYVAL, BYREF, optional arguments, recursion, CALL |
| `errors` | ON ERROR SKIP / IGNORE / ABORT, MM.ERRNO, MM.ERRMSG$, ERROR, the text of a fixed list of errors |
| `data` | DATA, READ, RESTORE, READ SAVE / RESTORE |
| `struct` | TYPE and its uses (REQ STRUCT): the dozen struct programs of `Testfiles` folded into one |
| `math` | The MATH command and function: matrices, vectors, statistics, FFT, the CRCs |
| `text` | JSON$, regular expressions, BITS (each REQ what it needs) |
| `datetime` | DATE$, TIME$, EPOCH, DATETIME$, DAY$, the time zone: read, converted, never set |
| `timing` | TIMER runs forward, PAUSE within a tolerance, SETTICK counted |
| `file` | OPEN in each mode, PRINT #, INPUT #, LINE INPUT #, INPUT$, EOF, LOC, LOF, SEEK, FLUSH, random access |
| `fsops` | MKDIR CHDIR RMDIR CWD$ RENAME KILL COPY DIR$, MM.INFO(EXISTS ...), long names; on each drive present |
| `program` | CHAIN with its variables, RUN with a command line, MM.CMDLINE$ |
| `limits` | The documented limits the build's configuration gives: dimensions, SUB count, path length, string length |

The seven crash checks of `tools/crashers_test.py` join as a module of their own.

### Tier 2: capability

| Module | REQ | Covers |
|---|---|---|
| `prims` | DISPLAY | PIXEL LINE BOX RBOX CIRCLE TRIANGLE POLYGON ARC, by readback |
| `gtext` | DISPLAY | TEXT's box and alignment, FONT, one font's CRC |
| `colour` | DISPLAY | RGB(), MAP and the palette where the build has them |
| `blit` | DISPLAY | BLIT, SPRITE, collisions |
| `fbuf` | FRAMEBUFFER | FRAMEBUFFER and its copies; the four existing model tests (affine, warp, resize, clip) |
| `tilemap` | FUN:TILEMAP( | TILEMAP |
| `image` | DISPLAY, FILE | BMP, JPG and PNG decoded from `fixtures/` to known CRCs (`tools/gen_bmps.py` and its fellows make them) |
| `modes` | CMD:MODE | Every mode the build documents gives its MM.HRES, MM.VRES and depth; a refused mode gives its error |
| `gui` | GUICONTROLS | Controls made, driven by GUI CLICK, read by CTRLVAL |
| `g3d` | as named | DRAW3D, RAY, TURTLE, each where registered |
| `threads` | CMD:THREAD | The general thread tests, once, in the station's compile mode |
| `intr` | none | SETTICK, ON KEY (the runner sends the key), ON ERROR in an interrupt |
| `storage` | none | Flash slots, LIBRARY, VAR SAVE / RESTORE |
| `options` | none | An option set, the board restarted, the option still set, then put back |
| `pins` | a free pin | SETPIN in and out read back on the pin itself, PWM set up and stopped, an ADC read in range |
| `loop` | LOOP | A COM port to itself, a pin interrupt, PULSIN, a measured PWM: only where the jumper is fitted |
| `audio` | AUDIO | PLAY TONE starts and stops, the state that MM.INFO reports; nothing is listened to |
| `xfer` | none | A file sent and fetched by XMODEM (ZMODEM on the CMM2) and compared, by the runner |
| `picomode` | CMM2 | OPTION PICOMITE: the six programs of `tests/picomite` |

`pins` needs no wire: an RP2040 or RP2350 pin set as an output reads back its own pad. `loop` is the only module
that needs anything fitted, and one jumper a station is the most this plan asks for (decision 4).

### Tier 3: native

**`svctest`**: one source, `native/svctest.c`, built by both SDKs (`tools/sdk/build.py` in each tree). It uses the
82 services the two tables share by name, with sections under `PMIMG_H` / `CMM2IMG_H` for the rest (5 on the
PicoMite only, 46 on the CMM2 only). It reports in the same `#CT` lines on the console and writes them to
`A:/ct/svctest.log`; its exit code is its count of failures. `svctest <section>` runs one section.

| Section | What it checks |
|---|---|
| `abi` | `version` and `size`; the offset of every entry it was compiled with against the table's size; the start block |
| `args` | argc and argv as BASIC passed them, on both platforms' forms of RUN |
| `console` | `con_puts`, `con_putc`, `con_screen(0)`; `con_getc` with bytes the runner sends |
| `time` | `micros` runs forward, `delay_us` within a tolerance, `datetime` in range; the CMM2's zone services |
| `memory` | The heap's bounds, a pattern over all of it, `alloc` / `release`, `mem_copy` / `mem_fill` / `mem_move` |
| `maths` | Known values through `doubles` (PicoMite) and `libm` (CMM2), and through the compiler's own float code |
| `files` | Every file service on each drive present: a round trip, seek, truncate, rename, stat, the error statuses |
| `dirs` | Make, change, read, current, remove |
| `video` | Each mode the build should accept, and that it refuses the rest with -1; a pattern drawn in the framebuffer and its CRC; the palette; on the CMM2 the `gfx_` services against `gfx_read` |
| `audio` | `audio_start`, the fill routine called at the right rate for 200 ms, `audio_stop`; the CMM2's music state |
| `input` | The key, mouse, gamepad and touch services return "nothing" and do not fault |
| `io` | A free pin set and read; I2C, SPI and COM opened and closed; the error statuses; the loop-back where fitted |
| `net` | -19 where there is no WiFi; elsewhere tier 4 |
| `exit` | `svctest exit r N`, `exit x N`, `exit l N`: return from main, `exit()`, `leave()`, each giving N |
| `break` | Ctrl-C from the runner: `poll()` returns 1; with `break_take()` the BASIC program goes on |
| `leak` | Leaves files open, a pin set, blocks allocated, the mode changed, and ends |

The BASIC driver, `native/t_loader.bas`, is an ordinary module:

- runs `svctest` from inside a program and checks that its own variables and open file survive;
- reads the log and reports its lines as its own;
- after `svctest leak`, checks that the firmware tidied up: the file can be opened, the pin is free, the heap is what
  it was, the mode and font are back;
- runs a second image built with a forced base (`--base`), so that relocation is always tested, not only on a G1;
- runs images the build script has spoiled, each of which must be refused with its documented error under
  ON ERROR SKIP: a wrong CRC, a wrong magic, `api_version` one higher, a truncated file, a padded file, and on a G1
  a `--g2` image.

Two tests are destructive and run last: a fault in the program restarts the board and the board comes back to the
prompt; a stack overflow on the PicoMite is caught by PSPLIM.

**CSUBs**, on every build including the RP2040 ones, which have no loader: a CSUB that calls through the
`CallTable[]` entries it can check (`core/CFunction.c:43`), made by the existing generator
(`tools/gen_csubtests.py` here makes the CMM2's from the PicoMite's sources). This is the native-code check for the
four stations without the loader.

**A USER module**: `examples/user/modtest.c` brought up to the same reporting.

**Two real programs**, as the proof that shipped binaries still run without rebuilding: `zip` (make an archive from
`fixtures/`, extract it, compare CRCs) and `sql` (a script against a fixture database, the result compared). Both
are console programs with a result that can be checked.

The games and emulators leave the release gate. Each is run when its own source changes or when a service it uses
changes (see *What is retired*).

### Tier 4: network

The runner is the peer: it listens on the bench's network for TCP and UDP and serves one file over HTTP.

- From BASIC (`REQ WIFI`): the address is set, a name resolves, a TCP connection sends and receives a known block,
  UDP the same, a file fetched by HTTP has its CRC.
- From `svctest net`: the same through `net_ifconfig`, `net_dns` and the socket services.
- On the loader stations, `curl` fetches the runner's file: one fetch, in place of the 41 tests and eight 8 MB
  downloads, which become on-demand.

Five stations have WiFi, which covers the PicoMite's CYW43 on both chips and both of the CMM2's radio paths in
current hardware (the G1's dongle, the G3's on-board RM2).

### Tier 5: human

One sheet, about five minutes for the bench, at a release only. The runner shows a test card on each screen (colour
bars, a grid, text in two fonts, the station's name and firmware version) and plays one second of tone where there
is sound; the person ticks each station, and presses one key on each keyboard (the PicoCalc's, the PC3's and the
CMM2s' USB keyboards, the Pico 2's PS/2 keyboard). This replaces "every video mode; the sound" by eye and ear:
the modes' geometry is tested in `modes`, and the eye confirms only that a picture reaches the glass.

## Builds with no station

At a release only, after the stations' own runs, the runner flashes each station that can take another build with
no change of hardware, applies the profile's setup lines, runs the surface check and tier 1, and flashes the
station's own build back (`fwsum.py` verifies each write).

| Station | Also runs | Why it matters |
|---|---|---|
| Pico | PICOMIN | The third shape of the core: no structures, FM, HELP or regular expressions |
| Pico | VGA, with no monitor | RP2040 VGA: two modes, the smaller variable table |
| Pico 2 | PICORP2350, with no panel | RP2350 without PSRAM on the LCD personality |
| PicoCalc | WEBRP2350 | WiFi with an unbuffered panel driver |
| PC3 | HDMIUSB, HDMIWEB, HDMIBTH | `HDMICUTDOWN`, `NOPWMAUDIO`, the loader without WiFi |

With the six stations' own builds that is 12 of the 20 (the Pico 2's PICORP2350 is the Palm Pico's build again, on
different memory), and every functional flag but the Bluetooth console's (PICOBT) is compiled into at least one
build that ran. About 5 minutes a build, *to measure*.

## Not machine-tested

Stated in each release's notes, so that the gap is said and not implied:

- **The loader on a buffered SSD1963.** Only WEBUSBRP2350 has both, and no station runs it. The PicoCalc runs the
  same buffered-panel code on a different panel.
- **The RP2040 USB-host builds** (PICOUSB, VGAUSB): the USB port becomes the host, so they need a UART console.
- **PICOBT's Bluetooth console**, unless the PicoCalc's module proves able to run it.
- **The CMM2 G2:** VGA with 32 MB (MODE 16 and the 32-bit modes over VGA), and the G2's WiFi add-on on SPI2.
- **Every panel driver but ST7365P and SSD1963_5_BUFF**, VGA222, VS1053 sound, the cameras, GPS, the stepper and
  the other attached hardware.
- **What a person sees and hears** beyond tier 5's one picture and one tone.

## Changes asked of the firmware

Small, and each closes a gap the review found:

1. **The exit code readable from BASIC** on both firmwares (decision 2 for its name). Today only the runner can see
   it, by reading "ended with code N".
2. **The layout check** of tier 0 compiled in, on both.
3. **`PMIMG_API_VERSION` raised** at the PicoMite's 8.00.00 for the services added since version 1 was fixed, so that
   a program built for them is refused by an older firmware with the proper message.
4. **A build step that writes the surface file** for each of the 20 builds (`buildpicomite.bat` already builds them
   all).

Nothing else in the firmware changes for this plan.

## What is retired, and what becomes on-demand

Retired from the release gate when phase 4 is done:

- the second run of every program;
- the mmb2c corpus and `Testfiles` run as they stand, on either firmware (their useful members will be modules);
- three compile modes on every board;
- "each program in the zip starts";
- the sweeps of forum demos, and games run with no input;
- comparison with the previous run as the criterion;
- benchmark timings as pass or fail (the README says single figures move several percent from code placement
  alone); their CHECK lines stay, as golden tests.

Kept, and run when the named area changes:

| Suite | Run when this changes |
|---|---|
| The compiler's internals: the PicoMite's `rb*.py` and symbols scripts (1 h 50 min), `tools/rbtest.py`, `threadcheck.py` in three modes | `Stream.c`, `Symbols.c`, the tokeniser |
| The editor and file manager: `tests/editor`, `tools/edit_test.py`, `vt100drive.py` | `Editor.c`, the FM |
| SP Tools | A release, as a soak run in the background; not part of the verdict |
| curl's own tests, MQTT, telnet, TFTP (`tests/wifi`) | The network stack |
| Each loadable program's own tests (zeptoforth's, MicroPython's book, the SQL samples) | That program, or a service it uses (`tools/zip_apps_check.py` knows what was rebuilt) |
| The game ports' traces | The graphics or sound they use |
| `tests/audio`, `tests/opl`, `tests/loopback` | Sound; the stepper and its fellows |
| The upgrade from the previous release (checklist section 3) | Every release: it stays as it is |

## Phases

Each ends in something that runs.

**Phase 1: the runner and the first verdict.**
`mmct.py`, the `#CT` lines, the preamble, the kernel, the probe, eight profiles. Brought in as they are: the
programs that already check themselves (about 28 of `tests/cmm2`, about 25 of `Testfiles`, the four model tests,
`ssd_check.bas`, the crash checks, the five unwired interrupt tests) and, as `golden`, the corpus programs whose
output is the same on all stations. `xfail.toml` started from what fails.
*Done when* one command runs all eight stations at once and gives a verdict a person does not have to interpret;
the time is measured.

**Phase 2: the surface and the ledger.**
The surface files for 20 builds and the CMM2; `inventory.py` on the PicoMite; the ledger. Then modules written in
the ledger's order, the file system and the numeric and string functions first, and the borrowed programs folded
into them.
*Done when* every keyword in both command tables is covered or is in `manual.toml` with its reason, and no module
is of the `golden` kind except the kernel and the benchmark CHECK lines.

**Phase 3: native.**
`svctest`, its driver, the spoiled images, the layout check, the exit code, the CSUB test, the USER module, `zip`
and `sql`.
*Done when* `svctest` is green on the PicoCalc, the PC3, the G1 and the G3, each spoiled image is refused, and the
leak test passes.

**Phase 4: the network, the rotation, the hand-over.**
Tier 4; the flashing rotation; tier 5's test card. `docs/Release_Checklist.md` section 5 rewritten to "the
conformance run is green for the release commit; the on-demand suites for what changed; tier 5's sheet".
`tools/release_preflight.py` on the PicoMite refuses a release without a green summary for its commit. The old
cycle stops.

## Decisions wanted

1. **Where the suite lives.** Recommended: a repository of its own beside the two firmware trees. The alternative is
   a folder in the PicoMite tree that the CMM2's tools read in place, as they read `Testfiles` now.
2. **The exit code's name in BASIC**, and whether the PicoMite's API version is raised at 8.00.00 or left until the
   table is declared stable.
3. **`Draw3D`, `Turtle` and `Tilemap(` on PICOCALC and WEBUSBRP2350:** left out on purpose, or an oversight?
4. **One jumper on each station** for the `loop` module, or no wires at all.
5. **The rotation at every release**, or only at a full release and not at betas and release candidates.

## Where it stands (12 December 2026)

Phases 1 to 4 are built; the suite is `D:\Dropbox\PicoMite\mmbasic-conformance` (its README says how to run it).
Decision 1 was taken by default: a folder of its own, beside the PicoMite tree.

| Station | Build | Last complete run |
|---|---|---|
| PC3 | PC3, 8.00.00RC4 (MM.VER 8.000054) | green, 11 December: 89 modules and the surface check, 2,109 checks, no known failures, 12 min 35 s, the network tier included |
| CMM2 G3 | CMM2, 8.00.00RC2 release file | green, 12 December (suite a305c38): 82 modules and the surface check, 2,063 checks, no known failures, 3 min 42 s |
| CMM2 G1 | CMM2, 8.00.00RC2 release file | green, 12 December (suite a305c38): 82 modules and the surface check, 2,061 checks, no known failures |
| WebMite (RP2040) | WEB | green, 11 December: 71 modules and the surface check, 1,558 checks, 1 known failure (WEB TCP CLIENT READ, put right in the source since) |
| PicoCalc | PICOCALC, built from fc1451b | green, 11 December: 75 modules and the surface check, 1,919 checks, 8 min 35 s; then SQL (27) and the network tier (44) |
| Palm Pico | PICORP2350 | 1,698 checks passed; five modules failed on assumptions that held only on the PC3, were made portable and pass singly; no complete run since |
| CMM2 G2 | CMM2, 8.00.00RC2 release file | green, 12 December: 82 modules and the surface check, 2,061 checks, no known failures, 3 min 29 s |
| Pico, Pico 2 (VGA) | | no profile yet |

One module serves both firmwares wherever both have the feature: of the suite's modules only block comments, PIO, the
PicoMite's PWM check (the CMM2 runs its own `tests/io/pwm.bas`), the SD-then-SPI hang test and the PicoMite forms of
seven thread tests are the PicoMite's alone. The native images are built for each family (`native/build.py`).

The suite is on GitHub, public: https://github.com/UKTailwind/mmbasic-conformance. On 12 December it became the
Colour Maximite 2's check before a release, on a G1, a G2 and a G3 (Peter); the CMM2 firmware session runs it.

A run begins with `CPU RESTART` (Peter, 11 December), so every run starts from the board as a reset leaves it.

The CMM2's pins (Peter, 12 December): the profiles list GP0-GP9, GP14-GP20 and GP26-GP28 as free. Pin 40 (GP10, the
factory reset) and the Wi-Fi module's pins (32, 33, 38, 40) are never driven, SPI2 is never opened, and a pin is
used by one name only (GP43 is GP6): the runner refuses a CMM2 profile that lists any of them.

- **Tier 0** is `mmct.py static`: the surface of all 20 PicoMite builds and the CMM2 from the source, and the lock on
  the services table of each firmware. No board; about three minutes with the surface regenerated.
- **Tier 3** is `native/`: `svctest.app`, the CSUBs, the SDK's USER module, zip and SQLite as shipped.
- **Tier 4** is `net/`: the runner is the peer. BASIC's WEB client commands, the loader's sockets, curl.
- **Tier 5** is `mmct.py card STATION` and `human/SHEET.md`.
- **The ledger** for the PC3: 234 of 348 keywords covered, 29 classed as not machine-testable, 85 with nothing.

Not as the plan says:

- The modules do not arm the watchdog (an error leaves it armed and the board would restart under the runner). A
  hang is ended by Ctrl-C, and then by the profile's reset command: the PC3's is its debug probe. A station without
  one (the PicoCalc, the Palm Pico) needs a hand.
- The layout check is the suite's lock (`tools/abi.py`), not a `_Static_assert` in the firmware, and the exit code
  is still not readable from BASIC: neither has been added to the firmware.
- Programs that already checked themselves are run as they are (`borrowed.toml`: 15 of `Testfiles`, 28 thread
  tests), not yet folded into modules, so phase 2's finish line is not reached.
- The stations run one at a time, not all at once.
- The rotation through the builds with no station is by hand: flash, set the options, `mmct.py run STATION --build
  NAME`. The runner does not flash.
- The release checklist's section 5 and `release_preflight.py` are unchanged: the hand-over waits until every
  station has a profile and a green run.

What the suite found in the firmware and its documents went to Peter as it was found; most was put right in
ad091eb, 3a23b75 and fc1451b. Open on 11 December: after a file is written on the SD card of a PC3 (SDIO), SPI( on a
closed port waits for ever (`cap/spi_after_sd.bas`); a second WEB OPEN TCP CLIENT is taken while one is open, where
the manual says the first must be closed; and how deep a FUNCTION can recurse differs a great deal between builds
(21 on a PC3, 12 on a Palm Pico, 10 on a PicoCalc).

## Where the facts came from

Four reads of the two trees on 10 December 2026: the CMM2's tests and tools; the PicoMite's `Testfiles`, `Bas` and
tools; the build definitions and command tables of both; the loaders, their headers and SDKs. Checked directly
afterwards: `LOADER_VARIANTS` (`CMakeLists.txt:287-292`), the corpus path in both `goldens.py`, the exit code's
printing (`misc/Loader.c:2190-2194`), `PMIMG_API_VERSION`, the gates on `Draw3D`, `Turtle` and `Tilemap(`, that
`LIST COMMANDS`, `LIST FUNCTIONS`, `GUI CLICK`, `WATCHDOG` and `MATH(CRC32` exist on both firmwares, and that the
PicoCalc's panel is the buffered ST7365P. The durations of past runs were worked out from file times in a Dropbox
folder and are approximate. The stations' builds and hardware are as Peter gave them on 10 December.
