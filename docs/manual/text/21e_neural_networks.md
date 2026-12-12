# Neural Networks


A neural network is a calculation built from layers. Each layer multiplies its inputs by a table of numbers, its weights, adds a number to each result, its bias, and passes the results through a simple function, its activation. The outputs of one layer are the inputs of the next. What a network does depends only on its weights, and training finds weights that make it do something useful: name the digit in a picture, say.

The MATH command has what a layer needs, so a BASIC program can run a small network and even train one. The arithmetic is done in the firmware at full speed: a network with 784 inputs, 64 hidden units and 10 outputs, about 51,000 multiplications, runs in under 7 mS on a Generation 3.

## A Layer

A layer with n inputs and m outputs has an array of weights dimensioned (n - 1, m - 1), a bias for each output, and three arrays for the inputs, the outputs and the activation's results. With OPTION BASE 0:

```
DIM w(783, 63), b(63)          ' the weights, (inputs, outputs), and the biases
DIM x(783), h(63)              ' the inputs and the outputs
MATH V_MULT w(), x(), h()      ' each output the sum of the inputs times their weights
MATH C_ADD h(), b(), h()       ' plus its bias
MATH CLAMP h(), 0, 1E300, h()  ' the activation: ReLU
```

MATH V_MULT takes the weights with the input's index first and the output's second, so w(i, j) is the weight from input i to output j.

{widths: 30,70}
| Activation | Command |
|---|---|
| ReLU (negatives made 0) | MATH CLAMP h(), 0, 1E300, h() |
| Sigmoid (0 to 1) | MATH SIGMOID h(), h() |
| Tanh (-1 to 1) | MATH TANH h(), h() |
| Softmax (probabilities that add up to 1) | MATH SOFTMAX y(), p() |

A network that chooses between answers has an output for each one, and its answer is the largest. MATH(MAX y(), i%) gives the largest output and puts its index in i%. Softmax is needed only to show how sure the network is.

Each weight is a floating point number of eight bytes, so the 50,890 weights of the network above take about 400 KB. A Generation 1 has room for about half a million weights.

## Weights from a File

Networks are usually trained on a PC, with Python and a library such as numpy, and the weights saved to a file. The quickest file to load is the weights as binary floating point numbers, eight bytes each in the PC's own (little-endian) order, in the order the array holds them: the first index changing fastest. From numpy, w.flatten(order="F") gives that order for a matrix of (inputs, outputs).

LINPUT( reads bytes from a file into a LONGSTRING, and MEMORY COPY copies them into the array. This subroutine reads n% bytes into memory at a%, 32 KB at a time:

```
DIM buf%(4096)                 ' a LONGSTRING of 32 KB

SUB ReadBytes(fn%, a%, n%)
  LOCAL INTEGER done, k
  DO WHILE done < n%
    k = MIN(n% - done, 32768)
    IF LINPUT(buf%(), fn%, k) <> k THEN ERROR "The file is too short"
    MEMORY COPY PEEK(VARADDR buf%()) + 8, a% + done, k
    done = done + k
  LOOP
END SUB

OPEN "weights.bin" FOR INPUT AS #1
ReadBytes 1, PEEK(VARADDR w()), 784 * 64 * 8
ReadBytes 1, PEEK(VARADDR b()), 64 * 8
CLOSE #1
```

The 407 KB of weights above load in 0.3 seconds. The same numbers as text, one a line, read with INPUT #, take 2.8 seconds from a file nearly three times the size.

## Recognising Digits

The nn folder of the programs zip has a complete example, nn_digits.bas. Draw a digit in its grid with the mouse, or with the cursor keys and SPACE, and it says which digit it is and how sure it is. Its network is the one above: 784 inputs (a picture of 28 by 28), 64 hidden units with ReLU, and 10 outputs. Its weights, nn_digits.bin, were trained on the MNIST digits (Yann LeCun, Corinna Cortes and Christopher J.C. Burges, under the Creative Commons Attribution-Share Alike 3.0 licence) by train_digits.py, which is in the same folder.

The MNIST digits were all made the same size and put in the same place, so the program does the same to the drawing before the network sees it: the larger side of the drawing is made 20 pixels and its centre of mass is put in the middle. This takes most of the time, about 80 mS in BASIC; the network itself takes 7 mS.

RUN "nn_digits", TEST checks it on 200 of MNIST's test digits, placed as someone might draw them: it gets 197 right, the same as the PC.

## Training a Network

A network learns by backpropagation. For each example it is shown, the error at its outputs is passed back through the layers, and each weight is moved a little in the direction that makes the error smaller. MATH V_OUTER gives the change to a layer's weights from the layer's inputs and its errors, in the shape MATH V_MULT takes the weights in.

This is one step of training for a network with one hidden layer, sigmoids in both layers, and a squared error. x() is the input, t() the output wanted, and rate how far each step goes:

```
' forward: the hidden layer h() and the output y()
MATH V_MULT w1(), x(), h() : MATH C_ADD h(), b1(), h() : MATH SIGMOID h(), h()
MATH V_MULT w2(), h(), y() : MATH C_ADD y(), b2(), y() : MATH SIGMOID y(), y()
' the output's error times the sigmoid's slope, y * (1 - y)
MATH C_SUB y(), t(), d2()
MATH SCALE y(), -1, g2() : MATH ADD g2(), 1, g2() : MATH C_MUL g2(), y(), g2()
MATH C_MUL d2(), g2(), d2()
' the hidden layer's error: the output's error back through w2, times h * (1 - h)
MATH M_TRANSPOSE w2(), w2t()
MATH V_MULT w2t(), d2(), d1()
MATH SCALE h(), -1, g1() : MATH ADD g1(), 1, g1() : MATH C_MUL g1(), h(), g1()
MATH C_MUL d1(), g1(), d1()
' each weight and bias moved against its share of the error
MATH V_OUTER h(), d2(), dw2() : MATH SCALE dw2(), -rate, dw2() : MATH C_ADD w2(), dw2(), w2()
MATH V_OUTER x(), d1(), dw1() : MATH SCALE dw1(), -rate, dw1() : MATH C_ADD w1(), dw1(), w1()
MATH SCALE d2(), -rate, d2() : MATH C_ADD b2(), d2(), b2()
MATH SCALE d1(), -rate, d1() : MATH C_ADD b1(), d1(), b1()
```

w2t() is dimensioned the other way round from w2(), and dw1() and dw2() the same way as w1() and w2().

nn_xor.bas, in the nn folder, trains a network with 2 inputs, 4 hidden units and 1 output to give XOR: 1 when exactly one of its inputs is 1. While it learns it shows its answer for every input between 0 and 1 as a coloured square, and its error falling. Its 1,500 rounds of the four examples take about 7 seconds, drawing included.

## Convolution and Pooling

A network that looks at pictures usually starts with convolution layers: each output is a small square of the picture weighted by a kernel, the same kernel all over the picture, so the layer finds the same feature wherever it is. A pooling layer then keeps the largest of each small square, which makes the picture smaller.

```
DIM img(27, 27), k(2, 2), f(25, 25), p(12, 12)
MATH CONV2D img(), k(), f()          ' a 3 x 3 kernel over a 28 x 28 picture: 26 x 26
MATH ADD f(), bias, f()              ' the bias, one number, added to every element
MATH CLAMP f(), 0, 1E300, f()        ' ReLU
MATH POOL f(), 2, p()                ' the largest of each 2 x 2 square: 13 x 13
```

A layer with several input and output channels has a kernel for each pair: an output channel is the sum of the CONV2D of each input channel with its kernel, added with MATH C_ADD. MATH CONV2D of a 28 by 28 array with a 3 by 3 kernel takes 0.24 mS.

## Trained Models: the NN Command

Larger networks, and networks trained with the usual tools on a PC, are run by the NN command. Its engine is TinyMaix, a small library for running neural networks on microcontrollers, in the module A:/nn/nn.mod, which NN loads from the card when a program first uses it. It runs TinyMaix's INT8 models (.tmdl files): networks with convolution, depthwise convolution, pooling and fully connected layers, up to the size of MobileNet, with their numbers held in eight bits.

```
DIM INTEGER w, h, c, n, best
DIM pr
NN OPEN "A:/nn/models/mbnet128.tmdl"   ' MobileNet: 1,000 kinds of object
NN INFO w, h, c, n                     ' 128 x 128 x 3 in, 1,000 out
DIM p(n - 1)
NN RUN PICTURE "A:/photos/cat.jpg", p()
pr = MATH(MAX p(), best)              ' the largest output, and its index
PRINT "class"; best; ", probability"; pr
NN CLOSE
```

NN RUN takes its input from an array, from an area of the screen or from a JPEG or PNG file, which it scales to the size the model takes. The models in the nn folder of the programs zip, with the times NN RUN takes on a Generation 3:

{widths: 22,40,18,20}
| Model | What it does | Input | Time |
|---|---|---|---|
| mnist | Names a handwritten digit | 28 x 28 grey | 0.3 mS |
| cifar10 | Names one of ten kinds of object: an aeroplane, a car, a bird, a cat, a deer, a dog, a frog, a horse, a ship or a lorry | 32 x 32 colour | 23 mS |
| vww96 | Says whether there is a person in the picture | 96 x 96 colour | 71 mS |
| mbnet128 | Names one of the 1,000 kinds of object of ImageNet (labels in mbnet128.txt) | 128 x 128 colour | 106 mS |

A picture takes longer than an array: decoding a 224 by 224 JPEG and scaling it adds about 140 mS, and a large JPEG is decoded at a half, a quarter or an eighth of its size first (1024 by 1024 in about 0.8 seconds).

NN OPEN takes as much of the heap as the model needs: about 70 KB for mnist and 650 KB for mbnet128. A Generation 1 has room for all of them.

The firmware passes the rest of each NN command to the module, as USER does to a USER module, so a program can also have a USER module of its own and an SQL database open at the same time.

To use a network of your own, train it with Keras (TensorFlow 2.14 or earlier), convert it to an INT8 .tflite file with some of its inputs as samples, and convert that to a .tmdl file with TinyMaix's tool tflite2tmdl. TinyMaix's documentation (github.com/sipeed/TinyMaix) describes both steps.
