# Memory and Limits

!NOTE PicoMite: the figures in this chapter are the Colour Maximite 2's. The PicoMite's are in *The PicoMite*, at the end of the chapter.

## What a thread takes

A thread takes two blocks of memory while it runs, both freed when it ends:

- **its stack**: 20 KB unless SIZE or THREAD SIZE says otherwise. It comes from the fast memory inside the processor while plenty of that is free, and from the SDRAM otherwise;
- **its record**: the thread's own lists of its FOR loops, DO loops, calls, temporary strings and local variables, with its other state. Its size follows LOCALS and NEST: about 6 KB by default, about 2 KB at the smallest.

{widths: 50,25,25}
| Thread | Stack | In all |
|---|---|---|
| The default (SIZE 20 LOCALS 48 NEST 20) | 20 KB | about 26 KB |
| SIZE 12 LOCALS 8 | 12 KB | about 17 KB |
| SIZE 12 LOCALS 8 NEST 4 | 12 KB | about 14 KB |

On a Generation 1, with about 4 MB of memory for programs, and on a Generation 2 or 3, with about 15 MB, sixteen threads fit easily. A thread that runs EXECUTE takes another 512 bytes from its first EXECUTE to its end.

## The stack

A thread's stack holds the SUBs and FUNCTIONs it is inside. SUB calls take almost none of it. FUNCTION calls take about 1 KB each for a FUNCTION with a parameter, more with LOCAL variables or for a string FUNCTION. The commands themselves need room below that, up to about 2.5 KB for the deepest (JSON$ at its 64 levels): every stack keeps 4.5 KB free for them and for the interrupts' handlers.

With the default 20 KB, a recursive FUNCTION with one parameter can go about 15 deep in a thread (14 with OPTION COMPILE ON), and about 6 with SIZE 12, the smallest. To choose a size:

1. Run the program through the deepest work each thread does.
2. Look at THREAD LIST: "stack used at most n of m".
3. Give each thread SIZE enough for its most, with a few KB to spare.

A thread that only loops and pauses, and calls SUBs, needs very little: SIZE 12, the smallest, is plenty.

## How much is left

Two functions tell a program where it stands:

- **MM.INFO(STACK FREE)** is the stack left before "Stack overflow", in bytes, in the main program or in the thread that asks. A new thread of the default SIZE has about 13.5 KB at the start of its SUB, and each level of a FUNCTION that calls itself takes about 1.1 KB of it. Near the limit it can read a little below 0: the check is made as each expression starts, and the 4.5 KB below that is there so that the statement can finish.
- **MM.INFO(THREAD FREE)** is the largest block of memory a thread can be given, in bytes. A thread's record always comes from the SDRAM, and its stack too when the processor's own memory has too little to spare, so THREAD START fails with "Not enough memory for a thread" only when this is smaller than the record (about 6 KB by default) or the stack. MM.INFO(HEAP) is not the figure to test: it adds up every free piece of both memories.

"Not enough memory for a thread" is an error like any other, so ON ERROR SKIP before THREAD START lets a program carry on with fewer threads.

## Local variables

Each thread has room for a number of LOCAL variables at once: 48 unless LOCALS or THREAD SIZE says otherwise. Every LOCAL, every parameter of every SUB and FUNCTION it is inside, and a FUNCTION's own result each take one. A FUNCTION that calls itself 14 deep with one parameter and one LOCAL needs 3 x 15 = 45. Running out is the error "Not enough Local variable memory".

All the threads' local variables come from one table of 512, which the main program shares, so the more each thread has, the fewer threads can run: with 48 each, about ten. LOCALS 8 for small threads lets all sixteen run.

## Loops and calls (NEST)

Each thread keeps its own lists of the loops and calls it is inside, and NEST says how long they are: 20 unless NEST or THREAD SIZE says otherwise. With NEST d a thread may be:

- d FOR loops inside each other;
- d DO loops inside each other;
- d SUB, FUNCTION and GOSUB calls deep, counted from its own SUB. An interrupt routine that runs in the thread counts as one of them.

Going deeper is the usual error: "Too many nested FOR loops", "Too many nested DO or WHILE loops", "Too many nested SUB/FUN" or "Too many nested GOSUB". NEST also sets how many temporary strings the thread's expressions may hold at once (64 and 16 more for each level), which no ordinary statement comes near; running out is "Not enough temporary memory".

The main program's lists are the ones it always had, 100 deep, whatever the threads are given. A thread that loops, pauses and calls a SUB or two needs no more than NEST 4, the smallest.

## Limits

{widths: 50,50}
| What | Limit |
|---|---|
| Threads at once | 16 (numbered 1 to 16), and the main program |
| Arguments to THREAD START | 16 |
| Stack (SIZE) | 12 to 512 KB, 20 by default |
| Local variables (LOCALS) | 8 to 256, 48 by default |
| Loops and calls deep (NEST) | 4 to 100, 20 by default |
| Time slice (THREAD SLICE) | 1 to 100 ms, 1 by default |
| Priority (PRIORITY, THREAD PRIORITY) | 1 to 10, 1 by default |
| Locks | 16 |
| Flags | 64 (FLAG(0) to FLAG(63)) |

## What cannot be done in a thread

These are refused in a thread other than the main program ("Not allowed in a thread"):

- RUN, CHAIN, FLASH RUN, FLASH CHAIN, RAM RUN, RAM CHAIN and LIBRARY LOAD, which replace the program;
- LIST, DEBUG BREAK, XMODEM and ZMODEM, which take over the console;
- MsgBox() and GUI CLICK, which take interrupts while they wait in a way only the main program can.

These are refused while any thread is running ("Not allowed while a thread is running"), as another thread may be using the variable or memory they change:

- ERASE, REDIM and CLEAR;
- SAVE CONTEXT and LOAD CONTEXT.

And these are not possible:

- THREAD START at the command prompt;
- CONTINUE after a program with threads has stopped.

## Things to know

- **FRAMEBUFFER CLOSE** is refused while any thread writes to the framebuffer ("Framebuffer is set for write").
- **MODE** gives every thread the new mode's print position, colours, font and write page.
- **CLS** puts only the running thread's print position back to the top.
- **TIMER = 0** in one thread sets the timer for all.
- **OPTION settings** (BASE, DEFAULT, EXPLICIT, ANGLE and the rest) are the program's: set them before the threads start.
- **Loadable programs** (RUN "name.app"), the C compiler's programs and MicroPython do not use threads.
- **A CSUB is a single statement:** the other threads wait while it runs, unless it calls CSubYield (a THREAD YIELD in a routine converted by mmb2csub), which lets them have their turns (see *How Threads Run*).

## The PicoMite

**What a thread takes.** Its stack and its record come from the part of the heap in the processor's own memory, the SRAM, while that has room for them, and otherwise from the PSRAM, where there is one: the PC3, the HDMIUSB with OPTION PSRAM, and any RP2350 with its PSRAM enabled (from the PicoMite's 8.00.00b6; before it, from the SRAM alone). On a PicoMite PC3 a thread of the defaults takes 10,752 bytes, its 8 KB stack and its record, and one of SIZE 6 LOCALS 8 NEST 4 takes 7,936. The SRAM's heap is 104 KB on the PC3: seven threads of the defaults fit in it beside a program of a fair size, and the eighth goes to the PSRAM. The RP2040 builds have no PSRAM, and their 114 to 155 KB takes eight. A thread whose stack is in the PSRAM runs about a tenth slower: the same loop of FUNCTION calls took 225 ms on a stack in the SRAM and 248 ms on one in the PSRAM. The PSRAM cannot be read while the flash is written, so when such a thread writes to the flash (a file on drive A:, VAR SAVE, an OPTION), the firmware does the writing on the main program's stack, which is in the SRAM; the program need do nothing about it.

**The stack.** A FUNCTION call takes about 1.3 KB of a thread's stack as text on a PC3, 1.4 KB on the RP2040, and about 0.65 KB with OPTION COMPILE ON; SUB calls take none. Below the stack check's floor every thread keeps 3 KB for the commands themselves, as the Colour Maximite 2 keeps 4.5 KB: the deepest measured (a TLS request, PRINT's formatting of a number, an error raised inside an expression) go about 2 KB below the statement that runs them, and LOAD PNG about 1.6 KB. A thread of the default 8 KB can be about three FUNCTIONs deep as text on a PC3, two on the RP2040, and about six with OPTION COMPILE ON. Choose SIZE with THREAD LIST, as above.

**How much is left.** MM.INFO(STACK FREE) is as above, the floor 3 KB above the bottom of a thread's stack, in the SRAM or the PSRAM alike. MM.INFO(THREAD FREE) is the larger of the SRAM's and the PSRAM's largest free blocks (about 5.7 MB on a PC3), as a thread's stack and its record come from one or the other: THREAD START fails only when neither has room. MM.INFO(HEAP) and MEMORY add up every free piece of both, so they are not the figure to test. A thread of the defaults needs its SIZE in one block, and about 3.5 KB for its record.

**Local variables.** All the threads' local variables come from the local variable region, the table OPTION LOCAL VARIABLES sets: 256 slots on the PC3 and 192 or 240 on the other builds, shared with the main program's locals. A thread's LOCALS may be up to half of it. Eight threads of the default LOCALS fit: eight of 24 in the PC3's 256, eight of 16 in an RP2040's 192.

**Loops and calls.** NEST is 4 to 50. The main program's own lists are the ones it always had: 20 FOR loops, 20 DO loops and 50 calls deep, whatever the threads are given.

{widths: 50,50}
| What | Limit on the PicoMite |
|---|---|
| Threads at once | 8 (numbered 1 to 8), and the main program |
| Arguments to THREAD START | 16 |
| Stack (SIZE) | 6 to 512 KB, 8 by default |
| Local variables (LOCALS) | 8 to half the local variable region; 24 by default on the RP2350, 16 on the RP2040 |
| Loops and calls deep (NEST) | 4 to 50; 8 by default on the RP2350, 6 on the RP2040 |
| Time slice, priority, locks and flags | As the Colour Maximite 2's |

**What cannot be done in a thread.** These are refused in a thread other than the main program ("Not allowed in a thread"): RUN, CHAIN, FLASH RUN, FLASH CHAIN, RAM RUN, RAM CHAIN, NEW, LOAD of a program, LIBRARY, AUTOSAVE, EDIT, LIST, FILES, XMODEM, ZMODEM and GUI CLICK. These are refused while any thread is running ("Not allowed while a thread is running"): ERASE, REDIM, CLEAR, SAVE CONTEXT, LOAD CONTEXT, RAM FILE LOAD and OPTION PROFILING. A loadable program (RUN "name.app") runs with no thread switch, as on the Colour Maximite 2. SQL and USER commands may be used in a thread.

**Things to know.**

- **FRAMEBUFFER CLOSE** is refused while another thread writes to the buffer ("Framebuffer in use by thread n").
- **JSON$** reads a document nested as deep as the stack has room for: about 27 levels in a thread of the default SIZE on a PC3, and 117 in the main program. Deeper is "JSON nested more than n deep: no stack for more".
- **CPU SLEEP** is a PAUSE while the program has threads.
- **A frame wait on a panel** holds every thread until it ends.
