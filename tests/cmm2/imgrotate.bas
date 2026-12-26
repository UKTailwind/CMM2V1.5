' imgrotate.bas - IMAGE ROTATE keeps the last row and column, and every colour in a quarter turn (issue #25)
Option Explicit
Option Default Integer
Dim tests, pass
Try 60, 60, "60 x 60"
Try 61, 61, "61 x 61"
Try 48, 31, "48 x 31"
Print pass; " of"; tests; " passed"
End

Sub Try w, h, what$
  Local x, y, a, n, sx, sy
  Cls
  For y = 0 To h - 1 : For x = 0 To w - 1                       ' (a colour of its own to each neighbour)
    Pixel x, y, RGB(((x * 7 + y * 3) And 7) * 36, ((x * 5 + y) And 7) * 36, ((x + y * 3) And 3) * 85)
  Next : Next
  For a = 0 To 270 Step 90
    If w <> h And (a = 90 Or a = 270) Then Continue For       ' (those turn a rectangle out of its own frame)
    Image Rotate 0, 0, w, h, 200, 0, a
    n = 0
    For y = 0 To h - 1 : For x = 0 To w - 1
      Select Case a
        Case 0   : sx = x : sy = y
        Case 90  : sx = y : sy = h - 1 - x
        Case 180 : sx = w - 1 - x : sy = h - 1 - y
        Case 270 : sx = w - 1 - y : sy = x
      End Select
      If Pixel(200 + x, y) <> Pixel(sx, sy) Then n = n + 1
    Next : Next
    Check what$ + " turned" + Str$(a, 4) + ": pixels wrong", n, 0
  Next
End Sub

Sub Check what$, got, want
  tests = tests + 1
  If got = want Then pass = pass + 1
  Print what$; got; Choice(got = want, "", "  WRONG")
End Sub
