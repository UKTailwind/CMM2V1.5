' turns.bas: where TEXT puts its box, for every alignment and turn, in a built in font and in a TrueType one: the same places
Option Explicit
Option Default None
Dim integer b(3), c(3), h, v, t, bad, n
Dim string al$, d$ = "NVIUD"
LOAD FONT "DejaVuSansMono", 9, 20
Const S$ = "Mix7"
For t = 1 To 5
  For v = 1 To 3
    For h = 1 To 3
      al$ = Mid$("LCR", h, 1) + Mid$("TMB", v, 1) + Mid$(d$, t, 1)
      CLS
      Text 200, 200, S$, al$, 2, 1, RGB(white), RGB(blue)
      where b()
      CLS
      Text 200, 200, S$, al$, 9, 20, RGB(white), RGB(blue)
      where c()
      Inc n
      ' (their letters are not of one width: how much of the box is on either side of the place is what is compared)
      If Abs(part(b(0), b(2)) - part(c(0), c(2))) > 0.07 Or Abs(part(b(1), b(3)) - part(c(1), c(3))) > 0.07 Then
        Inc bad
        Print "WRONG: "; al$; " built in "; b(0); b(1); b(2); b(3); "  TrueType "; c(0); c(1); c(2); c(3)
      EndIf
    Next
  Next
Next
CLS
Print "MODE "; Str$(MM.Info(mode)); ": "; n - bad; " right,"; bad; " wrong"
Print "DONE"

Function part(lo As integer, hi As integer) As float
  part = (200 - lo) / (hi - lo + 1)
End Function

Sub where e() As integer
  Local integer i, j
  e(0) = 999
  e(1) = 999
  e(2) = 0
  e(3) = 0
  For j = 150 To 250
    For i = 150 To 250
      If Pixel(i, j) And &hFFFFFF Then
        e(0) = Min(e(0), i)
        e(1) = Min(e(1), j)
        e(2) = Max(e(2), i)
        e(3) = Max(e(3), j)
      EndIf
    Next
  Next
End Sub
