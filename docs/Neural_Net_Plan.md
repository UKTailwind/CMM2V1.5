# Neural networks as a facility for MMBasic on the Colour Maximite 2

*12 December 2026. A plan for giving BASIC programs neural networks as a facility rather than one application:
array commands in MATH for networks written in BASIC, and an engine that runs networks trained on a PC. The facts
below were checked on 12 Dec against branch `threads` at 5d1c5ce (the Release build of 11 Dec, 18:30), the
PicoMite's `core/MATHS.c`, and the TinyMaix, TensorFlow Lite Micro and CMSIS-NN pages on GitHub. Nothing is built
yet. Every name and syntax here is provisional until Peter decides (Decisions, at the end).*

Peter, 12 Dec 2026:

> Is there a lightweight ai/neural network application that we could expose as an app on the cmm2? G2 only if required.

> what about neural nets as a facility rather than a specific application

> Yes, write the plan

## Summary

- **Three layers, each useful alone, built in this order:**
  1. **MATH as it is.** A fully connected network already runs in BASIC with MATH V_MULT, C_ADD, CLAMP and MATH(MAX.
     No firmware change: an example program and a manual section.
  2. **A few MATH additions:** SIGMOID, TANH and SOFTMAX over a whole array, V_OUTER for training, CONV2D and POOL.
     Built and tested on 12 Dec (Progress, at the end): 1,824 bytes of flash for all six with their HELP lines. They
     go into the PicoMite's `MATHS.c` too, which the CMM2's is kept the same as.
  3. **An engine for trained models:** TinyMaix (Apache-2.0, plain C), first as a USER module, `nn.mod`, which needs
     no firmware change; then, once it has proved itself, behind an `NN` command with its own module slot, as SQL
     has SQLite.
- **No layer needs a G2.** Typical microcontroller models take 2 KB to 500 KB, well inside a G1's heap of about
  4.5 MB. A G2's heap (about 16 MB) matters only for a model over about 3 MB.
- **Flash is the limit on what goes into the firmware.** Bank 1 has 6,696 bytes free and bank 2's firmware sectors
  9,544. The engine stays on the SD card for that reason.
- **No function token is needed.** 0xFE is the last one free; the plan leaves it alone. Results come back in arrays
  and variables, and MATH(MAX a(), i%) already gives the winning output.

## What there is

### The flash

Measured from `build/Release/CMM2V1.5.elf` (11 Dec, 18:30, `threads` 5d1c5ce) with the SDK's `objdump -h`:

| Area | Used | Free |
|---|---|---|
| Bank 1, 0x08000000-0x080FFFFF: code, the ITCM's code, constants, .data's initial values | 1,041,880 bytes | 6,696 bytes |
| Bank 2 sectors 0-1, `.bank2` (the loader, USER, SQL's BASIC side, OPL, the editor, the file manager and more) | 252,600 of 262,144 | 9,544 bytes |
| Bank 2 sectors 3-6, `.net` and `.radio` | 521,712 of 524,288 | 2,576 bytes |
| Sector 2 after the options, `.xip` | 108,160 of 126,976 | 18,816 bytes, but it is mmbrun's (the C compiler's runtime, built apart) |

For scale, from the same build: `MATHS.c` is 48,901 bytes of code, `SQL.c` (SQL's BASIC side) 7,131, `User.c` (the
USER command) 2,151. `MATHS.c`'s code is in bank 1; `SQL.c` and `User.c` are in `.bank2`.

### MATH: what a network needs, and what is missing

A layer of a fully connected network is a matrix times a vector, plus a bias, through an activation function. MATH
has the first three already:

| Need | Today | Notes |
|---|---|---|
| Weights times inputs | MATH V_MULT w(), x(), y() | w() is dimensioned (inputs, outputs): its first dimension must match x(), its second y() (`MATHS.c:1879`). Refuses y() the same as x() or w(). |
| Plus the bias | MATH C_ADD y(), b(), y() | In place is allowed. |
| ReLU | MATH CLAMP y(), 0, 1E18, y() | In place is allowed. Up to 8.00.00RC2 the high limit must be under about 9.2E18 even for floating point arrays: CLAMP turned both limits into integers whatever the arrays were, so 1E300 was "Number too large" (found and fixed on `nn-math` 12 Dec; the same change sent to the PicoMite session). 1E18 works on both. |
| The winner | MATH(MAX y(), i%) | The largest output, and its index in i%. |
| Training (backpropagation) | M_MULT, M_TRANSPOSE, C_MUL, C_SUB, SCALE | Enough, but clumsy for one step, below. |
| Sigmoid, tanh, exp over an array | None | MATH(TANH x) is for one number. |
| Softmax | None | |
| The weight change in training (the outer product of two vectors) | None that fits | M_MULT takes 2D arrays only, and a vector cannot be reshaped into one without a copy. |
| Convolution, pooling | None | |
| Weights from a file into an array | No direct way | A text file and INPUT #, or LINPUT( into a LONGSTRING and MEMORY COPY to PEEK(VARADDR a()). |

Weights are 8-byte doubles (MMFLOAT is double), so a G1's heap holds about half a million, a G2's about two
million. Speed is the C loops' speed, as for any MATH command: a 784-64-10 network is about 51,000
multiply-adds a run, and its whole forward pass (two V_MULTs, two C_ADDs, CLAMP and SOFTMAX) took 6.9 ms on the G3
(12 Dec, step 1).

The CMM2's `MATHS.c` is the PicoMite's (`core/MATHS.c`), ported whole on 15 Oct by `tools/port_maths.py`
(`docs/MATH_Update_Plan.md`) so that later changes can go across. On 12 Dec the CMM2's had 4,640 lines and the
PicoMite's 4,680.

### The engines

From the projects' own pages (12 Dec):

| | TinyMaix (sipeed) | TensorFlow Lite Micro with CMSIS-NN |
|---|---|---|
| Licence | Apache-2.0 | Apache-2.0, both |
| Language | C | C++ (TFLM); C (CMSIS-NN) |
| Size | Its README: under 400 lines in the core, under 3 KB of code | Not stated; to measure |
| Layers | Conv2D, depthwise Conv2D, fully connected, ReLU, ReLU6, softmax, global average pool, reshape; ADD (experimental); max and average pool. Up to MobileNet v1 | Most of TensorFlow Lite's operators |
| Numbers | INT8 (TensorFlow Lite's quantisation), FP32, FP16 | INT8, INT16 |
| On the M7 | `TM_ARCH_ARM_SIMD`, for cores with the DSP instructions (M4, M7), INT8 only | CMSIS-NN's DSP-extension kernels |
| The model | Its own `.tmdl`, converted from a `.tflite`; loaded from a buffer (`tm_load(mdl, bin, buf, cb, in)`) | A `.tflite` file as it is |
| Working memory | One buffer, malloc'd or given; a fully static set-up is possible | One "tensor arena", given |
| On the PC | Python with TensorFlow 2.14 or earlier (so Python 3.11 at most): `h5_to_tflite`, then `tflite2tmdl` | TensorFlow's own converter |

TinyMaix's benchmark page gives figures for an STM32H750, the same M7 at the same 480 MHz:

| Its example | Input | Model | Working memory | Time on the H750 |
|---|---|---|---|---|
| mnist (handwritten digits) | 28 x 28, grey | 2.4 KB | 1.4 KB | under 1 ms |
| cifar10 (10 kinds of object) | 32 x 32, colour | 89 KB | 11 KB | 15 ms |
| vww96 (a person in view or not; MobileNet v1 0.25) | 96 x 96, colour | 227 KB | 54 KB | 64 ms |
| mbnet128 (1,000 ImageNet classes; MobileNet v1 0.25) | 128 x 128, colour | 485 KB | 96 KB | 94 ms |

The page does not say where the H750 ran the model from, or with which settings. A module on the CMM2 runs from the
SDRAM through the 16 KB caches (`docs/loadable/text/11_performance.md`), so these are a ceiling, to be measured
(step 3).

The page also compares TinyMaix (132 ms), CMSIS-NN (136 ms) and TFLM (393 ms) on a small CIFAR network, but on two
different boards, so not like for like.

### The module slots

`Src/Loader.c` keeps one module in each of two slots: SQL's (`LOADER_MOD_SQL`, `A:/sql/sql.mod`, loaded by the first
SQL OPEN) and USER's (`LOADER_MOD_USER`, whatever USER LOAD names). A USER module:

- is the same file on a G1 and a G2;
- has its code in the heap's executable window (about 400 KB for code, data and stack);
- is handed the text of each USER command and USER( function, and reads it with the interpreter's own routines
  (`cmm2_start->basic`: `getargs`, `evaluate`, `var`, `assign`, `error`, `check_abort`...);
- reaches a whole BASIC array directly through `var()`: its data, its dimensions and its element count;
- has a heap for malloc() of a size fixed when it is built (`build.py --heap`, 64 KB if not given), taken from BASIC's
  heap at USER LOAD. It cannot use the `alloc` service, whose blocks a loadable program's end frees;
- goes with the heap at RUN, NEW and CHAIN, and is loaded again, afresh, by the next USER.

Only one USER module is loaded at a time.

The PicoMite has USER( too, and its `loader/pmuser.h` carries the same "USER" magic. Whether its SDK builds modules
for the RP2350 has not been checked.

### What else there is

`micropython.app` has ulab, so Python programs can already do this array maths. This plan is for BASIC.

## Layer 1: MATH as it is

No firmware change. A 784-64-10 digit recogniser, with OPTION BASE 0:

```
DIM w1(783, 63), b1(63), w2(63, 9), b2(9)  ' weights are (inputs, outputs), as V_MULT takes them
DIM x(783), h(63), y(9)
' ... the weights read from a file, and x() filled from a 28 x 28 drawing
MATH V_MULT w1(), x(), h()
MATH C_ADD h(), b1(), h()
MATH CLAMP h(), 0, 1E18, h()               ' ReLU
MATH V_MULT w2(), h(), y()
MATH C_ADD y(), b2(), y()
p = MATH(MAX y(), digit%)                  ' the answer is digit%
```

The weights take about 400 KB of doubles. The work:

- **An example program**, `nn_digits.bas`: draw a digit with the mouse in a 28 x 28 grid (shown enlarged), and it
  says which it is. The weights come from a script on the PC (Python and numpy; the training can be any framework's).
- **A manual section**, "Neural networks with MATH": the layer, the shapes V_MULT wants, ReLU by CLAMP, reading
  weights from a file.
- **How weights get in:** a text file with INPUT # is simplest, and fast enough for tens of thousands of numbers. A
  binary file goes in faster through LINPUT( and MEMORY COPY. Step 2 times both and the manual shows the one that
  wins.

## Layer 2: MATH additions

All take floating-point arrays, as M_MULT does, and use MATH's existing array parsing, so structure members
(`a().x`) work as for the rest (`docs/MATH_Update_Plan.md`).

| Command | What it does |
|---|---|
| MATH SIGMOID in(), out() | out = 1 / (1 + e^-in) for every element. In place allowed. |
| MATH TANH in(), out() | tanh of every element. In place allowed. MATH(TANH x) stays as it is, for one number. |
| MATH SOFTMAX in(), out() | e^in / the sum of e^in, the largest subtracted first so that nothing overflows. In place allowed. |
| MATH V_OUTER a(), b(), out() | out(i, j) = a(i) * b(j). out() is dimensioned (elements of a, elements of b): the shape of V_MULT's weights, so that MATH V_OUTER x(), delta(), dw() gives a layer's weight change. |
| MATH CONV2D in(), k(), out() [, stride] | Two-dimensional convolution as neural networks do it (the kernel not turned round), with no padding: out() is ((width - k's width) \ stride + 1) by the same for the height. Stride 1 if not given. One channel: a program adds channels with C_ADD. |
| MATH POOL in(), size, out() [, AVERAGE] | The largest (or the average) of each size x size square, side by side: out() is (width \ size, height \ size). |

- **ReLU** stays CLAMP's. A RELU command would only be another name.
- **The backward pass** needs the weights times a vector the other way round (for a layer's error). M_TRANSPOSE
  into a second array does it today, once a weight update. A transposed V_MULT would save that copy and its memory;
  it waits until an example shows the need (D2).
- **Size, measured (step 1):** 1,824 bytes. 1,776 in bank 1: 1,580 of code (`math_nn`) and the rest its names,
  messages and HELP text. 48 in bank 2: HELP's table of pointers. Bank 1 is left 4,920 bytes. Marked
  `__attribute__((section(".bank2")))`, the code would take bank 2's 9,544 instead (D3).
- **The PicoMite:** the same code, in its `core/MATHS.c`, so the two stay the same. Its flash is its own question.

With them, a small convolutional network runs in BASIC, and a program can train itself:

```
MATH CONV2D img(), k1(), f1()         ' one channel of the first layer
MATH CLAMP f1(), 0, 1E18, f1()
MATH POOL f1(), 2, p1()
...
MATH SOFTMAX y(), prob()
' training: the output layer's weight change
MATH C_SUB prob(), target(), delta()
MATH V_OUTER h(), delta(), dw2()
MATH SCALE dw2(), -rate, dw2()
MATH C_ADD w2(), dw2(), w2()
```

## Layer 3: the engine

### Stage A: `nn.mod`, a USER module

TinyMaix built with the SDK (`build.py --user`), plus a front end of a few hundred lines. No firmware change.

```
USER LOAD "A:/nn/nn"
USER MODEL "A:/nn/mnist_q.tmdl"           ' the model read into the module's heap
USER INFO w%, h%, c%, n%                  ' its input's width, height and channels; its outputs
USER RUN x(), y()                         ' x() in, y() out
p = MATH(MAX y(), digit%)
USER READ "A:/nn/w1.f32", w1()            ' a file of 32-bit floats into a BASIC array (for layers 1 and 2)
```

- **The input:** a BASIC array of the model's size. An array dimensioned (channels, width, height) is laid out with
  the channel changing fastest, then x, then y, which is TinyMaix's order, so `DIM x(2, 127, 127)` is a
  128 x 128 colour picture exactly. A 1D array of the same size is taken too.
- **Numbers:** USER RUN converts BASIC's doubles to the model's input type (INT8 by the model's scale and zero point,
  TinyMaix's `TMPP_FP2INT`) and gives the outputs back as floats.
- **Ctrl-C:** checked between layers with `check_abort` (through TinyMaix's callback, `tm_cb_t`: to confirm).
- **Errors** are MMBasic's: "Not a TinyMaix model", "Input needs n elements", "Model needs n KB, n KB free".
- **The catch:** the module's heap is fixed when it is built. 1 MB is proposed: enough for the MobileNet example
  (485 KB of model and 96 KB of working memory) and anything smaller, and taken from BASIC's heap only while the
  module is loaded. A G1 can spare it.
- **USER READ** puts the weights of layers 1 and 2 in at file speed, without any firmware change.
- **Measured here (step 3):** the module's size with and without `TM_ARCH_ARM_SIMD`, and TinyMaix's four examples'
  times on a G1 and a G2, against the H750's.

### Stage B: an `NN` command with its own slot (recommended after stage A)

The same module, called through a command of its own:

```
NN OPEN "A:/nn/mnist_q.tmdl"              ' A:/nn/nn.mod loaded by the first NN, as SQL loads sql.mod
NN INFO w%, h%, c%, n%
NN RUN x(), y()
NN RUN SCREEN x, y, w, h, out()           ' an area of the screen as the input, scaled to the model's size
NN RUN PICTURE "A:/cat.jpg", out()        ' a JPEG or PNG from the card, decoded and scaled
NN READ "A:/nn/w1.f32", w1()
NN CLOSE
```

- **Firmware:** a third slot, `LOADER_MOD_NN`, beside SQL's and USER's, and an NN command that hands the module its
  text as USER does. User.c is 2,151 bytes, so an estimated 1 to 1.5 KB more, in `.bank2`.
- **What it gives over stage A:**
  - it does not take the one USER slot, so a program can have its own module, SQL and NN together;
  - the model's memory sized when NN OPEN reads it: blocks of BASIC's heap that last as long as the slot (a small
    firmware addition), in place of the fixed heap;
  - a HELP entry, the manual's NN chapter and the conformance suite, as any command has.
- **SCREEN and PICTURE:** the module has the picture decoder (`picture_decode`, "not tried in a module" in the
  loadable-programs manual) and needs a way to read pixels from BASIC's page: a service, read-only, so the module
  stays out of MMBasic's memory. Both come after RUN with an array works.
- **One model open at a time** to begin with, as SQL has one database (D7).
- **The name:** at the start of a statement, `nn = 5` stays an assignment (`MMBasic.c`'s `CmdNameVar`, since 1 Nov),
  but `nn(3) = 5`, an array named NN, would become the command (D6).

### Built in, the alternative

TinyMaix's core is small enough to build into the firmware: under 3 KB by its README, plus its SIMD header, the
NN command's own parsing and the file reading. An estimated 5 to 7 KB, most of bank 2's 9,544 bytes, and the engine
fixed in each firmware. Not recommended while the flash is this full.

### On the PC

- **Training:** Keras or any framework that saves a `.tflite`; TinyMaix's converter then makes the `.tmdl`.
  Its tools need TensorFlow 2.14 or earlier, so Python 3.11 at most.
- **A short guide:** train a digit model, quantise it to INT8 with sample pictures, convert, copy to the card.
- **Example models in the programs zip:** TinyMaix's mnist, cifar10 and mbnet128 (with the 1,000 labels in a text
  file), and the demos that use them. Each model's licence to be checked before it is shipped.

### What it is for

- Recognising drawings and handwriting made with the mouse.
- Sorting pictures from the card (the 1,000 ImageNet classes; a person in view or not).
- Games that learn, through layers 1 and 2 with training in BASIC.
- Sensors on the I/O pins: an accelerometer's gestures, the classic microcontroller model.
- Teaching: a network small enough to read, in BASIC, on the screen.

The CMM2 has no camera or microphone, so the speech and camera models of the microcontroller world need extra
hardware.

## Steps

1. **MATH additions, measured.** Write them on a branch, measure their flash with HELP lines, and test with
   `tests/cmm2/math.bas`. Write them in the PicoMite's `core/MATHS.c` too (D3).
2. **Layer 1 and 2 examples and documents.** `nn_digits.bas` (MATH as it is), `nn_xor.bas` (a network that
   trains itself with the additions), the PC script that makes the weights, the manual section, and the conformance
   suite's `math` module extended (both firmwares).
3. **Stage A, `nn.mod`.** TinyMaix and the front end built with the SDK. Its examples run and timed on a G1 and a
   G2 (the boards booked with the CMM2 firmware session first).
4. **Peter decides stage B, built in, or stay at A**, on step 3's figures (D5).
5. **Stage B.** The slot, the command, the heap blocks, then SCREEN and PICTURE. HELP, the manual chapter, the
   apps guide's licences, the example models and demos, and an `nn` module in the conformance suite.
6. **The PicoMite.** The MATH additions come with `MATHS.c`. `nn.mod` for its USER modules, if its SDK builds them
   (not checked).

## Decisions

| | Question | Recommended |
|---|---|---|
| D1 | The three layers, in this order | Yes |
| D2 | The MATH additions: SIGMOID, TANH, SOFTMAX, V_OUTER, CONV2D, POOL; no RELU (CLAMP does it); no transposed V_MULT yet | As listed |
| D3 | Where the MATH additions are written first, and their flash on the CMM2 | The PicoMite's `core/MATHS.c` first, brought across as before; in `.bank2` if bank 1 cannot spare them |
| D4 | The engine | TinyMaix: plain C, small, the SDK builds it as it is. TFLM reads `.tflite` files directly but is C++ and of unknown size |
| D5 | Where the engine lives after stage A | Stage B, its own slot behind NN. Not built in |
| D6 | The command's name | NN, with the array clash in the manual. Others: NEURAL, or MATH NN ... (a new word avoided, but MATHS.c is shared with the PicoMite, which has no slot) |
| D7 | One model open at a time | Yes, to begin with |

## Progress

### 12 Dec 2026: step 1, the MATH additions

Peter: "there is a g3 with attached st-link you can use for testing - start with step 1".

- **Where:** branch `nn-math`, from `threads` at 5d1c5ce: commit f9755aa. Its files:
  `Src/MATHS.c` (one routine, `math_nn`, that `cmd_math` calls first; 132 lines), `Inc/help.h` (six lines),
  `tests/cmm2/nnmath.bas` and `nnbase1.bas` with their `.expected`, and `tests/cmm2/nnmath_xor.py`.
- **As specified in Layer 2**, with these details:
  - SIGMOID, TANH and SOFTMAX take any shape, members of an array of structures too.
  - V_OUTER's a() and b() may be such members; its out() and all of CONV2D's and POOL's arrays may not
    ("Struct member arrays not supported for this command").
  - CONV2D and POOL refuse out() as one of their inputs ("Destination array same as source").
  - CONV2D's stride is 1 to 65535. POOL's size is 1 to the smaller dimension; its last word is AVERAGE or MAX.
- **Flash, measured** (Release, against the same tree without them):

  | Section | Change |
  |---|---|
  | .text (bank 1) | +1,424 |
  | .rodata (bank 1) | +352 |
  | .bank2 | +48 |

  Bank 1 is left 4,920 bytes free, bank 2 9,496. Nothing moved to `.bank2`: bank 1 can spare it (D3 still open).
- **The G3** (COM61, chip ID 001A0037 30335112 31383439, ST-Link ...2B1643), on Peter's word; the other sessions were
  told.
  - Before: the whole 2 MB flash read to `build/g3backup/g3_flash_20261212_rc2_before_math.bin` (read-only;
    8.00.00RC2), and OPTION DISK SAVE to `A:/g3_before_nnmath.opt`.
  - The test build written with verify (`CMM2_nnmath_test1.bin`, sha256 bb87e6a0b4c65237...). It booted fresh
    (TIMER 49 s). OPTION DISK LOAD put the options back; OPTION LIST was the same as before.
- **Tests on the G3**, by `tools/goldens.py --only math,nnmath,nnbase1`, all MATCH:
  - `math`: 50 of 50, unchanged: the existing commands are not disturbed by `math_nn` going first.
  - `nnmath`: 51 of 51. Each command's values, in place, a 2D array, structure members, the errors, and a 2-4-1
    network trained on XOR for 1,000 rounds with V_MULT, C_ADD, SIGMOID, M_TRANSPOSE, V_OUTER, SCALE and C_MUL. Its
    four outputs agree with `nnmath_xor.py` (the same steps in Python) to 1e-6, and are on the right side of 0.5. The
    run takes 2.0 s.
  - `nnbase1`: 7 of 7, under OPTION BASE 1.
- **Speed on the G3:**

  | Operation | Time |
  |---|---|
  | A 784-64-10 forward pass (two V_MULTs, two C_ADDs, CLAMP as ReLU, SOFTMAX) | 6.9 ms |
  | CONV2D, 28 x 28 by 3 x 3 | 0.24 ms |
  | SIGMOID of 1,000 elements | 0.15 ms |

- **Found:**
  - CLAMP's limit, above: ReLU had to be `MATH CLAMP y(), 0, 1E18, y()`. Fixed the same day (below).
  - `tools/goldens.py` defaults to 460800 baud; the G3's console is 115200, so it needs `--baud 115200`. It was run
    through a wrapper that also holds RTS low, as `tools/cmm2serial.py` opens the port; whether RTS matters was not
    tested.
- **Not done yet:** the PicoMite's `core/MATHS.c` (D3: the PicoMite session's tree, busy at the time), the manual
  entries, and step 2.

### 12 Dec 2026: MATH CLAMP's limits

Peter: "Yes, fix CLAMP", then "send a message to the picomite agent to make the same change".

- **The fault:** CLAMP made integers of both limits for every kind of array, so with floating point arrays a limit at
  or past 2^63 stopped it with "Number too large" (FloatToInt64's range): ReLU's `MATH CLAMP y(), 0, 1E300, y()`.
- **The fix** (`nn-math`, commit 0f80e7b, `Src/MATHS.c`): the limits are made integers only for integer in and integer out, and
  there a limit below or above the integers' range is the range's end, which no integer passes. Float in, integer
  out still converts each clamped value, so a value too large for an integer is still "Number too large". 56 bytes
  of code in bank 1.
- **Tests:** eight checks added to `tests/cmm2/math.bas` beside its CLAMP ones (floats to 1E300, integers between
  -1E300 and 1E300 and from 0 to 1E300, floats into integers, and 1E19 into an integer still an error). On the G3
  with the rebuilt test build (`CMM2_nnmath_test2.bin`, options saved to `A:/g3_before_clampfix.opt` and loaded
  back): `math` 58 of 58, `nnmath` 51 of 51, `nnbase1` 7 of 7, all MATCH.
- **The PicoMite:** its `core/MATHS.c` CLAMP is the same code. The change, and the cases above to check, went to the
  PicoMite session ("PicoMite COM port character interrupt"), with the G3's result. The six new commands were not
  sent: D3 is still open.

### 12 Dec 2026: step 2, the examples and the manual

Peter: "commit it and start step 2"; for the digits' training data, "Download MNIST" (from Google's CVDF mirror; the
four files' MD5s checked).

- **`apps/nn/`:** `nn_digits.bas`, `nn_xor.bas`, `train_digits.py` and a README. The script's outputs (`out/`) and
  MNIST (`mnist/`) are ignored, as the other apps' builds are.
- **`train_digits.py`:** a 784-64-10 network (ReLU, softmax) trained with numpy alone, Adam, 15 rounds of the 60,000
  digits in 85 s, each digit turned, slanted, resized, moved and thickened at random and then normalised as
  `nn_digits.bas` normalises a drawing: its larger side made 20 pixels and its centre of mass put at (14, 14), as
  MNIST's own are (measured: 14.007, 13.996, the larger side 20). 97.1% of MNIST's 10,000 test digits right.
- **`nn_digits.bas`** (MATH as in 8.00.00RC2: layer 1). On the G3:
  - the weights (407,120 bytes of doubles) read in 298 ms with LINPUT( and MEMORY COPY, 32 KB at a time; as text, one
    number a line, INPUT # took 2,809 ms. The manual shows the binary way.
  - `RUN "nn_digits", TEST`: 197 of 200 test digits right (placed as someone might draw them), every one of the 200
    answers the same as `train_digits.py`'s through the same steps; 86 ms a digit, the network 7 ms of it, the rest
    the normalising in BASIC.
  - Drawing with the cursor keys and SPACE over the serial console: a 7, a small 1 in a corner and a 4 were each
    named right (100%, 97%, 100%). The G3 has no mouse (MM.MOUSE -1), so drawing with the mouse is not yet tried.
- **`nn_xor.bas`** (layer 2: SIGMOID and V_OUTER): 1,500 rounds in 6.9 s on the G3 with the picture redrawn every 50;
  the finished screen checked from its `SAVE IMAGE` (fetched by ZMODEM SEND). It says so and ends on a firmware
  without MATH SIGMOID.
- **The User Manual:** the chapter Neural Networks (`docs/manual/text/21e_neural_networks.md`, after Time and Date):
  a layer, the activations, weights from a file, the digits example, training, convolution and pooling. In
  `docs/manual/ref/commands.txt`: entries for the six commands, and CLAMP's for the fix. As with the Time and Date
  chapter, only the sources: the .docx and .pdf are not rebuilt.
- **The conformance suite:** the CLAMP checks for both firmwares and the six commands for the CMM2 were asked of the
  conformance session (its project), with the PicoMite kept out of the six until D3.
- **Found on the way:** MMBasic's AND is bitwise on integers, so `Len(a$) And ...` is wrong (`Len(a$) > 0 And ...`);
  `k%` and `k$` are one name, so LOCAL refuses both. The screen errors Peter saw ("Pathname invalid") came from my
  ZMODEM fetch of a file that was not there: the PC side's `**B01...` headers were read at the prompt as the `*` RUN
  shortcut. The fetch now checks the file exists first.
- **Not done:** the programs zip (at the release), the mouse, the manual's .docx and .pdf, the PicoMite's copy (D3).

### 12 Dec 2026: step 3, nn.mod (stage A)

Peter: "Yes, start step 3", to TinyMaix as a USER module (so D4: TinyMaix), with the download of its source.

- **TinyMaix** fetched by `apps/nn/make.py` at 0532ece (5 Feb 2025, its newest), into `apps/nn/TinyMaix/` (ignored).
  Its C files are built as they are, with two of its files replaced from `apps/nn/`:
  - `tm_port.h`: the M7's DSP instructions, TM_OPT1, INT8, printf the firmware's, its debugging lines left out.
  - `arch_arm_simd.h`: its two dot-product loops written with GCC's intrinsics (SXTB16, SMLAD; ROR as a C rotate).
    Its inline assembly names nine registers, and GCC 13 could not fit them beside the SDK build's ("impossible
    constraints"). The loops sum integers, so the results are the assembly's. Its loop also went round once with
    fewer than four elements; this one does not.
- **nn.mod** (`apps/nn/nnmod.c`), 28.5 KB, a 1 MB heap: `USER MODEL file$`, `USER INFO w, h, c, n`,
  `USER RUN in(), out()` (the input quantised by the first layer's scale and zero point, rounded and kept within
  -128 to 127; the outputs as floats), `USER READ file$, a() [, FLOAT | DOUBLE | BYTE [, offset]]`, `USER STAT`,
  `USER FREE`, `USER(TIME)`. Ctrl-C stops a RUN between layers (tried: a loop of MobileNet runs stopped at the 14th,
  and the next RUN ran in its usual 105.7 ms). Its errors tried: no model, not a model, the wrong sizes, a file too short, an unknown
  type.
- **The check:** `apps/nn/ref/nnref.c` runs the same model on the same bytes on the PC (WSL's gcc 15, TinyMaix's plain
  C); `nn_models.bas` runs TinyMaix's four example models on its 14 example pictures on the board and compares every
  output. On the G3, all 14 output sets are the PC's to the bit, and the answers are right (the MNIST 2, the six
  CIFAR-10 pictures' classes as their file names give them, the tiger as ImageNet's 292, "tiger").
  - Built with fused multiply-adds (GCC's default), one of MobileNet's 1,000 outputs was one step (1/256) below the
    PC's; with `-ffp-contract=off` none differ, and the time is the same. make.py builds that way.
- **Speed on the G3** (`USER(TIME)`, the network alone, the third run):

  | Model | TM_OPT1, DSP (built) | TM_OPT0, DSP | TM_OPT1, plain C | TinyMaix's STM32H750 |
  |---|---|---|---|---|
  | mnist, 28 x 28 | 0.3 ms | 0.3 ms | 0.3 ms | under 1 ms |
  | cifar10, 32 x 32 x 3 | 23.1 ms | 24.6 ms | 30.1 ms | 15 ms |
  | vww96, 96 x 96 x 3 | 70.9 ms | 78.6 ms | 87.3 ms | 64 ms |
  | mbnet128, 128 x 128 x 3 | 105.5 ms | 141.1 ms | 135.4 ms | 94 ms |

  The H750's figures are a little better, as expected of a module running from the SDRAM (Layer 3's note).
- **Memory:** MobileNet's main buffer is 96 KB beside its 485 KB; the 1 MB heap holds every example. The module's code
  is 28 KB, beside the 400 KB a USER module may have.
- **Not done:** a G1 and a G2 (only the G3 was offered); nn.mod in a manual (stage B's NN chapter is where it goes);
  the programs zip, where the COCO pictures need their licences checked (apps/nn/README.md). Next is D5, on these
  figures: stage B (an NN command with its own slot), built in, or stay at A.

### 12 Dec 2026: step 5, the NN command (stage B)

Peter: "Yes, start stage B" (D5: stage B). The name is NN, as D6 recommended.

- **The firmware** (904 bytes: 616 in bank 2, 288 in bank 1, most of it HELP's text):
  - A third module slot, `LOADER_MOD_NN` (`Inc/Loader.h`); `LoaderModuleDrop` calls a non-SQL module's `forget()`
    on the main stack, USER's and NN's alike (`Src/Loader.c`).
  - `cmd_nn` in `Src/User.c`, beside USER's, with its interpreter table and its call: `NN OPEN file$` reads the
    model's size and its working buffers' from the .tmdl's header and loads `A:/nn/nn.mod` with that heap and 64 KB
    (again, with more, for a larger model; not for a smaller one), then hands the module `OPEN "full path"`.
    `NN CLOSE` unloads it. Any other NN statement goes to the module as USER's do; with none loaded, "NN OPEN first".
  - **The heap sized at NN OPEN needed no new service.** The plan proposed blocks of BASIC's heap kept for the
    slot; `LoaderModuleLoad` already takes the heap a module is given, so NN loads it with the size the model needs.
  - `NN` is appended to the end of the command table, so no other command's token moves; IMAGE_FORMAT is not
    changed (a saved program that uses NN means nothing to an older firmware). Seven HELP lines.
- **nn.mod** (31 KB, services version 23): OPEN (MODEL as well), INFO, RUN, READ, STAT, TIME, FREE; USER(TIME) stays.
  - `NN RUN SCREEN x, y, w, h, out()`: the area read with `gfx_read`. A part off the screen reads as black, as
    BLIT READ's does.
  - `NN RUN PICTURE file$, out()`: `picture_info` and `picture_decode` (not tried in a module before: they work), a
    JPEG decoded at 1/2, 1/4 or 1/8 while that stays as large as the model's input.
  - Both scaled to the model's size row by row as they come (each input pixel the average of the pixels it covers,
    the nearest where the picture is smaller), RGB or brightness, 0 to 1. Their pixels and the decoders' memory are
    `B->temp()`'s, freed when the statement ends, so the module's own heap stays the model's size.
- **Tested on the G3** (`CMM2_nnmath_test3.bin`: options saved to `A:/g3_before_nnB.opt` and loaded back):
  - `apps/nn/nn_check.bas`: 23 of 23 (see apps/nn/README.md). From an array and from a PNG of the same bytes,
    MNIST's and MobileNet's outputs are the PC's to the bit; JPEGs and the screen (16-bit and 256 colours) give the
    right answers; the module is loaded again for MobileNet and not for a smaller model; the SDK's pro-forma USER
    module runs beside NN; NN CLOSE gives back all 645 KB.
  - No heap lost over 20 NN OPENs, 20 READs and 20 RUN PICTUREs.
  - `nn_models.bas` (nn.mod as a USER module): all 14 output sets still the PC's.
  - The firmware's other module users: `tests/user/usertest.bas`, `usertst2.bas` and `usersql.bas` behave as their
    lines say; `math`, `nnmath` and `nnbase1` MATCH.
- **Documents:** the User Manual's NN entry (`docs/manual/ref/commands.txt`) and a section of the chapter Neural
  Networks; the App User Guide's licences (TinyMaix's Apache 2.0, MNIST's CC BY-SA 3.0); `apps/nn/README.md`. The
  sources only: no .docx or .pdf rebuilt.
- **Not done:** a G1 and a G2; the conformance suite's checks (asked of its session); the programs zip and its
  pictures' licences; the PicoMite (D3).

### 12 Dec 2026: the PicoMite and the suite

- **D3:** Peter, asked whether the PicoMite should get the six MATH commands too: "Yes, ask it". Sent to the PicoMite
  session: the commands, `math_nn` (commit f9755aa) and how port_maths.py's mapping runs backwards (`unsigned char *`,
  `getcsargs`, `g_OptionBase`), its cost and tests, the manual's entries. One routine, so that the next port_maths.py
  run brings it back unchanged. Not the NN command or nn.mod: CMM2-only for now.
- **The CLAMP fix** is in the PicoMite's build on the PC3 (pc34): the suite's 9 CLAMP checks pass there.
- **The suite** (its session, not committed there): 9 CLAMP checks for both firmwares; nnmath and nnbase1 gated on a
  MATHNN probe; an `nn` module from nn_check.bas, for builds with NN and the files in A:/nn. Not yet run on the G3:
  that waits for Peter, as the CMM2 firmware session that agrees a board's use is not running.
- **The whole suite on the G3** with the NN build (Peter, 12 Dec: "you can use the g3 as you wish"): `mmct.py run
  cmm2g3` from the suite's working tree, results/cmm2g3_20261212_161605: 85 modules, 2,129 ok, 1 fail, 5 skips (the
  usual wiring). Against that morning's RC2 run on the G3, every module has the same class; the differences are the
  surface (NN, a command the RC2 list lacks: expected) and the three new modules: math's CLAMP checks, nnmath and
  nnbase1 pass, and the suite's `nn` stopped at its own line 21 (a list of its files built past MMBasic's 255
  characters), told to its session.
- **The PicoMite's answer:** the six commands are on its todo list (Peter, to that session: "you can add the maths
  routines to the list"), not started. Its note: the CMM2's 1.8 KB is more than the PICOUSBRP2350 build has spare (about
  1.2 KB), so a few tight builds may go without them: Peter's call when it comes to it. (A build flag around
  math_nn, or the larger CONV2D and POOL left out there, would be the ways to make it fit.)
- **The suite's `nn` module**, fixed by its session (the files checked one at a time), run on the G3 at its request:
  23 of 23, the same figures as nn_check.bas (results/cmm2g3_20261212_162044).
