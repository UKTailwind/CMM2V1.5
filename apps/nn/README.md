# apps/nn: neural network examples in BASIC

The examples for the User Manual's chapter Neural Networks (docs/manual/text/21e_neural_networks.md), and layers 1
and 2 of docs/Neural_Net_Plan.md. For the programs zip they go in a folder `nn`, with `out/nn_digits.bin`,
`out/nn_dtest.bin` and `out/nn_dtest.txt` beside them.

| File | What it is |
|---|---|
| nn_digits.bas | Draw a digit with the mouse (or the cursor keys and SPACE) and a 784-64-10 network says which it is. MATH as it is in 8.00.00RC2: V_MULT, C_ADD, CLAMP, MATH(MAX. `RUN "nn_digits", TEST` checks it on 200 test digits. |
| nn_xor.bas | A 2-4-1 network learns XOR while you watch, trained in BASIC with MATH SIGMOID and MATH V_OUTER (the nn-math firmware). `RUN "nn_xor", SHOT` saves the finished screen as nn_xor.bmp. |
| nnmod.c, make.py | nn.mod, the module of the NN command (stage B: A:/nn/nn.mod, loaded by NN OPEN) and a USER module as well (stage A): OPEN, INFO, RUN (an array, SCREEN or PICTURE), READ, STAT, TIME, described at the top of nnmod.c. `python make.py --ref` fetches TinyMaix at a pinned commit, builds out/nn.mod (31 KB) and out/models/ (TinyMaix's example models, their pictures, the labels, and the PC's outputs), and out/pics/ (pictures for RUN PICTURE and SCREEN). |
| tm_port.h, arch_arm_simd.h | Put over TinyMaix's own by make.py: its settings for the Colour Maximite 2, and its DSP loops written with intrinsics (GCC 13 could not fit its inline assembly). |
| ref/nnref.c | The same model run on the PC (WSL's gcc, TinyMaix's plain C) for the reference outputs. |
| nn_models.bas | Each example model run by nn.mod (as a USER module) on the board, its answer named and timed, and its outputs compared with the PC's. Copy out/models/ to A:/nn/models. |
| nn_check.bas | The NN command checked: each kind of input, the module loaded again for a larger model, a USER module beside it, NN CLOSE, the errors. Needs out/models/ in A:/nn/models, out/pics/ in A:/nn/pics, and the SDK's proforma.mod as A:/nn/proforma.mod. |
| train_digits.py | Trains nn_digits.bas's network on MNIST with numpy alone (about 90 seconds) and writes out/: the weights, nn_digits.bin, and the test digits. Fetches MNIST into mnist/ the first time. |

Making the weights: `python train_digits.py` (numpy 2). It is seeded, so it gives the same weights each time on the
same numpy. `--text` also writes the weights as text (out/nn_digits.txt), only to compare the time INPUT # takes.

Measured on the G3 (12 Dec 2026): the weights load in 0.3 s (2.8 s as text with INPUT #); a drawing is normalised and
classified in 86 ms (the network 7 ms of it); 197 of the 200 test digits right, every answer the same as the PC's;
nn_xor's 1,500 rounds in 6.9 s, drawing included.

nn.mod on the G3 (12 Dec 2026), each model run three times and the last timed (USER(TIME), the network alone); all
14 pictures' outputs the same as the PC's to the bit:

| Model | Input | Time | TinyMaix's figure for an STM32H750 (also 480 MHz) |
|---|---|---|---|
| mnist | 28 x 28 grey | 0.3 ms | under 1 ms |
| cifar10 | 32 x 32 colour | 23.1 ms | 15 ms |
| vww96 (a person or not) | 96 x 96 colour | 70.9 ms | 64 ms |
| mbnet128 (MobileNet v1 0.25, 1,000 ImageNet classes) | 128 x 128 colour | 105.5 ms | 94 ms |

nn_check.bas on the G3 with the NN command (12 Dec 2026): 23 of 23. From an array and from a PNG of the same bytes,
MNIST's and MobileNet's outputs are the PC's to the bit; JPEGs (224 x 224, and 1024 x 1024 decoded at an eighth) and
the screen (16-bit and 256 colours) give the right answers. RUN PICTURE of a 224 x 224 JPEG takes 247 ms with
MobileNet (the network 105 of it), of a 1024 x 1024 JPEG 949 ms. NN OPEN took 68 KB of the heap for MNIST and 645 KB
for MobileNet; NN CLOSE gave it all back.

TinyMaix's smallest layers (--opt 0) take 141 ms for mbnet128, its plain C (--cpu) 135 ms. Built with fused
multiply-adds, one of mbnet128's 1,000 outputs came out one step of its scale (1/256) below the PC's: make.py builds
without them.

## Licences

The programs and train_digits.py are the firmware's licence. The weights are trained on MNIST (Yann LeCun, Corinna
Cortes and Christopher J.C. Burges), which is published under the Creative Commons Attribution-Share Alike 3.0
licence: the programs zip should carry that attribution with nn_digits.bin, and the test digits in nn_dtest.bin are
MNIST's own.

nn.mod is built from TinyMaix (Copyright 2022 Sipeed Technology Co., Ltd., Apache License 2.0); tm_port.h and
arch_arm_simd.h are TinyMaix's files changed, and say so. Its example models and pictures come from TinyMaix's
repository: the COCO pictures (vww96_*) are from the COCO data set, whose images carry their own Flickr licences, and
should not go in the programs zip without checking them.
