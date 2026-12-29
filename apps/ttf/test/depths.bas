' depths.bas: the same words in each colour depth, saved as PNGs to be put side by side: d1.png, d4.png ... in A:/ttf
Option Explicit
Option Default None
Dim integer i, d(4) = (1, 4, 8, 12, 16), c
LOAD FONT "DejaVuSans", 10, 40
For i = 0 To 4
  Mode 1, d(i)
  Pause 5000                                            ' (the monitor locks on before anything is drawn)
  c = RGB(0, 0, 128)
  If d(i) < 8 Then
    c = RGB(blue)
  EndIf
  CLS c
  Text 6, 4, "Smooth", "LT", 10, 40, RGB(yellow), -1
  Text 6, 46, "small text, 16 pixels", "LT", 10, 16, RGB(white), -1
  Save png "A:/ttf/d" + Str$(d(i)) + ".png", 0, 0, 200, 68
Next
Print "DONE"
