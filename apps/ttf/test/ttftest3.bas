' ttftest3.bas: what is typed (INPUT, LINE INPUT), a control, a thread and OPTION Y_AXIS UP with TrueType fonts, to look at
Option Explicit
Option Default None
Dim string a$, b$
Dim integer n, y
CLS
LOAD FONT "DejaVuSerif", 8, 40
LOAD FONT "DejaVuSans", 9, 24
Font 8
Input "Your name"; a$
Print "Hello, "; a$; "!"
Font 9
Line Input "A line: ", b$
Print "It was: "; b$
Colour RGB(yellow), RGB(blue)
Print "Columns:", "one", "two", "three"
Print "", 1, 22, 333
Colour RGB(white), RGB(black)
Thread start 1, clock
Pause 300
Thread stop 1
Font 9
Text MM.HRes - 10, 10, "right", "RT", "DejaVuSerif", 60, RGB(cyan)
Text MM.HRes - 10, 100, "turned", "RTD", 8, , RGB(orange)
Option y_axis up
Text 500, 60, "y axis up", "LT", 9, 40, RGB(green), RGB(brown)
Text 500, 200, "built in", "LT", 3, 1, RGB(green), RGB(brown)
Print @(10, 160) "PRINT @ with it";
Print " and on"
Print "the next line"
y = MM.Info(vpos)
Option y_axis down
Print @(10, 330) "vpos was"; y
Save image "A:/ttf/t3.bmp"
Print "DONE"

Sub clock
  Local integer i
  For i = 1 To 5
    Text 10, 400, "thread" + Str$(i), "LT", 8, 40, RGB(magenta), RGB(black)
    Thread yield
  Next
End Sub
