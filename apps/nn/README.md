# apps/nn: neural network examples in BASIC

The examples for the User Manual's chapter Neural Networks (docs/manual/text/21e_neural_networks.md), and layers 1
and 2 of docs/Neural_Net_Plan.md. For the programs zip they go in a folder `nn`, with `out/nn_digits.bin`,
`out/nn_dtest.bin` and `out/nn_dtest.txt` beside them.

| File | What it is |
|---|---|
| nn_digits.bas | Draw a digit with the mouse (or the cursor keys and SPACE) and a 784-64-10 network says which it is. MATH as it is in 8.00.00RC2: V_MULT, C_ADD, CLAMP, MATH(MAX. `RUN "nn_digits", TEST` checks it on 200 test digits. |
| nn_xor.bas | A 2-4-1 network learns XOR while you watch, trained in BASIC with MATH SIGMOID and MATH V_OUTER (the nn-math firmware). `RUN "nn_xor", SHOT` saves the finished screen as nn_xor.bmp. |
| train_digits.py | Trains nn_digits.bas's network on MNIST with numpy alone (about 90 seconds) and writes out/: the weights, nn_digits.bin, and the test digits. Fetches MNIST into mnist/ the first time. |

Making the weights: `python train_digits.py` (numpy 2). It is seeded, so it gives the same weights each time on the
same numpy. `--text` also writes the weights as text (out/nn_digits.txt), only to compare the time INPUT # takes.

Measured on the G3 (12 Dec 2026): the weights load in 0.3 s (2.8 s as text with INPUT #); a drawing is normalised and
classified in 86 ms (the network 7 ms of it); 197 of the 200 test digits right, every answer the same as the PC's;
nn_xor's 1,500 rounds in 6.9 s, drawing included.

## Licences

The programs and train_digits.py are the firmware's licence. The weights are trained on MNIST (Yann LeCun, Corinna
Cortes and Christopher J.C. Burges), which is published under the Creative Commons Attribution-Share Alike 3.0
licence: the programs zip should carry that attribution with nn_digits.bin, and the test digits in nn_dtest.bin are
MNIST's own.
