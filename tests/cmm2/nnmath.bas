' nnmath.bas - MATH SIGMOID, TANH, SOFTMAX, V_OUTER, CONV2D and POOL (docs/Neural_Net_Plan.md, layer 2), and a
' network that learns XOR with them. The XOR outputs are from tests/cmm2/nnmath_xor.py, the same steps in Python.
Option Explicit
Type TP
  x As FLOAT
  y As FLOAT
End Type
Dim integer tests, pass, i, j, ep, s
Dim float x, rate

' ---- SIGMOID --------------------------------------------------------------------------------------------------
Dim a(4) = (0, 2, -2, 800, -800), b(4)
Math Sigmoid a(), b()
CheckF "SIGMOID of 0", b(0), 0.5
CheckF "of 2", b(1), 0.880797077977882
CheckF "of -2", b(2), 0.119202922022118
CheckF "of 800 is 1", b(3), 1
CheckF "of -800 is 0 (e^800 is infinite, with no error)", b(4), 0
Math Sigmoid a(), a()
CheckF "in place", a(1), 0.880797077977882
Dim m2(1,1) = (0, 2, -2, 0), m2o(1,1)
Math Sigmoid m2(), m2o()
CheckF "a 2D array, element by element", m2o(1,0), 0.880797077977882
Dim float c3(3)
On Error Skip 1
Math Sigmoid a(), c3()
CheckS "the counts must match", ErrText$(), "Array size mismatch"
Dim k%(4)
On Error Skip 1
Math Sigmoid k%(), b()
CheckS "an integer array is refused", ErrText$(), "Argument 1 must be a floating point array"
On Error Skip 1
Math Sigmoid a()
CheckS "two arrays are needed", ErrText$(), "Argument count"

' ---- TANH -----------------------------------------------------------------------------------------------------
Dim t(1) = (0.5, -1), t2(1)
Math Tanh t(), t2()
CheckF "TANH of 0.5", t2(0), 0.46211715726001
CheckF "of -1", t2(1), -0.761594155955765
CheckF "MATH(TANH x) for one number is as it was", Math(Tanh 0.5), 0.46211715726001

' ---- SOFTMAX --------------------------------------------------------------------------------------------------
Dim sm(2) = (1, 2, 3), sp(2)
Math Softmax sm(), sp()
CheckF "SOFTMAX of 1, 2, 3", sp(0), 0.09003057317038
CheckF "", sp(1), 0.244728471054798
CheckF "", sp(2), 0.665240955774822
CheckF "adds up to 1", sp(0) + sp(1) + sp(2), 1
Dim big(2) = (1000, 1001, 1002)
Math Softmax big(), big()
CheckF "of 1000, 1001, 1002, in place: the same, with no overflow", big(2), 0.665240955774822

' ---- V_OUTER --------------------------------------------------------------------------------------------------
Dim va(2) = (1, 2, 3), vb(1) = (4, 5), vo(2,1)
Math V_Outer va(), vb(), vo()
Check "V_OUTER: out(i, j) = a(i) * b(j)", vo(0,0), 4
Check "", vo(1,0), 8
Check "", vo(2,1), 15
Dim vbad(1,2)
On Error Skip 1
Math V_Outer va(), vb(), vbad()
CheckS "out() must be (a's elements, b's elements)", ErrText$(), "Array size mismatch"
On Error Skip 1
Math V_Outer vo(), vb(), vbad()
CheckS "a() must be 1D", ErrText$(), "Argument 1 must be a 1D floating point array"
Dim p(2) As TP
For i = 0 To 2 : p(i).x = i + 1 : p(i).y = 10 * (i + 1) : Next
Math V_Outer p().y, vb(), vo()
Check "a member of an array of structures: p().y", vo(2,1), 150

' ---- CONV2D ---------------------------------------------------------------------------------------------------
Dim im(3,3), k2(1,1) = (1, 1, 1, 1), co(2,2), co2(1,1)
For j = 0 To 3 : For i = 0 To 3 : im(i,j) = i + 4 * j + 1 : Next : Next
Math Conv2D im(), k2(), co()
Check "CONV2D with a 2x2 kernel of ones: the top left square", co(0,0), 14
Check "the bottom right", co(2,2), 54
Math Conv2D im(), k2(), co2(), 2
Check "stride 2: out() is 2 x 2", co2(1,1), 54
Check "", co2(1,0), 3 + 4 + 7 + 8
Dim kr(1,1) = (0, 1, 0, 0)
Math Conv2D im(), kr(), co()
Check "the kernel is not turned round: k(1,0) takes in(x+1, y)", co(0,0), 2
Check "", co(2,1), im(3,1)
On Error Skip 1
Math Conv2D im(), k2(), co2()
CheckS "out() must be the right size", ErrText$(), "Array size mismatch"
Dim kbig(4,1)
On Error Skip 1
Math Conv2D im(), kbig(), co()
CheckS "a kernel wider than the array", ErrText$(), "Kernel larger than the array"
Dim i3(2,2)
On Error Skip 1
Math Conv2D i3(), k2(), k2()
CheckS "out() cannot be the kernel", ErrText$(), "Destination array same as source"
On Error Skip 1
Math Conv2D im(), k2(), co(), 0
CheckS "stride 0", ErrText$(), "0 is invalid (valid is 1 to 65535)"

' ---- POOL -----------------------------------------------------------------------------------------------------
Dim po(1,1)
Math Pool im(), 2, po()
Check "POOL: the largest of each 2x2 square", po(0,0), 6
Check "", po(1,0), 8
Check "", po(1,1), 16
Math Pool im(), 2, po(), Average
CheckF "AVERAGE", po(0,0), 3.5
CheckF "", po(1,1), 13.5
Math Pool im(), 2, po(), Max
Check "MAX is the default, named", po(1,1), 16
Dim i5(4,4), p5(1,1)
For j = 0 To 4 : For i = 0 To 4 : i5(i,j) = i + 5 * j : Next : Next
Math Pool i5(), 2, p5()
Check "a 5x5 array: the last row and column are left over", p5(1,1), 18
On Error Skip 1
Math Pool im(), 5, po()
CheckS "a square larger than the array", ErrText$(), "5 is invalid (valid is 1 to 4)"
On Error Skip 1
Math Pool im(), 2, po(), Median
CheckS "only MAX or AVERAGE", ErrText$(), "Invalid syntax"

' ---- a network that learns XOR: 2 inputs, 4 hidden, 1 output, sigmoid, 1000 rounds ----------------------------
Dim xs(1,3) = (0,0, 0,1, 1,0, 1,1), ts(3) = (0,1,1,0)
Dim w1(1,3), b1(3), w2(3,0), b2(0), w2t(0,3)
Dim xv(1), hv(3), yv(0), d2(0), d1(3), g1(3), g2(0), dw1(1,3), dw2(3,0), tv(0)
For i = 0 To 1 : For j = 0 To 3 : w1(i,j) = Sin((i * 4 + j + 1) * 1.7) : Next : Next
For j = 0 To 3 : w2(j,0) = Sin((j + 100) * 1.7) : Next
rate = 1
For ep = 1 To 1000
  For s = 0 To 3
    xv(0) = xs(0,s) : xv(1) = xs(1,s) : tv(0) = ts(s)
    Math V_Mult w1(), xv(), hv() : Math C_Add hv(), b1(), hv() : Math Sigmoid hv(), hv()
    Math V_Mult w2(), hv(), yv() : Math C_Add yv(), b2(), yv() : Math Sigmoid yv(), yv()
    ' the output's error times the sigmoid's slope, y * (1 - y)
    Math C_Sub yv(), tv(), d2()
    Math Scale yv(), -1, g2() : Math Add g2(), 1, g2() : Math C_Mul g2(), yv(), g2()
    Math C_Mul d2(), g2(), d2()
    ' the hidden layer's: the output's error back through w2, times h * (1 - h)
    Math M_Transpose w2(), w2t()
    Math V_Mult w2t(), d2(), d1()
    Math Scale hv(), -1, g1() : Math Add g1(), 1, g1() : Math C_Mul g1(), hv(), g1()
    Math C_Mul d1(), g1(), d1()
    ' the weights and the biases
    Math V_Outer hv(), d2(), dw2() : Math Scale dw2(), -rate, dw2() : Math C_Add w2(), dw2(), w2()
    Math V_Outer xv(), d1(), dw1() : Math Scale dw1(), -rate, dw1() : Math C_Add w1(), dw1(), w1()
    Math Scale d2(), -rate, d2() : Math C_Add b2(), d2(), b2()
    Math Scale d1(), -rate, d1() : Math C_Add b1(), d1(), b1()
  Next
Next
Dim xorwant(3) = (0.038624049273, 0.957238659483, 0.958049093232, 0.046073124921)
For s = 0 To 3
  xv(0) = xs(0,s) : xv(1) = xs(1,s)
  Math V_Mult w1(), xv(), hv() : Math C_Add hv(), b1(), hv() : Math Sigmoid hv(), hv()
  Math V_Mult w2(), hv(), yv() : Math C_Add yv(), b2(), yv() : Math Sigmoid yv(), yv()
  CheckT "XOR " + Str$(xs(0,s)) + Str$(xs(1,s)) + ": the trained output, as in Python", yv(0), xorwant(s), 1e-6
  Check "and on the right side of 0.5", yv(0) > 0.5, ts(s)
Next

Print "nnmath:"; pass; " of"; tests; " passed"
End

Function ErrText$()
  ErrText$ = MM.ErrMsg$
End Function

Sub Check(n$, got, want)
  tests = tests + 1
  If got = want Then
    pass = pass + 1
    Print "ok  "; n$
  Else
    Print "FAIL "; n$; " got"; got; " want"; want
  EndIf
End Sub

Sub CheckF(n$, got, want)
  CheckT n$, got, want, 1e-9 * Max(1, Abs(want))
End Sub

Sub CheckT(n$, got, want, tol)
  tests = tests + 1
  If Abs(got - want) <= tol Then
    pass = pass + 1
    Print "ok  "; n$
  Else
    Print "FAIL "; n$; " got"; got; " want"; want
  EndIf
End Sub

Sub CheckS(n$, got$, want$)
  tests = tests + 1
  If got$ = want$ Then
    pass = pass + 1
    Print "ok  "; n$
  Else
    Print "FAIL "; n$; " got "; got$; " want "; want$
  EndIf
End Sub
