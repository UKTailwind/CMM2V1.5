' nnbase1.bas - MATH V_OUTER, CONV2D, POOL and SOFTMAX under OPTION BASE 1: the shapes counted from 1.
Option Explicit
Option Base 1
Dim integer tests, pass, i, j

Dim va(3) = (1, 2, 3), vb(2) = (4, 5), vo(3,2)
Math V_Outer va(), vb(), vo()
Check "V_OUTER: vo(3,2) = va(3) * vb(2)", vo(3,2), 15
Check "vo(1,1)", vo(1,1), 4

Dim im(4,4), k2(2,2) = (1, 1, 1, 1), co(3,3), po(2,2)
For j = 1 To 4 : For i = 1 To 4 : im(i,j) = i + 4 * (j - 1) : Next : Next
Math Conv2D im(), k2(), co()
Check "CONV2D: co(1,1)", co(1,1), 14
Check "co(3,3)", co(3,3), 54
Math Pool im(), 2, po()
Check "POOL: po(2,2)", po(2,2), 16

Dim sm(3) = (1, 2, 3), sp(3)
Math Softmax sm(), sp()
CheckF "SOFTMAX: sp(3)", sp(3), 0.665240955774822

Dim one(1) = (0), s1(1)
Math Sigmoid one(), s1()
CheckF "SIGMOID of a one-element array", s1(1), 0.5

Print "nnbase1:"; pass; " of"; tests; " passed"
End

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
  tests = tests + 1
  If Abs(got - want) <= 1e-9 * Max(1, Abs(want)) Then
    pass = pass + 1
    Print "ok  "; n$
  Else
    Print "FAIL "; n$; " got"; got; " want"; want
  EndIf
End Sub
