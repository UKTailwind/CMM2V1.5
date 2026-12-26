' TURTLE ARCLEFT and ARCRIGHT, the shown turtle over what is drawn, and off the screen
' (CMM2V1.5 issue 32; the PicoMite's 187)
OPTION EXPLICIT
OPTION DEFAULT INTEGER
CONST BOX = 240, N = 21
DIM ok, bad, cx, cy, i, h0, w = RGB(WHITE)
DIM STRING what$
OPTION CONSOLE SERIAL
cx = MM.HRES \ 2 : cy = MM.VRES \ 2
' the arcs, from the middle, heading up, and on for 40
TURTLE RESET 0 : TURTLE ARCRIGHT 60, 90 : TURTLE FORWARD 40
ck "ARCRIGHT ends up right", near(cx + 60, cy - 60), 1 : ck "ARCRIGHT heads right", near(cx + 90, cy - 60), 1
ck "ARCRIGHT, nothing on the left", near(cx - 60, cy - 60) + near(cx - 60, cy + 60), 0
TURTLE RESET 0 : TURTLE ARCLEFT 60, 90 : TURTLE FORWARD 40
ck "ARCLEFT ends up left", near(cx - 60, cy - 60), 1 : ck "ARCLEFT heads left", near(cx - 90, cy - 60), 1
ck "ARCLEFT, nothing on the right", near(cx + 60, cy - 60) + near(cx + 60, cy + 60), 0
TURTLE RESET 0 : TURTLE ARC 60, 90 : TURTLE FORWARD 40
ck "ARC 90 turns right", near(cx + 90, cy - 60), 1
TURTLE RESET 0 : TURTLE ARC 60, -90 : TURTLE FORWARD 40
ck "ARC -90 turns left, forwards", near(cx - 90, cy - 60), 1
' each drawing with the turtle hidden, and with it shown and then hidden: the same pixels
FOR i = 1 TO N
  TURTLE RESET 0 : draw i : h0 = hash()
  TURTLE RESET 1 : draw i : TURTLE HIDE TURTLE
  ck "turtle shown: " + what$, hash() = h0, 1
NEXT
' shown, it is there after a drawing: more than the drawing alone
TURTLE RESET 0 : TURTLE DOT 3 : h0 = hash()
TURTLE RESET 1 : TURTLE DOT 3 : ck "the turtle is back after a DOT", hash() <> h0, 1
' off the screen and back, all four ways
FOR i = 0 TO 3
  TURTLE RESET 1 : TURTLE SETHEADING i * 90
  ON ERROR SKIP
  TURTLE FORWARD 1500
  ck "off the screen, heading " + STR$(i * 90), MM.ERRNO, 0
  ON ERROR SKIP
  TURTLE BACK 1500
  ck "and back, heading " + STR$(i * 90), MM.ERRNO, 0
NEXT
TURTLE RESET 0
CLS
OPTION CONSOLE BOTH
PRINT "right"; ok; ", wrong"; bad
END

SUB draw(k)
  SELECT CASE k
    CASE 1 : what$ = "FORWARD" : TURTLE FORWARD 80
    CASE 2 : what$ = "BACK" : TURTLE BACK 50
    CASE 3 : what$ = "FORWARD, RIGHT, FORWARD" : TURTLE FORWARD 40 : TURTLE RIGHT 90 : TURTLE FORWARD 40
    CASE 4 : what$ = "a wide pen" : TURTLE PEN WIDTH 7 : TURTLE FORWARD 40
    CASE 5 : what$ = "SETXY" : TURTLE SETXY cx + 50, cy + 70
    CASE 6 : what$ = "SETX and SETY" : TURTLE SETX cx + 50 : TURTLE SETY cy - 30
    CASE 7 : what$ = "ARCLEFT" : TURTLE ARCLEFT 40, 120
    CASE 8 : what$ = "ARCRIGHT" : TURTLE ARCRIGHT 40, 120
    CASE 9 : what$ = "BEZIER" : TURTLE BEZIER 40, 0, 60, 45, 80, 90
    CASE 10 : what$ = "CIRCLE" : TURTLE CIRCLE 8 : TURTLE RIGHT 40
    CASE 11 : what$ = "DOT" : TURTLE DOT 5 : TURTLE RIGHT 40
    CASE 12 : what$ = "FCIRCLE" : TURTLE FILL COLOUR RGB(RED) : TURTLE FCIRCLE 20 : TURTLE FORWARD 40
    CASE 13 : what$ = "FRECTANGLE" : TURTLE FILL COLOUR RGB(BLUE) : TURTLE FRECTANGLE 30, 20 : TURTLE LEFT 20
    CASE 14 : what$ = "ARECTANGLE" : TURTLE ARECTANGLE 12, 9 : TURTLE LEFT 20
    CASE 15 : what$ = "WEDGE" : TURTLE FILL COLOUR RGB(RED) : TURTLE WEDGE 40, 10, 100 : TURTLE LEFT 20
    CASE 16 : what$ = "a filled polygon" : TURTLE FILL COLOUR RGB(RED) : TURTLE BEGIN FILL : tri : TURTLE END FILL : TURTLE RIGHT 10
    CASE 17 : what$ = "STAMP" : TURTLE STAMP : TURTLE FORWARD 60
    CASE 18 : what$ = "PUSH and POP" : TURTLE PUSH : TURTLE FORWARD 40 : TURTLE POP : TURTLE RIGHT 15
    CASE 19 : what$ = "PEN UP" : TURTLE PEN UP : TURTLE FORWARD 30 : TURTLE PEN DOWN : TURTLE FORWARD 30
    CASE 20 : what$ = "a DOT as the last thing" : TURTLE DOT 5
    CASE 21 : what$ = "a filled circle as the last thing" : TURTLE FILL COLOUR RGB(RED) : TURTLE FCIRCLE 20
  END SELECT
END SUB
SUB tri
  LOCAL j
  FOR j = 1 TO 3 : TURTLE FORWARD 50 : TURTLE RIGHT 120 : NEXT
END SUB

' a lit pixel within 5 of x, y
FUNCTION near(x, y)
  LOCAL a, b
  FOR a = x - 5 TO x + 5
    FOR b = y - 5 TO y + 5
      IF PIXEL(a, b) <> 0 THEN near = 1
    NEXT
  NEXT
END FUNCTION
' the box around the middle, as a number (8 bits a pixel, or 16)
FUNCTION hash()
  LOCAL x, y, p
  LOCAL depth = CHOICE(VAL(FIELD$(STR$(MM.INFO(MODE)), 2, ".")) = 16, 2, 1), row = MM.HRES * depth
  hash = 7
  FOR y = cy - BOX \ 2 TO cy + BOX \ 2 - 1
    p = MM.INFO(PAGE ADDRESS 0) + y * row + (cx - BOX \ 2) * depth
    FOR x = 0 TO BOX * depth \ 8 - 1
      hash = hash * 31 + PEEK(INTEGER p + x * 8)
    NEXT
  NEXT
END FUNCTION
SUB ck(which$, got, want)
  IF got = want THEN
    INC ok
  ELSE
    INC bad : PRINT which$; ":"; got; " and not"; want
  ENDIF
END SUB
