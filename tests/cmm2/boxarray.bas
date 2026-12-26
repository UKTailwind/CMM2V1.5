' BOX and RBOX with arrays: the defaults of one box, no fill, and RBOX's radius 10 (CMM2V1.5 issue 33)
OPTION EXPLICIT
DIM INTEGER ok, bad, i, k, x(1) = (20, 120), y(1) = (20, 30), w(1) = (60, 70), h(1) = (60, 70)
DIM INTEGER fi(1) = (RGB(BLUE), -1), ra(1) = (3, 20), co(1) = (RGB(WHITE), RGB(YELLOW))
DIM FLOAT xf(1) = (20, 120), yf(1) = (20, 30), wf(1) = (60, 70), hf(1) = (60, 70)
DIM INTEGER red
OPTION CONSOLE SERIAL
CLS RGB(RED) : red = PIXEL(700, 500)
' no fill: the background is still inside, and the box as one box draws it
FOR k = 1 TO 6
  same "BOX"
  same "RBOX"
NEXT
CLS RGB(RED) : BOX x(), y(), w(), h() : ck "BOX, inside the first", PIXEL(50, 50), red : ck "BOX, inside the second", PIXEL(150, 60), red
CLS RGB(RED) : RBOX x(), y(), w(), h() : ck "RBOX, inside the first", PIXEL(50, 50), red
CLS RGB(RED) : BOX x(), y(), w(), h(), 1, RGB(WHITE), fi() : ck "fill()", PIXEL(50, 50) <> red, 1 : ck "fill() of -1", PIXEL(150, 60), red
CLS RGB(RED) : BOX x(), y(), w(), h(), 1, RGB(WHITE), 0 : ck "a fill of black", PIXEL(50, 50), 0
CLS
OPTION CONSOLE BOTH
PRINT "right"; ok; ", wrong"; bad
END

' the boxes one by one, and by arrays: the same pixels
SUB same(c$)
  LOCAL INTEGER p(1)
  LOCAL m$
  m$ = c$ + " " + STR$(k)
  FOR i = 0 TO 1
    CLS RGB(RED)
    IF c$ = "BOX" THEN
      SELECT CASE k
        CASE 1, 2, 3
          IF i THEN
            IF k = 2 THEN BOX xf(), yf(), wf(), hf() ELSE BOX x(), y(), w(), h()
          ELSE
            BOX 20, 20, 60, 60 : BOX 120, 30, 70, 70
          ENDIF
        CASE 4
          IF i THEN
            BOX x(), y(), w(), h(), ra()
          ELSE
            BOX 20, 20, 60, 60, 3 : BOX 120, 30, 70, 70, 20
          ENDIF
        CASE 5
          IF i THEN
            BOX x(), y(), w(), h(), , co()
          ELSE
            BOX 20, 20, 60, 60, , RGB(WHITE) : BOX 120, 30, 70, 70, , RGB(YELLOW)
          ENDIF
        CASE 6
          IF i THEN
            BOX x(), y(), w(), h(), 2, RGB(GREEN), fi()
          ELSE
            BOX 20, 20, 60, 60, 2, RGB(GREEN), RGB(BLUE) : BOX 120, 30, 70, 70, 2, RGB(GREEN)
          ENDIF
      END SELECT
    ELSE
      SELECT CASE k
        CASE 1, 2, 3
          IF i THEN
            IF k = 2 THEN RBOX xf(), yf(), wf(), hf() ELSE RBOX x(), y(), w(), h()
          ELSE
            RBOX 20, 20, 60, 60 : RBOX 120, 30, 70, 70
          ENDIF
        CASE 4
          IF i THEN
            RBOX x(), y(), w(), h(), ra()
          ELSE
            RBOX 20, 20, 60, 60, 3 : RBOX 120, 30, 70, 70, 20
          ENDIF
        CASE 5
          IF i THEN
            RBOX x(), y(), w(), h(), , co()
          ELSE
            RBOX 20, 20, 60, 60, , RGB(WHITE) : RBOX 120, 30, 70, 70, , RGB(YELLOW)
          ENDIF
        CASE 6
          IF i THEN
            RBOX x(), y(), w(), h(), 5, RGB(GREEN), fi()
          ELSE
            RBOX 20, 20, 60, 60, 5, RGB(GREEN), RGB(BLUE) : RBOX 120, 30, 70, 70, 5, RGB(GREEN)
          ENDIF
      END SELECT
    ENDIF
    p(i) = hash()
  NEXT
  ck m$, p(1) = p(0), 1
END SUB
FUNCTION hash() AS INTEGER
  LOCAL INTEGER u, v, q, r = MM.HRES * CHOICE(VAL(FIELD$(STR$(MM.INFO(MODE)), 2, ".")) = 16, 2, 1)
  hash = 7
  FOR v = 10 TO 110
    q = MM.INFO(PAGE ADDRESS 0) + v * r
    FOR u = 0 TO 27
      hash = hash * 31 + PEEK(INTEGER q + u * 8)
    NEXT
  NEXT
END FUNCTION
SUB ck(m$, got AS FLOAT, want AS FLOAT)
  IF got = want THEN
    INC ok
  ELSE
    INC bad : PRINT m$; ":"; got; " and not"; want
  ENDIF
END SUB
