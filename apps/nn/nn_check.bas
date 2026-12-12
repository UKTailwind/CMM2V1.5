' nn_check.bas - the NN command (docs/Neural_Net_Plan.md, layer 3, stage B) checked on the board.
'
' Needs A:/nn/nn.mod, the models folder made by make.py --ref in A:/nn/models, the pictures make.py writes to out/pics
' in A:/nn/pics, and the SDK's pro-forma USER module as A:/nn/proforma.mod. It runs each kind of input (an array, a
' picture, the screen) and compares the outputs with the PC's where the input is the same bytes, and the answers where
' it is not. The screen is left in MODE 1,8 at the end.
Option Explicit
Option Base 0
Dim integer tests, pass, w, h, c, n, best, i, h0, h1
Dim t, d
Dim M$ = "A:/nn/models/", P$ = "A:/nn/pics/"

' ---- before NN OPEN ----------------------------------------------------------------------------------------------
Dim y0(9)
On Error Skip 1
NN RUN y0(), y0()
CheckS "NN RUN before NN OPEN", MM.ErrMsg$, "NN OPEN first"
On Error Skip 1
NN OPEN "A:/nn/nn_check.bas"
CheckS "NN OPEN of a file that is not a model", MM.ErrMsg$, "A:/nn/nn_check.bas is not a TinyMaix model"

' ---- MNIST: an array, and a grey PNG of the same bytes -------------------------------------------------------------
h0 = MM.Info(Heap)
NN OPEN M$ + "mnist.tmdl"
Print "nn_check: the module and MNIST take"; (h0 - MM.Info(Heap)) \ 1024; " KB of the heap"
NN INFO w, h, c, n
Check "NN INFO: 28 x 28 x 1, 10 outputs", w * 1000000 + h * 10000 + c * 100 + n, 28280110
Dim x1(w * h * c - 1), y1(n - 1), r1(n - 1)
NN READ M$ + "mnist_2.raw", x1(), BYTE
Math Scale x1(), 1 / 255, x1()
NN RUN x1(), y1()
NN READ M$ + "mnist_2.ref", r1(), DOUBLE
Same "MNIST from an array: the PC's outputs", y1(), r1()
NN RUN PICTURE P$ + "mnist2.png", y1()
Same "MNIST from a grey PNG of the same bytes: the PC's outputs", y1(), r1()

' ---- MobileNet: a larger model, so the module is loaded again with more heap ---------------------------------------
h1 = MM.Info(Heap)
NN OPEN M$ + "mbnet128.tmdl"
Print "nn_check: the module loaded again for MobileNet takes"; (h1 - MM.Info(Heap)) \ 1024; " KB more of the heap"
NN INFO w, h, c, n
Dim x2(w * h * c - 1), y2(n - 1), r2(n - 1)
NN READ M$ + "mbnet128_tiger.raw", x2(), BYTE
Math Scale x2(), 1 / 255, x2()
NN RUN x2(), y2()
NN READ M$ + "mbnet128_tiger.ref", r2(), DOUBLE
Same "MobileNet from an array: the PC's outputs", y2(), r2()
t = Timer : NN RUN PICTURE P$ + "tiger128.png", y2() : t = Timer - t
Same "MobileNet from a PNG of the same bytes: the PC's outputs", y2(), r2()
Print "nn_check: RUN PICTURE of a 128 x 128 PNG took"; Int(t); " ms"
t = Timer : NN RUN PICTURE P$ + "tiger224.jpg", y2() : t = Timer - t
Answer "a 224 x 224 JPEG of the tiger, scaled down: tiger", y2(), 292
Print "nn_check: RUN PICTURE of a 224 x 224 JPEG took"; Int(t); " ms"
t = Timer : NN RUN PICTURE P$ + "tiger1k.jpg", y2() : t = Timer - t
Answer "a 1024 x 1024 JPEG, decoded at an eighth: tiger", y2(), 292
Print "nn_check: RUN PICTURE of a 1024 x 1024 JPEG took"; Int(t); " ms"
NN TIME t
Check "NN TIME gives the network's time", t > 50 And t < 300, 1

' ---- the screen ----------------------------------------------------------------------------------------------------
Mode 1, 16
CLS
Load Png P$ + "tiger128.png", 0, 0
NN RUN SCREEN 0, 0, 128, 128, y2()
Answer "the PNG on a screen of 16-bit colour: tiger", y2(), 292
Diff "  the largest difference from the PC's outputs", y2(), r2()
Load Jpg P$ + "tiger224.jpg", 200, 0
NN RUN SCREEN 200, 0, 224, 224, y2()
Answer "the 224 x 224 JPEG on the screen, scaled down: tiger", y2(), 292
Mode 1, 8
Load Png P$ + "tiger128.png", 0, 0
NN RUN SCREEN 0, 0, 128, 128, y2()
Answer "the PNG on a screen of 256 colours: tiger", y2(), 292
Diff "  the largest difference from the PC's outputs", y2(), r2()
On Error Skip 1
NN RUN SCREEN 700, 0, 200, 200, y2()
Check "an area past the screen's edge: no error (that part reads as black, as BLIT READ's)", MM.Errno, 0

' ---- person detection: smaller, so the module stays as it is -------------------------------------------------------
h = MM.Info(Heap)
NN OPEN M$ + "vww96.tmdl"
Check "a smaller model after a larger: the module not loaded again (the heap within 4 KB)", Abs(MM.Info(Heap) - h) < 4096, 1
Dim y3(1), r3(1)
NN RUN PICTURE P$ + "vww0389.jpg", y3()
Answer "photo 0389 (as JPEG): a person", y3(), 1
NN RUN PICTURE P$ + "vww2992.jpg", y3()
Answer "photo 2992: a person", y3(), 1
NN RUN PICTURE P$ + "vww0250.jpg", y3()
Answer "photo 0250: no person", y3(), 0
On Error Skip 1
NN RUN PICTURE "A:/nn/nn_check.bas", y3()
CheckS "RUN PICTURE of a file that is not a picture", MM.ErrMsg$, "A:/nn/nn_check.bas is neither a JPEG nor a PNG"

' ---- a USER module beside NN ---------------------------------------------------------------------------------------
USER LOAD "A:/nn/proforma"
Check "a USER module loaded beside NN: USER(ADD 2, 3)", USER(ADD 2, 3), 5
NN RUN PICTURE P$ + "vww0389.jpg", y3()
Answer "and NN still runs: a person", y3(), 1
USER CLOSE
NN RUN PICTURE P$ + "vww0250.jpg", y3()
Answer "USER CLOSE leaves NN: no person", y3(), 0

' ---- NN CLOSE -------------------------------------------------------------------------------------------------------
h1 = MM.Info(Heap)
NN CLOSE
On Error Skip 1
NN RUN y3(), y3()
CheckS "NN CLOSE: the module gone", MM.ErrMsg$, "NN OPEN first"
Print "nn_check: NN CLOSE gave back"; (MM.Info(Heap) - h1) \ 1024; " KB of the heap"

Print "nn_check:"; pass; " of"; tests; " passed"
End

Sub Check(n$, got, want)
  tests = tests + 1
  If got = want Then
    pass = pass + 1 : Print "ok  "; n$
  Else
    Print "FAIL "; n$; " got"; got; " want"; want
  EndIf
End Sub

Sub CheckS(n$, got$, want$)
  tests = tests + 1
  If got$ = want$ Then
    pass = pass + 1 : Print "ok  "; n$
  Else
    Print "FAIL "; n$; " got "; got$; " want "; want$
  EndIf
End Sub

' the outputs the same as the PC's, to the bit
Sub Same(n$, a(), b())
  Local integer i, k
  For i = 0 To Bound(a()) : k = k + (a(i) <> b(i)) : Next
  Check n$, k, 0
End Sub

' the largest output's index
Sub Answer(n$, a(), want%)
  Local integer k
  Local m
  m = Math(Max a(), k)
  Check n$ + " (p" + Str$(m, 1, 2) + ")", k, want%
End Sub

Sub Diff(n$, a(), b())
  Local integer i
  Local m
  For i = 0 To Bound(a()) : m = Max(m, Abs(a(i) - b(i))) : Next
  Print n$; m
End Sub
