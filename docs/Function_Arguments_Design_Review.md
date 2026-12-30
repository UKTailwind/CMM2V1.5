# FUNCTIONs in arguments: design review

30 December 2026, for 8.00.00RC8. The review was made on build rc8_sweep31, before anything was changed. **Peter then decided:** all three are corrected in RC8, fault 3 by a simpler rule than the one proposed below, and with them four older faults that the review of the first changes found. What was made is at the end, under As made.

## In short

There are three separate faults. They can be corrected separately.

| | Fault | Example | Scope | Advice |
|---|---|---|---|---|
| **1** | A FUNCTION in an argument is called more than once | `READ a(NextOne())` calls it twice and fills the wrong element | 15 places in the source | Correct all of them |
| **2** | A string is changed by a FUNCTION in its own statement | `s$ + Change$()` uses the new s$, though `n + Change()` uses the old n | String joins, comparisons and about 8 string functions | After RC8, on both machines together |
| **3** | A FUNCTION uses ERASE or REDIM on an array that its statement is using | `a(1) = Grow()` stores into memory that was given back | About 40 places, one common cure | After RC8, on both machines together |

Every built-in function that was tried is right in fault 1. Only statements are at fault.

## How the scope was found

Three ways, so that each checks the others:

1. **The sweep of 30 December** (Evaluator_Globals_Faults.md, form G), read by eye.
2. **A scan of all 137 C files** for the same argument given twice to anything that evaluates it. It left 62 candidates, which were read. It found nothing that the sweep had missed.
3. **A count on a Generation 3.** About 290 forms of statements and functions were run in 1,399 variations, each with one argument replaced by a FUNCTION that counts its calls, or by an array element whose index does. The same statements were then run compiled (OPTION COMPILE ON), in loops: the compiler adds no cases of its own.

The count found one that the list for the Colour Maximite 2 did not have: a FUNCTION in PAUSE. The sweep of the PicoMite had it.

**Not counted on a board, only read:** MODE, I2C, SPI, ONEWIRE, SETPIN, BITSTREAM, STAR, ASTRO, WEB, STEPPER, and the rest of the commands that need hardware, a satellite position or a network.

## Fault 1: called more than once

### Why it happens

A command often has to know what an argument *is* before it can use it: a number or a string, one element or a whole array, there already or not. `findvar()` answers that, but it works out the index on the way. The command then evaluates the argument again for its value.

### The places

"Counted" was seen on the board. "Read" is from the source.

| | Statement | Calls | | Where | Correction |
|---|---|---|---|---|---|
| 1 | PIXEL, LINE, BOX, RBOX, CIRCLE, TRIANGLE, POLYGON with an array element: the first argument, and with whole arrays the sizes and colours too | 2 | Counted | `getargaddress`, Draw.c | It needs only to know whether the text is a whole array, `name()`. Read the text first, and look the variable up only if it is. One function corrects all seven |
| 2 | POLYGON, several at once: the two colours | 1 for each polygon, and 1 more for an element | Counted | `polygon`, Draw.c | Work out the colour once, before the loop |
| 3 | READ into an element | 2 | Counted | `cmd_read`, Commands.c | Keep the address, type and size from the first pass |
| 4 | DIM and LOCAL: the sizes of an array | 2 | Counted | `cmd_dim`, Commands.c | See below |
| 5 | STATIC: the sizes of an array | 3, then 2 on every later call | Counted | `cmd_dim`, `StaticLink`, and the compiler's `RBStatic` | See below |
| 6 | MID$(a$(i), ...) = | 2 | Counted | `cmd_mid` | Use the address that `findvar` gave |
| 7 | BYTE(a$(i), n) = | 2 | Counted | `cmd_bitbyteflag` | As 6 |
| 8 | TIME$ = | 2 | Counted | `cmd_time` | Use the value from the first evaluation |
| 9 | PAUSE and CPU SLEEP, when an interrupt cuts them short | 1 more for each interrupt | Counted (PAUSE) | `cmd_pause`, `cmd_cpu` | The end time is already kept: do not evaluate again when going on |
| 10 | MODE n, depth | up to 6 | Read | `cmd_mode` | One local variable |
| 11 | I2C, SPI and ONEWIRE WRITE with one data item, an element | 2 | Read | `GetCommsTxData` | The text test of 1 |
| 12 | SETPIN pin, CIN, option: the pin | 2 | Read | `cmd_setpin` | One local variable |
| 13 | BITSTREAM with two pins: the second pin | 2 | Read | `Bitstream` | One local variable |
| 14 | STAR and ASTRO with a name from a string array | 2 | Read | Astro.c | Look up the name's type without its index |
| 15 | WEB TCP CLIENT STREAM with a request from a string array, and STEPPER GCODE with a command that is not a plain word | 2 | Read | MMTCPclient.c, stepper.c | Use the first result |

**Left as they are:** THREAD LOCK, THREAD WAIT and GUI CLICK also run again after an interrupt, and so do their arguments. Each would need its values kept for each thread. A FUNCTION with an effect of its own is unlikely there.

### DIM, LOCAL and STATIC

This is the only part that needs design; the rest are a few lines each.

Now, `cmd_dim` calls `findvar` once to ask whether the variable is there and again to make it, and STATIC once more to make the local name. Each works out the sizes.

So work out each size once, and give `findvar` and `StaticLink` the name with the sizes as numbers. REDIM already does this (`parse_and_strip`), and its count is right.

STATIC works out its sizes each time the statement runs, as now, but once and not two or three times. **A size that is larger than the first call's stays an error** ("Index out of bounds"): a STATIC array cannot grow, and the program has asked for elements that are not there. A smaller size is accepted, as now, and the array keeps its first size. (The first version of this review called the error a fault. It is not: Peter, 30 December.)

### What a program could notice

- A FUNCTION with an effect of its own is called the right number of times. A program that had allowed for the second call, for instance by counting in twos, would change. None is known.
- An array element in a drawing command, READ and MID$ = is looked up once and not twice, so these are slightly faster.
- Error messages stay the same, except that a wrong argument may be found by the second step where the first found it before. The suite's error tests will show any that differ.

### Risk

- **Size:** about 150 to 200 lines, in 10 files. No change to the options, the tokens or the memory layout, and none to the expression evaluator itself.
- **DIM, LOCAL and STATIC** are the ones to be careful with: structures, strings with a LENGTH, AS types, initial values, and the compiled STATIC. The suite covers each.
- **The drawing commands** depend on telling `name()` from `name(i)` by its text. Members of structures, `s(i).v()` and `s().x`, need a case each.

## Fault 2: a string changed by a FUNCTION in its own statement

An expression keeps a number's value, but for a string it keeps only the address of the variable's text. If a FUNCTION further on changes the variable, the string has already changed when it is used.

Counted on the Generation 3, the same compiled and not:

| Statement | Gives | A number in its place |
|---|---|---|
| `s$ + Change$()` | the new s$ | the old value |
| `s$ + "," + Change$()` | the **old** s$ | the old value |
| `s$ = Change$()`, a comparison | the new s$ | the old value |
| `INC s$, Change$()` | the new s$ | the old value |
| `LEFT$(s$, Three())` | the new s$ | the old value, `MAX(n, Change())` |
| `Show s$, Change$()`, a SUB with BYVAL | the old s$ | the old value |
| `Show s$, Change$()`, a SUB without BYVAL | the new s$ | the new value: right, as it is the variable itself that is passed |

The first two lines disagree with each other, and strings disagree with numbers. So it is a fault, and not only a choice of the language.

**Other BASICs,** the same program run on each (30 December). The FUNCTION for the string sets t$ to "5.00" and returns "$5.00"; the one for the number sets n to 1 and returns 1:

| | `t$ + Money$(5)`, t$ = "Total: " | `n + Tax(5)`, n = 100 |
|---|---|---|
| BBC BASIC (the Master's, 1984) | Total: $5 | 101 |
| Visual Basic .NET | Total: $5.00 | 101 |
| VBScript | 5.00$5.00 | 2 |
| MMBasic | 5.00$5.00 | 101 |

BBC BASIC and Visual Basic keep the old value of both, and VBScript takes the new value of both. Only MMBasic treats a string and a number differently.

**Correction:** copy the left string when a FUNCTION call follows it in the same expression, and leave everything else as it is. The compiler knows this when it compiles. The text path has to look ahead for a FUNCTION's name, and only in a program that has any. A join takes 5 to 9 microseconds now, and 29 with a FUNCTION in it, so the copy itself costs little; the look ahead has to be measured.

**A second way, without looking ahead** (read from the code, not tried): `doexpr` keeps a list of the string operands it is holding, and a FUNCTION call copies them, if they are variables' own, before its first statement runs. An expression without a FUNCTION then copies nothing and has only the list to keep. The list takes a few bytes of `doexpr`'s stack frame, which is what limits how deep a FUNCTION can call itself, so that has to be measured. The string functions' arguments (LEFT$ and the others) need the same list. The compiler knows its string operands and can do it when it compiles the call.

**When:** this review proposed to leave it until after RC8, as it changes what a program sees and is in the most used code in the firmware. Peter decided to have it in RC8. The Colour Maximite 2 and the PicoMite should change together, so that a program gives the same on both.

## Fault 3: ERASE or REDIM of an array that the statement is using

`a(1) = Grow()`, where Grow uses ERASE a and then DIM a(500): the address of a(1) was found before the call. The value goes into memory that was given back, and a(1) is 0 (counted). If something else has that memory by then, it is overwritten.

It is rare, but it is the only one of the three that can damage memory. About 40 places hold an address in this way, so they should not be corrected one by one.

This review first proposed to keep the old memory until the calling statement had finished. The rule that Peter agreed to is simpler and needs no such design: ERASE and REDIM are errors where something may still be using the variable. See As made. No program in the two repositories or the suite (788 files) uses either inside a FUNCTION.

## The PicoMite

Its source has the same faults (read only: its own sweep, and its working copy of today). Its session has corrected INSTR and MATH(C_MOD and C_PHASE. READ, MID$ =, BYTE =, TIME$ =, DIM and STATIC, the drawing commands and PAUSE are as here. It has five more of its own:

- KILL and COPY: the file's name
- LIBRARY LOAD: the names
- MM.INFO(PINNO ...)
- PLAY SOUND with both ears: the type and the volume
- WEB TCP CLIENT REQUEST: the request

The first four were counted or read here and are right on the Colour Maximite 2.

## The tests

- **A new module in the conformance suite,** `core/once.bas`: the count above, for every statement that needs no hardware. It runs on both machines, with OPTION COMPILE OFF and ON, and fails if any argument is worked out more than once. That is what will find the next one.
- **STATIC:** a size that grows (an error), shrinks and stays, with numbers, strings with a LENGTH and structures.
- **Before a release:** the whole suite, compiled and not, on a Generation 1, 2 and 3. The 30-minute memory test need not be repeated, as nothing here touches the memory's timing.
- The changes read by someone who did not write them, before the retest.

## What was decided (Peter, 30 December)

1. **Fault 1** is corrected in RC8.
2. **Fault 3** is corrected in RC8, by the rule under As made.
3. **Fault 2** was to be looked at again before the release. Peter then decided to have it in RC8 as well, with the four older faults below.
4. **The PicoMite's session** gets the list, the rule and the new suite modules.

## As made

**Fault 1:** all 15 places, as the table above has them. DimNumbers (Commands.c) writes a declaration's sizes and LENGTH as numbers before `findvar` sees it, only when they are not numbers already. The LENGTH was found to be worked out twice too, for a STATIC. READ keeps each variable's address, type and size from its first pass. PAUSE and CPU SLEEP do not look at their argument again when an interrupt has cut them short.

MID$( = checks its position again after its value has been worked out: a FUNCTION in the value that made the string shorter had the rest of it moved by a negative length.

**Fault 3:** ERASE and REDIM are refused where something still has the variable's address (Peter: "I agree with the rule"):

- while a FUNCTION runs, in it or in a SUB that it calls: "Invalid in a function";
- for a variable, or an element of an array, that a SUB still running was given as an argument: "A is in use by a subroutine". A SUB's array parameter read another array's values after an ERASE of its own.

In any other SUB or a GOSUB they work as before. An interrupt's SUB is refused only when it comes while a FUNCTION is running, or for an array that the SUB it interrupted was given: whether that happens depends on when it comes. CLEAR was refused in both already.

At the prompt, and in MM.END, they always work: the calls that a stopped program left are over. If the SUB that it stopped in was given the array, CONTINUE is no longer possible after the ERASE.

**The tests:** `core/once.bas` (59 checks) and `cap/oncedraw.bas` (19) in the conformance suite. The count above was run again: 1,399 variations, and no argument was worked out twice. 140 of them were not valid as they were written, with or without a FUNCTION, and gave an error.

**The review** by someone who had not written the changes found that ERASE was refused at the prompt after a program had stopped in a FUNCTION, and in MM.END, and that MID$(a$ + b$, 1, 1) = changed a$ where it had done nothing. All three are corrected. It also found four older faults, which Peter then decided to have corrected too:

- **READ of a DATA text longer than the string's LENGTH** wrote past the string before it said "String too long". The elements after it were overwritten, and with 70 characters into a string of 3 the computer restarted. The text is now made in a buffer (ReadString, Commands.c), and nothing is changed if it is too long.
- **SAVE CONTEXT CLEAR and LOAD CONTEXT inside a FUNCTION** deleted variables as ERASE does, and were not refused. They now follow fault 3's rule, before anything is saved or deleted. SAVE CONTEXT alone deletes nothing, and is allowed.
- **ERASE or REDIM of a variable or an array that a running FOR counts in:** NEXT went on adding to the old memory. The loop now ends (VarLoopsEnd, MMBasic.c), and its NEXT gives "Cannot find a matching FOR". It stays on the list of loops, with no variable, so that EXIT FOR leaves that loop and not the one around it. It is not an error at the ERASE, because a loop that a program left with GOTO is still on the list.
- **READ with OPTION ESCAPE** read `"\&41"` as D and not A.

**Fault 2:** by looking ahead, the first of the two ways above. `doexpr` asks, when its left operand is a string, whether the text of the right one can run a FUNCTION: a name with a bracket after it that is a FUNCTION's, CALL( or EVAL(. If so it keeps a copy of the left one, and if not it does as before. The list that the second way needed would have had to be put right after every error that ON ERROR SKIP passes over, and in every thread; the look ahead keeps nothing.

- **CallsFunction** (MMBasic.c) does the looking. It stops where the right operand ends: at a comma, a closing bracket, or an operator that is applied after this one. **StringKept** is a quick look in ITCM that settles the usual case, an operand without a bracket.
- **The functions and commands** that hold one string while they work out their next arguments use the same two: LEFT$, RIGHT$, MID$, FIELD$, INSTR, LINSTR, LONGSTRING REPLACE, STRUCT(OFFSET, TYPE and FIND), MM.INFO(TEXT WIDTH and TEXT FIT), GUI BITMAP, WEB TCP CLIENT REQUEST and STREAM, WEB UDP SEND, MATH(CRC8, CRC12, CRC16, CRC32 and BASE64), MATH AES128, INC and CASE's ranges. MID$, LINSTR and LONGSTRING REPLACE now work out their arguments from left to right; they did a number after the string first.
- **The compiler** needed no change. It leaves a FUNCTION that gives a string, and any FUNCTION inside a built-in function's argument, to the interpreter, so nothing compiled holds a string while a FUNCTION runs.
- **The speed,** on a Generation 3 at 480MHz, in microseconds for the whole statement before and after: v$ = u$ + w$ 4.30 and 4.58, four joins 10.17 and 10.90, x = (u$ = w$) 3.90 and 4.09, LEFT$ 6.88 and 7.05, u$ + f$() 24.48 and 25.77. Numbers are as they were.
- **The stack** that an expression takes is the same, so a FUNCTION can call itself as deeply as before.

**The review of this part,** by someone who had not written it, found a string that was still not kept: a FUNCTION's own name, as in `F$ = F$ + G$(F$)`. Its value is in a temporary string, and those were taken to be no variable's. It also found the CRCs, which joined the old length with the new text, and EXIT FOR after an ERASE of the loop's counter, which left the loop outside. All three are corrected. INC n, F() was right, but only because the C compiler chose to read n first, which C leaves open; it is now written so.

It also saw three older faults with no FUNCTION in them, which Peter decided to have corrected as well: ARRAY SET and ARRAY ADD of an element of the array being written, SAVE CONTEXT CLEAR deleting the variables when there was no card to save them on, and the CRCs of an empty string. The second has only been read, not run, as the card would have to be taken out.

**Left as it is:** a USER module is given a string where the variable has it, so a module that holds one while it evaluates another argument must copy it. cmm2user.h says so.

**The count for this fault:** about 110 statements and functions with a string in them were run on a Generation 3 in 632 variations, and again after the review with AES128 and BASE64 added. In each, one string was a variable and one argument after it a FUNCTION, which changed that variable or did not, and the two results were compared. That is what found LINSTR and LONGSTRING REPLACE.

**The tests:** `core/heldstr.bas` in the conformance suite, and additions to `cap/context.bas`.
