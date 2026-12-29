' ttfdemo.bas: TrueType fonts on the Colour Maximite 2 (MMBasic 8.00.00RC8 or later)
' A key goes on to the next page. RUN "ttfdemo.bas", save saves each page as a PNG file instead of waiting
Option Explicit
Option Default None
Option Escape                                   ' in strings \176 is CHR$(176), a degree sign, and \q a quote
Mode 1, 16
Const SANS = 10, BOLD = 11, MONO = 12, SERIF = 13
Dim integer W = MM.HRes, H = MM.VRes, saving, shot
Dim integer NAVY = RGB(16, 24, 56), PALE = RGB(205, 215, 240), GOLD_ = RGB(255, 200, 80), SKY = RGB(110, 190, 255)
saving = LCase$(MM.CmdLine$) = "save"
If saving Then
  Pause 5000
EndIf

' the letters' shapes come from the file: DejaVuSansMono's are all of one width, the others' each have their own
LOAD FONT "DejaVuSans", SANS, 20
LOAD FONT "DejaVuSans-Bold", BOLD, 20
LOAD FONT "DejaVuSansMono", MONO, 20
LOAD FONT "DejaVuSerif", SERIF, 20

title_page
sizes_page
widths_page
words_page
weather_page
CLS
End

' ---------------------------------------------------------------- letters over a picture
Sub title_page
  Local integer i, y, x
  Local float f
  For y = 0 To H - 1
    f = y / H
    i = Val(Mid$("0426", (y And 3) + 1, 1))     ' (a 16-bit mode has 32 steps of red and of blue: rows in fours hide them)
    Line 0, y, W, y, 1, RGB(20 + 225 * f ^ 1.3 + i, 20 + 130 * f ^ 1.8 + i / 2, 80 + 40 * Sin(Pi * f) + i)
  Next
  For i = 1 To 120
    Pixel Int(Rnd * W), Int(Rnd * H / 3), RGB(255, 255, 220)
  Next
  Circle 600, 430, 60, 0, 1, RGB(255, 235, 150), RGB(255, 235, 150)
  For x = 0 To W - 1
    y = 430 + 45 * Sin(x / 90) + 20 * Sin(x / 37)
    Line x, y, x, H, 1, RGB(60, 30, 70)
    y = 490 + 35 * Sin(x / 120 + 2) + 12 * Sin(x / 29)
    Line x, y, x, H, 1, RGB(25, 14, 40)
  Next
  ' a colour of -1 for the background: only the letters, their edges mixed with what is there
  Text W / 2 + 4, 154, "Colour Maximite 2", "CM", SERIF, 88, RGB(black), -1
  Text W / 2, 150, "Colour Maximite 2", "CM", SERIF, 88, RGB(white), -1
  Text W / 2, 240, "TrueType fonts in MMBasic", "CM", SANS, 40, GOLD_, -1
  Text W / 2, 560, "TEXT 400,150,t$,\qCM\q,\qDejaVuSerif\q,88,RGB(white),-1", "CM", MONO, 22, PALE, -1
  done "title"
End Sub

' ---------------------------------------------------------------- one file, any size
Sub sizes_page
  Local integer y = 84, i, s(7) = (12, 14, 16, 20, 26, 34, 46, 60)
  heading "One file, any size"
  For i = 0 To 7
    Text 30, y, "Maximite " + Str$(s(i)), "LT", SANS, s(i), PALE, NAVY
    Inc y, s(i) + 6
  Next
  y = 90
  face "DejaVu Sans", SANS, y
  face "DejaVu Sans Bold", BOLD, y
  face "DejaVu Serif", SERIF, y
  face "DejaVu Sans Mono", MONO, y
  Text 440, y + 6, "built in fonts 4, 2 and 3:", "LT", SANS, 16, SKY, NAVY
  Text 440, y + 32, "Hamburgefonts 123", "LT", 4, 1, PALE, NAVY
  Text 440, y + 54, "Hamburgefonts 123", "LT", 2, 1, PALE, NAVY
  Text 440, y + 80, "Hamburgefonts 123", "LT", 3, 1, PALE, NAVY
  Text W / 2, 530, "Any size to 250", "CM", BOLD, 100, GOLD_, NAVY
  done "sizes"
End Sub

Sub face what$, f As integer, y As integer
  Text 440, y, what$, "LT", SANS, 16, SKY, NAVY
  Text 440, y + 20, "Hamburgefonts 123", "LT", f, 36, RGB(white), NAVY
  Inc y, 70
End Sub

' ---------------------------------------------------------------- FONT and PRINT, each letter its own width and all the same
Sub widths_page
  heading "FONT and PRINT"
  RBox 20, 80, 370, 440, 12, SKY, RGB(24, 36, 84)
  RBox 410, 80, 370, 440, 12, SKY, RGB(24, 36, 84)
  Text 40, 94, "Letters of their own widths", "LT", BOLD, 20, GOLD_, -1
  Text 40, 120, "LOAD FONT \qDejaVuSans\q, 10", "LT", MONO, 16, SKY, -1
  Text 430, 94, "All of one width", "LT", BOLD, 20, GOLD_, -1
  Text 430, 120, "LOAD FONT \qDejaVuSansMono\q, 12", "LT", MONO, 16, SKY, -1
  lines 40, SANS
  lines 430, MONO
  Font 1
  Colour RGB(white), RGB(black)
  Text W / 2, 550, "FONT 10, 22 and PRINT: the file that is loaded decides", "CM", SANS, 22, PALE, NAVY
  done "widths"
End Sub

Sub lines x As integer, f As integer
  Local integer i, c = RGB(24, 36, 84)
  Font f, 22
  Colour RGB(white), c
  Print @(x, 160) "iiiiiiiiii"
  Print @(x, 186) "MMMMMMMMMM"
  Print @(x, 212) "AVATAR To We"
  Print @(x, 238) "0123456789"
  Print @(x, 264) "1111111111"
  Colour GOLD_, c
  For i = 1 To 5
    Print @(x, 290 + 26 * i) "FOR i = 1 TO"; 10 ^ i
  Next
  Colour SKY, c
  Print @(x, 460) "Cr\232me br\251l\233e, 5 \128 \150 \147ok\148"
End Sub

' ---------------------------------------------------------------- MM.INFO(TEXT FIT ...)
Sub words_page
  Local string t$
  heading "Words that fit"
  t$ = "MM.INFO(TEXT FIT t$, pixels, font, size) says how many characters of a string go into a width, up to the end of"
  t$ = t$ + " a word. With it a program sets a paragraph in a few lines, whatever the font and its size are."
  RBox 20, 80, 360, 300, 12, GOLD_, RGB(250, 244, 228)
  para t$, 40, 96, 320, SERIF, 26, RGB(40, 24, 10)
  RBox 400, 80, 380, 190, 12, SKY, RGB(24, 36, 84)
  para t$, 416, 96, 348, SANS, 21, PALE
  RBox 400, 285, 380, 95, 12, SKY, RGB(24, 36, 84)
  para t$, 416, 296, 348, BOLD, 14, PALE
  RBox 20, 400, 760, 180, 12, RGB(90, 200, 120), RGB(10, 30, 16)
  Text 40, 412, "Do While t$ <> \q\q", "LT", MONO, 20, RGB(140, 255, 160), -1
  Text 40, 438, "  n = MM.Info(text fit t$, width, f, size)", "LT", MONO, 20, RGB(140, 255, 160), -1
  Text 40, 464, "  Text x, y, Left$(t$, n), \qLT\q, f, size, c, -1", "LT", MONO, 20, RGB(140, 255, 160), -1
  Text 40, 490, "  t$ = Mid$(t$, n + 1)", "LT", MONO, 20, RGB(140, 255, 160), -1
  Text 40, 516, "  Inc y, size", "LT", MONO, 20, RGB(140, 255, 160), -1
  Text 40, 542, "Loop", "LT", MONO, 20, RGB(140, 255, 160), -1
  done "words"
End Sub

Sub para s$, x As integer, y0 As integer, across As integer, f As integer, size As integer, c As integer
  Local string t$ = s$
  Local integer n, y = y0
  Do While t$ <> ""
    n = MM.Info(text fit t$, across, f, size)
    Text x, y, Left$(t$, n), "LT", f, size, c, -1
    t$ = Mid$(t$, n + 1)
    Inc y, size
  Loop
End Sub

' ---------------------------------------------------------------- all of it together
Sub weather_page
  Local integer i, x, y, x0, y0, c = RGB(24, 36, 84)
  Local float v(12) = (12, 11, 10.5, 11, 13, 16, 19, 21.5, 22, 21, 18.5, 15.5, 13.5)
  heading "Z\252rich, today"
  RBox 20, 80, 300, 220, 14, SKY, c
  Text 176, 150, "21.5\176", "CM", BOLD, 90, RGB(white), -1
  Text 170, 220, "feels like 23\176", "CM", SANS, 24, GOLD_, -1
  Text 170, 262, "Sunny spells", "CM", SERIF, 32, PALE, -1
  RBox 340, 80, 440, 220, 14, SKY, c
  row 96, "Wind", "14 km/h", "SW"
  row 146, "Humidity", "58 %", "falling"
  row 196, "Pressure", "1021 hPa", "steady"
  row 246, "Coffee", "4.50 \128", "always"
  RBox 20, 320, 760, 260, 14, SKY, c
  ' the chart, its scale's name turned
  Text 34, 450, "temperature, \176C", "LMU", SANS, 18, GOLD_, -1
  For i = 0 To 3
    y = 540 - (10 + i * 5 - 8) * 12
    Line 100, y, 760, y, 1, RGB(60, 80, 140)
    Text 92, y, Str$(10 + i * 5), "RM", SANS, 16, PALE, -1
  Next
  For i = 0 To 12
    x = 110 + i * 53
    y = 540 - (v(i) - 8) * 12
    If i > 0 Then
      Line x0, y0, x, y, 3, GOLD_
    EndIf
    Text x, 548, Str$(i * 2, 2, 0, "0") + ":00", "CT", SANS, 15, PALE, -1
    x0 = x
    y0 = y
  Next
  For i = 0 To 12
    Circle 110 + i * 53, 540 - (v(i) - 8) * 12, 5, 1, 1, RGB(white), RGB(230, 90, 60)
  Next
  done "weather"
End Sub

Sub row y As integer, a$, b$, c$
  Text 360, y + 20, a$, "LM", SANS, 26, PALE, -1
  Text 640, y + 20, b$, "RM", BOLD, 30, RGB(white), -1
  Text 764, y + 20, c$, "RM", SANS, 20, SKY, -1
End Sub

' ---------------------------------------------------------------- each page's beginning and end
Sub heading s$
  CLS NAVY
  Text W / 2, 38, s$, "CM", SERIF, 52, RGB(white), NAVY
End Sub

Sub done s$
  If saving Then
    Inc shot
    Save png "A:/ttf/demo" + Str$(shot) + "_" + s$ + ".png"
  Else
    Do While Inkey$ = "" : Loop
  EndIf
End Sub
