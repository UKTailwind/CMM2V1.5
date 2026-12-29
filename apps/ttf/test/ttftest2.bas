' ttftest2.bas: TrueType fonts with the rest of MMBasic: pages, interrupts, scrolling, controls, little memory, speed
Option Explicit
Option Default None
Dim integer began = Timer
If MM.CmdLine$ <> "" Then
  Execute "MODE " + MM.CmdLine$
  Pause 5000                                            ' (the monitor locks on before anything is drawn)
  began = Timer
EndIf
Dim integer good, bad, i, j, w, h0, n, ticks, y
Dim float t, t2
Dim string s$, m$
Dim integer few = Val(Mid$(Str$(MM.Info(mode)), Instr(Str$(MM.Info(mode)), ".") + 1)) < 8     ' (1 and 4 bits: no FRAMEBUFFER this large)
LOAD FONT "DejaVuSans", 8, 40
LOAD FONT "DejaVuSansMono", 9, 16
w = MM.Info(text width "Page", 8)
' ---- another page ----
CLS
Page write 1
CLS
Text 100, 100, "Page", "LT", 8, , RGB(white), RGB(red)
is "drawn on page 1", few Or count(100, 100, w, 40) = w * 40, Str$(count(100, 100, w, 40))
Page write 0
is "and not on page 0", count(100, 100, w, 40) = 0, Str$(count(100, 100, w, 40))
' ---- a frame buffer larger than the screen ----
If Not few Then
  FRAMEBUFFER create 1000, 700
  FRAMEBUFFER write
  CLS
  Text 990, 690, "Page", "RB", 8, , RGB(white), RGB(red)
  is "in a frame buffer's corner", count(990 - w, 650, w, 40) = w * 40, Str$(count(990 - w, 650, w, 40))
  Page write 0
  FRAMEBUFFER close
EndIf
' ---- off the page ----
CLS
Text -20, -10, "Page", "LT", 8, , RGB(white), RGB(red)
Text MM.HRes - 10, MM.VRes - 10, "Page", "LT", 8, , RGB(white), RGB(red)
Text 5000, 5000, "Page", "LT", 8
Text -5000, -5000, "Page", "LT", 8
Text 400, -30, "Page", "LTU", 8
Text 400, MM.VRes, "Page", "LTD", 8
is "cut by the edges", few Or (count(0, 0, w - 20, 30) = (w - 20) * 30 And count(MM.HRes - 10, MM.VRes - 10, 10, 10) = 100), Str$(count(0, 0, w - 20, 30))
' ---- scrolling ----
CLS
Font 9
For i = 1 To 100
  Print "line"; i
Next
is "PRINT scrolls", MM.Info(vpos) <= MM.VRes - 16 And count(0, MM.Info(vpos) - 16, 80, 16) > 50, Str$(MM.Info(vpos))
' ---- a tick's own text in the middle of PRINT ----
CLS
SetTick 5, tick
t = Timer
Do While Timer - t < 1500
  Print @(0, 200) "Main text ";
  Print "goes on"
Loop
SetTick 0, tick
is "an interrupt's text between", ticks > 100 And MM.Info(font) = 9, Str$(ticks) + " " + Str$(MM.Info(font))
' ---- little memory ----
CLS
h0 = MM.Info(heap)
eat
is "back after it", h0 - MM.Info(heap) < 5000, Str$(h0 - MM.Info(heap))
is "and the fonts are there", MM.Info(text width "Page", 8) = w, ""
' ---- a font that is in use replaced, and one that fails ----
Font 9
LOAD FONT "DejaVuSansMono", 9, 32
is "replaced in use", MM.Info(fontheight) = 32, Str$(MM.Info(fontheight))
On error skip 1
LOAD FONT "A:/ttf/ttf.mod", 9
On error clear
is "kept when its file is no font", MM.Info(fontheight) = 32, Str$(MM.Info(fontheight))
' ---- speech with it ----
On error skip 1
Play tts "Hello"
m$ = MM.ErrMsg$
i = MM.Errno
On error clear
is "PLAY TTS with fonts loaded", i = 0, m$
Text 0, 300, "While it speaks", "LT", 8
Pause 1500
Play stop
is "both there", MM.Info(text width "Page", 8) = w, ""
' ---- speed ----
s$ = "The quick brown fox jumps over the lazy dog, 0123456789."
Font 9, 16
CLS
t = Timer
For i = 1 To 200
  Text 0, 100, s$, "LT", 9, 16
Next
t = (Timer - t) / 200
t2 = Timer
For i = 1 To 200
  Text 0, 100, s$, "LT", 4
Next
t2 = (Timer - t2) / 200
Print Str$(Len(s$)); " letters: TEXT "; Str$(t, 3, 2); " ms, a built in font's "; Str$(t2, 3, 2); " ms"
t = Timer
For i = 1 To 200
  Text 0, 100, s$, "LT", 9, 16, RGB(white), -1
Next
Print "over the page "; Str$((Timer - t) / 200, 3, 2); " ms"
t = Timer
For i = 1 To 200
  j = MM.Info(text width s$, 9)
Next
Print "TEXT WIDTH "; Str$((Timer - t) / 200, 3, 2); " ms"
Font 1
Print
Print "MODE "; Str$(MM.Info(mode)); ": "; good; " right,"; bad; " wrong"
Font 8
Print "DONE"
i = 1 / 0

Sub tick
  Inc ticks
  Text 300, 300 + (ticks Mod 4) * 40, Str$(ticks), "LT", 8, 32, RGB(yellow), RGB(blue)
End Sub

' most of the memory taken, then a font that does not go in
Sub eat
  Local integer big(Int((MM.Info(heap) - 400000) / 8)), e
  Local string m$
  On error skip 1
  LOAD FONT "DejaVuSans-Bold", 11
  m$ = MM.ErrMsg$
  e = MM.Errno
  On error clear
  is "a font too large for what is left", e <> 0, m$
  Print m$
End Sub

Sub is what$, ok As integer, v$
  If ok Then
    Inc good
  Else
    Inc bad
    Print
    Print "WRONG: "; what$; "  ["; v$; "]"
  EndIf
End Sub

' the pixels there that are not black
Function count(x0 As integer, y0 As integer, bw As integer, bh As integer) As integer
  Local integer i, j
  For j = y0 To y0 + bh - 1
    For i = x0 To x0 + bw - 1
      If Pixel(i, j) And &hFFFFFF Then
        Inc count
      EndIf
    Next
  Next
End Function
