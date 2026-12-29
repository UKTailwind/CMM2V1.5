' ttfgui.bas: GUI controls made with a TrueType font current, to look at: gui.png in A:/ttf
Option Explicit
Option Default None
Dim string m$(1)
CLS
LOAD FONT "DejaVuSans", 10, 24
LOAD FONT "DejaVuSerif", 11, 36
Colour RGB(white), RGB(black)
Font 11
GUI caption #1, "Kitchen", 20, 10, "LT", RGB(yellow), RGB(black)
Font 10
GUI frame #2, "Lights", 20, 70, 340, 190, RGB(cyan)
GUI switch #3, "ON|OFF", 40, 100, 140, 50, RGB(white), RGB(brown)
GUI checkbox #4, "Follow the sun", 40, 190, 34, RGB(green)
GUI button #5, "Press", 210, 100, 130, 50, RGB(white), RGB(blue)
GUI displaybox #6, 400, 80, 300, 40, RGB(white), RGB(gray)
CtrlVal(#6) = "21.5" + Chr$(176) + "C, warm"
GUI radio #7, "Warm", 420, 160, 16, RGB(orange)
GUI radio #8, "Cold", 420, 210, 16, RGB(orange)
GUI numberbox #9, 400, 260, 160, 40, RGB(white), RGB(gray)
CtrlVal(#9) = 42
CtrlVal(#3) = 1
CtrlVal(#4) = 1
CtrlVal(#7) = 1
Pause 300
Save png "A:/ttf/gui.png"
Print "DONE"
