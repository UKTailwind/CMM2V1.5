# Evaluator globals: a category of fault

For anyone who writes or reviews a command or a function in MMBasic's C source. It applies to the Colour Maximite 2 and the PicoMite, whose interpreters work the same way here. Written 30 December 2026, after the fourth separate discovery of the same mistake.

## In one sentence

**Evaluating an argument can run any MMBasic code, and that code uses the same C globals as the function or command that asked for the argument, so nothing kept in those globals survives it.**

## An example

`fun_format`, as it was on the Colour Maximite 2 from the start:

```c
sret = GetTempStrMemory();
if(snprintf(sret, STRINGSIZE, fmt, getnumber(argv[0])) > MAXSTRLEN) error("String too long");
CtoM(sret);
targ = T_STR;
```

`FORMAT$(255)` is right. `FORMAT$(LEN(STR$(12345)), "%g")` gave `12345` and not `5`. `getnumber` runs `STR$`, which sets `sret` to its own string. The text "5" is written to the first address, and the caller is given the second. The PicoMite had the same fault in another line: `format_float((char *)sret, fmt, getnumber(argv[0]))`.

It looks right, it passes any test whose argument is a constant or a variable, and it can stay for years.

## How the evaluator works

`getvalue()` in MMBasic.c calls a built-in function like this:

```c
ep = GetTempStrMemory();  ... the argument text is copied there ...
tmp = targ = TypeMask(tokentype(*tp));      // the type the command table declares
tokenfunction(*tp)();
if((tmp & targ) == 0) error("Internal fault ...");
t = targ;  f = fret;  i64 = iret;  s = sret;
```

The result comes back in four globals. None of them, nor `ep`, is saved before a nested call or put back after it. Operators use them as well: a string `+` sets `sret`, and plain arithmetic sets `iret` and `fret`.

A user's FUNCTION in an argument goes further. `DefinedSubFun()` runs whole statements, and saves and restores only `cmdline`, `cmdtoken`, `nextstmt` and `CurrentLinePtr`. The FUNCTION can run any command, the one that is waiting for it included.

| Global | After an argument has been evaluated |
|---|---|
| `sret`, `targ`, `fret`, `iret` | whatever the last function or operator in it left. After a user's FUNCTION `sret` can point to memory that has been **given back** |
| `ep` | the argument text of the last built-in function in it; NULL after one that takes no argument (INKEY$, RND) |
| `sarg1`, `sarg2`, `farg1`, `iarg1` ... | the last operator's operands |
| `VarIndex` (`g_VarIndex`), `FindvarEnd`, `g_StructMember...`, `g_ExprStructType` and the others that `findvar()` sets | the last variable looked up in it |
| `emptyarray` | set, if the last variable looked up in it was a whole array: `a(BOUND(b()))` |
| `DefinedSubFunMem` (what an error uses to undo a call) | 0, once a FUNCTION in it has been called |
| any `static` or file-scope buffer that a command or function works in | changed, if a FUNCTION in the argument reached the same code. So can any other state: OPTION ESCAPE or OPTION EXPLICIT turned off for a moment, the read page, an I2C address, the return stack |

## What counts as evaluating an argument

More than `evaluate()`. All of these run MMBasic code:

- `getnumber`, `getinteger`, `getint`, `getstring`, `getCstring`, `getFstring`, `doexpr`, `getvalue`
- **`findvar()`**, because an array's index is an expression: `a(LEN(b$ + c$))`
  `findvar()` is itself caught by this: it sets its globals, then evaluates the index. And it evaluates the index before it knows whether the name is a variable
- every helper that calls one of those: pin arguments, colours, array arguments, file names and numbers, the parsers for lists of coordinates

`getargs`, `getcsargs`, `makeargs`, `checkstring`, `skipspace` and `skipvar` only look at text. After `getargs(&ep, ...)` the arguments are in a local buffer, and `ep` is no longer needed.

## The forms it takes

**A. The result is set before the argument.** `sret`, `targ`, `iret` or `fret` is assigned, an argument is evaluated, and the old assignment is relied on. The example above. For `sret` the answer is the argument's own string or, after a user's FUNCTION, memory that has been given back: the text is written there and is lost when the next string is made. For `targ` it is a wrong type, "Expected a number" or "Internal fault".

**B. A way out that sets no result.** After an argument, an early `return`, a timeout, an end of file, a missing file or an `else` that nobody expected leaves `targ`, or the value, as the argument left it. `INPUT$` at the end of a file did this. Both must be set on every way out: the type *and* the value that goes with it.

**C. An input global is read after an argument.** `ep`, or `VarIndex` and its companions, is used again after something has been evaluated:

```c
ptr = findvar(argv[0], V_FIND);
n = getint(argv[2], 0, 10);
if(VREC(VarIndex)->type & T_STR) ...        // the last variable in argv[2], if it has one
```

**D. A shared buffer is in use across an evaluation.** A `static` local, a file-scope scratch array or a parser's state is filled from one argument, and the next argument is a FUNCTION that runs the same command or function.

**E. A pointer is held across an evaluation.** `getstring()` can return the address of a variable's own text, and `findvar()` returns the address of its value. If a FUNCTION in a later argument assigns to that variable, or does ERASE, REDIM or CLOSE, the pointer has other contents or points to memory that was given back.

**F. The order of a C call's arguments is relied on.** `f(sret, getnumber(argv[0]))` and `x = iret + getinteger(p)` are A in disguise. C does not say which is worked out first, so it can be right with one compiler and wrong with the next.

**G. An argument is evaluated twice.** `if(getint(p, 0, 9) > 3) x = getint(p, 0, 9);` runs a FUNCTION in it twice, with whatever it does. It is easy to miss when a first call only looks at the type: `INSTR(` did that, so `INSTR(INPUT$(10, #1), "x")` read 20 characters.

**H. The address of a result global is given to the evaluator.** `evaluate(p, &f, &i, &s, &targ, false)`: it reads the wanted type from there again after the argument has changed it. Use a local.

**An error counts as well.** With ON ERROR SKIP the program goes on after an argument that failed. Whatever the command had set by then stays set.

## How to write it

1. Take the arguments first, all of them, into locals.
2. Copy to locals whatever `findvar()` left in globals, straight after the call.
3. Then set `sret`, and write the result.
4. Set `targ` last, next to the value, on every way out.
5. Do not use a `static` buffer across an evaluation. Copy a string that must outlive the next argument.

```c
MMFLOAT v = getnumber(argv[0]);
sret = GetTempStrMemory();
if(snprintf(sret, STRINGSIZE, fmt, v) > MAXSTRLEN) error("String too long");
CtoM(sret);
targ = T_STR;
```

## How to test it

A constant or a variable as the argument proves nothing. For each argument try:

- a string function inside a number: `LEN(STR$(12345))`, `VAL("4" + "2")`
- joined strings for a string: `"A:/no" + "pe.txt"`
- a function of the other number type: `MAX(0, 1)`, `ASC("A")`
- an array element whose index is one of these: `a(LEN("a" + "b"))`
- a FUNCTION that calls the function or command under test
- a FUNCTION that makes a string of its own, with several strings joined to the result: `DAY$(f$()) + "a" + "b" + "c"`
- an argument that fails, under ON ERROR SKIP, after another argument that called a FUNCTION
- each of them **again on the ways out**: at the end of a file, with the thing missing, on a timeout

**Run each case at the prompt as well as in a program.** The compiler (Stream.c) can hide the fault. For the functions on its own list (LEN, ASC, CHR$, MID$, INSTR, STR$, VAL and others) and for many commands, a compiled statement works the arguments out first and hands over finished values (RBFnSpliceRun and RBSpliceCmd), so nothing is evaluated inside the handler. Such a case can pass in a program and still fail at the prompt, or in a statement that is not compiled. FORMAT$ is not on the list. OPTION COMPILE is OFF unless it was turned on, so "in a program" means with it ON and then with it OFF. This is from reading the source of both firmwares; one fault is the other way round: it is in the PicoMite's compiled code only (F30 below), so OPTION COMPILE ON needs a run of its own.

The conformance suite has cases for the ones corrected so far: `core/args.bas` and `cap/drawargs.bas` are made for them, and there are some in `core/convert.bas`, `core/file.bas`, `core/fsops.bas` and `native/sql.bas`.

## Why it was missed three times

| Date | What was found | What the sweep then looked for |
|---|---|---|
| 24 November 2026 | `SQL(`: `targ` set before the arguments (CMM2 65b35f7) | "every fun_* ... with the same order": `targ` set first |
| 20 December 2026 | `INPUT$` from the console, `PULSIN`'s timeout and `SPRITE(B` and `SPRITE(ST`: `targ` not set after the arguments (CMM2 23967b2, PicoMite 9e1e5b7) | "a way out without its type": `targ` again |
| 29 December 2026 | `FORMAT$`: `sret` set before the argument. Then `MM.INFO(MODIFIED`, and on the Colour Maximite 2 only `INPUT$` at the end of a file and `MM.INFO(EXISTS DIR` | `sret` and `targ`, in the `fun_*` functions only |

Each sweep looked for the fault just found and not for the category. The one of 20 December moved `targ` in `fun_inputstr` and left `sret = GetTempStrMemory();` three lines above it, before the same arguments. None of the three looked at commands, at `ep` or `VarIndex`, at shared buffers, at pointers held, or at helpers that evaluate.

A sweep also has to be able to show that it would have found the known cases. A search or a script used for one should be run first on the source as it was before each correction above, and it should report every one of them.

## The sweep of 30 December 2026

Two sweeps by reading, one of each firmware, each first tried on the old source with the known faults in it. Then the cases that are safe to run were run on a Generation 3 Colour Maximite 2 and on a PC3. 

**Corrected on the Colour Maximite 2** the same day, for 8.00.00RC8: 27 of the 69. They are the ones in the table below (1 to 18, 20 and the structure's index), five that need a FUNCTION which uses the same command, or an error that is skipped, but do more harm: POLYGON with a fill (25), PIXEL FILL (26, which restarted the board), LOAD JPG (28), CONTROLLER ... OPEN (37) and the SQL commands (39), and two that the PicoMite's session had corrected there and asked for here: LONGSTRING APPEND (29) and the BYVAL element (part of 30). The other 42, and the rest of 30, were corrected on 30 and 31 December, also for 8.00.00RC8 (4f2fb43, f429d9e): MMBasic.c's getcsvalues and getcsvaluesbut work out a command's arguments once, before it starts, when one of them calls a FUNCTION. The PicoMite's are corrected in its own repository.

**Four older faults of the same kind** were found afterwards, when the PicoMite's corrections were made and read, and are corrected on both as well. Neither sweep had listed them:

- `LONGSTRING REPLACE`, `TRIM` and `MID` took the array's length, or a pointer to the text, before the last argument was worked out. A FUNCTION there that shortens the array left a position past its end, and memory was moved or written there.
- An array element as an SQL value, `v(f())`: the variable was looked up once to see what it is and once for its value, so f ran twice and another element was stored.
- One member of a structure, `s(3).x`, was accepted where a SUB takes an array. The SUB then wrote past the member.
- `POLYGON n, x()` and `POLYGON n, x(), y(),` read an argument that was not there.

| | Colour Maximite 2 | PicoMite |
|---|---|---|
| Found by its own sweep | 68 | 55 |
| Added by comparing the two and by running them | 1 | 5 |
| Seen on a board | 24 | 35 |

**Neither sweep found everything.** The one of the Colour Maximite 2 missed the structure's index, which the other had found. The one of the PicoMite missed five that the other had found: the lost return, `ON n GOSUB`, `LONGSTRING LOAD`, the BYVAL element and the caption. So: compare the two firmwares, and run the cases.

Those that an ordinary program can meet. "seen" means that it went wrong on the board; "source" that it was only read; "right" that it was tried and is right.

| Statement | What happens | CMM2 | PicoMite |
|---|---|---|---|
| `ON ERROR SKIP : a f(1), "x" + 1` in a SUB | the SUB returns twice and all the program's variables are cleared | 1 seen | seen |
| `CALL("F" + CHR$(49), 5)` | the FUNCTION gets no argument | 2 seen | right |
| `READ a(BOUND(b()))` | reads into the rest of the array, and past its end | 3 seen | F4 seen |
| `Show s(0).v(i)`, `s(0).v(K) = 6` with a CONST K | a wrong number; "Cannot change a constant" | seen | F3 seen |
| `RGB(RED, 10 + 5)` in a 12-bit mode | the colour is lost | 4 seen | no such form |
| `BIN2STR$`, `DATETIME$`, `DAY$`, `JSON$` of a true or false item, `MM.INFO(PIN` with a FUNCTION | an empty or a wrong string | 5 to 9 seen | F6, F11, F12, F49, F17 seen |
| `INPUT$(f(5), #1)` | an empty string | right (corrected before) | F43 seen |
| `ABS(a(LEN("ab")))` with 1e30 in it | "Number too large" | 10 seen | F9 seen |
| `EVAL("a(LEN(...))")` the same | "Number too large" | 11 seen | right |
| `INSTR(INPUT$(10, #1), "x")` | the first argument is worked out twice | 12 seen | F7 seen |
| `LONGSTRING LOAD a%(), 10, LGETSTR$(a%(), 1, 10)` | a%() is empty | 13 seen | seen |
| `CTRLVAL(#1) = CTRLVAL(#1) + "!"`, a caption | the old text is gone | 14 source | source |
| `I2C WRITE &H50, 0, 2, r, ReadSensor()` | sent to the sensor's address | 15 source | F40 source |
| `MATH(C_MOD z%())`, `MATH(C_PHASE z%())` | the argument is worked out twice | 16 seen | F10 seen |
| `ON 1 GOSUB 1*n`, n a LOCAL | "Line number", or "not declared" | 17 seen | seen |
| `DISTANCE(p% + 1)` with no echo | "Internal fault" | 18 seen | F42 seen |
| `DIR$(f$(), DIR)`, f$ using DIR$ | the flag is lost | 20 seen | F44 seen |
| `ON ERROR SKIP : PRINT MM.INFO(PIN 1) + CHR$(-1)` | the board stops with a fault and restarts | does not have it | F15 seen |
| `MM.INFO(VALID CPUSPEED f% * 1000)` | gives the speed, not 1 | does not have it | F19 seen |
| `RTC GETREG r%, v` | a wrong number in v | does not have it | F39 seen |
| a recursive FUNCTION with OPTION COMPILE ON | a wrong answer: 1, not 3 | right | F30 seen |

The rest need a FUNCTION in the argument that changes what the statement is working on, or an error that is skipped.

### How the lost return was corrected

A SUB or FUNCTION call keeps a block of memory while its arguments are read. `DefinedSubFunMem` points to it, so that `error()` can undo the call. A FUNCTION in an argument has a block of its own, and when it was done the pointer was set to 0 and not back to the outer call's. Now each block holds a link to the one it is an argument of (`OUTERCALL` in MMBasic.c):

- When a call's arguments are done the pointer goes back to the outer call's block (`CallArgsDone`).
- `error()` follows the links and undoes every call in the chain, each with its own local level.
- A FUNCTION's body starts with no chain, because an error that is skipped inside the body must not undo the call outside it. BASIC run from C in the middle of a statement does the same (`ExecuteApart`).
- An error that is skipped puts the return stack back to where it was when the statement started. The levels are in `ErrLevels`, which each `ExecuteProgram` saves and puts back.
- There is one landing (`setjmp(ErrNext)`) for each `ExecuteProgram`, armed as it starts and good for as long as it runs. There used to be one for each statement, armed only while ON ERROR SKIP or IGNORE was on. A FUNCTION that gave ON ERROR itself then left its caller with a landing in a frame that was gone, and the next error in that statement restarted the board.
- When a statement is over, those levels are taken again. The checks after it (Ctrl-C, the network, interrupts) can raise an error too, and that must not undo a SUB call or a return which has already been made.

### What the corrections taught

- **Try each correction with OPTION COMPILE OFF and ON.** The one landing was right in text form and ran a statement twice in compiled form, because `nextstmt` was not set there after a FUNCTION call. `core/errfun.bas` in the conformance suite runs these cases, and it has to be run both ways.
- **A static check and a recursion test belong to every change here.** The first version kept the outer call in `ExecuteProgram`'s own variables. It was right, but 24 bytes more for each level made some FUNCTIONs stop one level earlier with "Stack overflow". There is room for only about 10 to 17 levels.
- **Look at what is compiled.** MM_Misc.c has a second copy of the LONGSTRING commands inside an `#ifdef` that is never defined. The first correction of LONGSTRING LOAD went into that copy, and only running the case showed it.
- **A correction that changes the order of the work changes what a program sees.** The SQL correction worked out every value before the first statement ran. In `SQL EXEC "INSERT INTO a ...; INSERT INTO b(parent) VALUES(?)", SQL(ID)` the second statement then stored the key from before the SQL EXEC, with no error. The values are now worked out for each statement, after the ones before it have run, and with no statement prepared meanwhile. `native/sql.bas` has the case.
- **A form that the compiler refuses is slower, so refuse no more than is needed.** ELSEIF chains with a FUNCTION call are left to the text path, but the first version also refused those with TIMER, RND, INKEY$ or KEYDOWN(, which give no ON ERROR. 20,000 passes of such a chain took 235 ms and not 50.
- **Look for the same thing in the neighbours.** `nextstmt` was put right after a compiled FUNCTION call, but LOCAL and STATIC read a LENGTH from their text, and a FUNCTION there comes back another way. An error later in that LOCAL ran it a second time.
- **Look up a variable once.** `findvar` runs the FUNCTIONs in an index, so "is it a structure?" and "what is its value?" have to be one call. When its pointer is handed on, `emptyarray` belongs to the answer: without that test `s().x`, a whole array of members, was stored as its first element with no error.
- **Have the corrections read by someone who did not write them.** (Those three were found by a reader too, in the PicoMite's copy of the same corrections.) The return stack put back after a skipped error was itself a new fault: a web request that nobody answered raises its error after a statement, and the SUB call just made was undone. All the tests and the whole suite passed with it. A reader found it, and a program with unanswered requests then showed it.

One of them is a question for the language and not only for the source: a FUNCTION that changes a variable which its own statement is using. `a$ + f$()` gives the new a$ if f$ changes it, and with ERASE or REDIM in the FUNCTION the statement writes to memory that was given back (numbers 34 and 35, and E1).
