# Neural Networks

A neural network is a program that has learned to do something from examples, rather than being told how step by step. The networks here have learned to name a handwritten digit, to say what is in a photograph, and to say whether there is a person in it. The nn folder has two programs to try them with and four networks ready to use, and the NN command that runs them is part of MMBasic, so your own programs can use them too.

The NN command and the MATH commands that nn_xor.bas uses need a firmware later than 8.00.00RC2; nn_digits.bas runs on 8.00.00RC2 as well. Everything here runs on a Generation 1, 2 and 3.

## Installing It

Copy the nn folder to the root of the SD card, so that its module is A:/nn/nn.mod: the NN command looks for it there.

{widths: 18,52}
| File | What it is |
|---|---|
| nn.mod | TinyMaix, the engine that runs the networks. NN OPEN loads it. |
| nn_digits.bas | Draw a digit, and a network says which it is. nn_digits.bin holds its network, and nn_dtest.bin and nn_dtest.txt its test. |
| nn_xor.bas | A small network learns while you watch. |
| models | Four networks for the NN command (.tmdl files), and the names of the things two of them recognise (cifar10.txt and mbnet128.txt, a name a line). |

## Drawing a Digit

```
CHDIR "A:/nn"
RUN "nn_digits.bas"
```

Draw a digit in the grid with the left mouse button, or move the cross with the cursor keys and draw with SPACE. As you draw, the bars on the right show how sure the network is of each digit, and its answer is written below them.

{widths: 20,50}
| Key or button | What it does |
|---|---|
| Left button, or SPACE | Draws |
| Cursor keys | Move the cross |
| Right button, or C | Clears the grid |
| S | Saves the screen as nn_digits.bmp |
| Q | Ends the program |

Draw the digit any size, anywhere in the grid: the program makes it the size and puts it in the place that the digits the network learned from had, before the network sees it. Its network was trained on the MNIST digits, written by hand on paper, so a digit drawn as you would write it does best.

RUN "nn_digits.bas", TEST checks the network on 200 of MNIST's test digits instead, and says how many it gets right: 197.

## Watching a Network Learn

```
CHDIR "A:/nn"
RUN "nn_xor.bas"
```

A network with two inputs, four hidden units and one output learns XOR, which is 1 when exactly one of two inputs is 1. The square on the left is its answer for every pair of inputs from 0 to 1: blue for 0 and yellow for 1, its four corners the examples it learns from. On the right, its error falls as it learns. It takes about seven seconds; press a key at the end. If the firmware is too old for it, it says so and ends.

## Naming What Is in a Picture

This program names what is in a photograph with mbnet128, which knows 1,000 kinds of object:

```
DIM INTEGER w, h, c, n, best, i
DIM p, s$
NN OPEN "A:/nn/models/mbnet128.tmdl"
NN INFO w, h, c, n
DIM out(n - 1)
NN RUN PICTURE "A:/photos/cat.jpg", out()
p = MATH(MAX out(), best)
OPEN "A:/nn/models/mbnet128.txt" FOR INPUT AS #1
FOR i = 0 TO best : LINE INPUT #1, s$ : NEXT
CLOSE #1
PRINT s$; ","; INT(p * 100); "% sure"
NN CLOSE
```

NN RUN PICTURE takes a JPEG or PNG file of any size and scales it to the size the network takes. NN RUN SCREEN x, y, w, h, out() takes an area of the screen instead. A photograph does best when the object fills most of it.

The four networks, and the time NN RUN takes for each:

{widths: 14,40,18,12}
| Network | What it does | Picture | Time |
|---|---|---|---|
| mnist | Names a handwritten digit | 28 x 28 grey | 0.3 mS |
| cifar10 | Names one of ten kinds of thing: an aeroplane, a car, a bird, a cat, a deer, a dog, a frog, a horse, a ship or a lorry (cifar10.txt) | 32 x 32 colour | 23 mS |
| vww96 | Says whether there is a person in the picture: output 1 is a person, 0 none | 96 x 96 colour | 71 mS |
| mbnet128 | Names one of 1,000 kinds of object (mbnet128.txt) | 128 x 128 colour | 106 mS |

Those are a Generation 2's and 3's times; a Generation 1, at 400 MHz, takes about a third longer (138 mS for mbnet128).

Reading a picture from the card and scaling it takes longer than the network: about 0.15 seconds more for a 224 by 224 JPEG, and nearly a second for a large one.

NN OPEN takes as much memory as the network needs, from 70 KB for mnist to 650 KB for mbnet128, and NN CLOSE gives it back. RUN, NEW and CHAIN close it too, so a program opens its network each time it runs. One network is open at a time.

## Networks of Your Own

The chapter Neural Networks in the User Manual describes the NN command in full, and how to write and even train small networks in BASIC with the MATH command.

To run a network of your own with NN, train it on a PC with Keras (TensorFlow 2.14 or earlier), convert it to an INT8 .tflite file with some of its inputs as samples, and convert that to a .tmdl file with TinyMaix's tool tflite2tmdl (github.com/sipeed/TinyMaix). nn_digits.bas's network was trained by train_digits.py, in the firmware's source (apps/nn), which needs Python and numpy and fetches the MNIST digits itself.

## If Something Goes Wrong

{widths: 32,38}
| Message | What to do |
|---|---|
| Cannot find A:/nn/nn.mod | Copy the nn folder to the root of the SD card. |
| NN OPEN first | Open a network with NN OPEN before NN RUN. RUN and NEW close it. |
| ... is not a TinyMaix model | NN OPEN takes .tmdl files only. |
| ... is not an INT8 model | NN runs TinyMaix's INT8 networks only, not its FP32 or FP16 ones. |
| ... needs n KB of the heap | There is not enough memory for the network: make the program's arrays smaller, or use a smaller network. |
| Not enough memory to decode ... | The picture needs more memory than there is. A progressive JPEG takes far more than an ordinary one: save it as an ordinary JPEG or a PNG, or smaller. |
| ... is neither a JPEG nor a PNG | NN RUN PICTURE takes JPEG and PNG files. |
| nn_xor needs MATH SIGMOID and MATH V_OUTER | Update the firmware. |
