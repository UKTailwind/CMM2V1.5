' MATH SENSORFUSION's turn, the arguments MATH read twice, and STR$ from 2^63
' (CMM2V1.5 issue 30; the PicoMite's 186)
OPTION EXPLICIT
DIM INTEGER ok, bad, n, i
DIM FLOAT a(3) = (1, 2, 3, 4), b(3), c(3), p, r, y, y0, t0, t1, w, turned
DIM INTEGER ia%(3) = (1, 2, 3, 1152921504606846977), ib%(3)
' each argument read once: nr() counts its calls
n = 0 : MATH SCALE a(), nr(3), b() : ck "SCALE calls", STR$(n), "1" : ck "SCALE", STR$(b(3)), "12"
n = 0 : MATH SCALE a(), nr(1), b() : ck "SCALE by 1, calls", STR$(n), "1" : ck "SCALE by 1", STR$(b(3)), "4"
n = 0 : MATH SCALE a(), ni(3), b() : ck "SCALE by an integer", STR$(n) + STR$(b(3)), "112"
MATH SCALE a(), 0.5, ib%() : ck "SCALE to integers", STR$(ib%(1)) + STR$(ib%(3)), "12"
MATH SCALE ia%(), 3, ib%() : ck "SCALE of integers", STR$(ib%(0)) + STR$(ib%(3)), "33458764513820540931"
MATH SCALE ia%(), 2, b() : ck "SCALE integers to floats", STR$(b(1)), "4"
MATH SCALE ia%(), 1.5, ib%() : ck "SCALE of integers by 1.5", STR$(ib%(1)), "3"
n = 0 : MATH POWER a(), nr(2), b() : ck "POWER", STR$(n) + STR$(b(3)), "116"
n = 0 : MATH POWER a(), ni(2), b() : ck "POWER of an integer", STR$(n) + STR$(b(2)), "19"
n = 0 : MATH POWER a(), nr(0.5), b() : ck "POWER 0.5", STR$(n) + STR$(b(3)), "12"
n = 0 : MATH SHIFT ia%(), nr(2), ib%() : ck "SHIFT", STR$(n) + STR$(ib%(2)), "112"
n = 0 : MATH SHIFT ia%(), ni(-1), ib%() : ck "SHIFT right", STR$(n) + STR$(ib%(2)), "11"
MATH SCALE a(), 2, b()
n = 0 : MATH INTERPOLATE a(), b(), nr(0.5), c() : ck "INTERPOLATE", STR$(n) + STR$(c(3)), "16"
n = 0 : MATH INTERPOLATE a(), b(), ni(2), c() : ck "INTERPOLATE by an integer", STR$(n) + STR$(c(3)), "112"
ON ERROR SKIP : MATH SCALE a(), "2", b() : ck "SCALE by a string", STR$(MM.ERRNO <> 0), "1"
ON ERROR SKIP : MATH POWER a(), "2", b() : ck "POWER of a string", STR$(MM.ERRNO <> 0), "1"
ON ERROR SKIP : MATH SHIFT ia%(), "2", ib%() : ck "SHIFT by a string", STR$(MM.ERRNO <> 0), "1"
ON ERROR SKIP : MATH SHIFT ia%(), 64, ib%() : ck "SHIFT by 64", STR$(MM.ERRNO <> 0), "1"
ON ERROR SKIP : MATH INTERPOLATE a(), b(), "2", c() : ck "INTERPOLATE by a string", STR$(MM.ERRNO <> 0), "1"
' STR$ with places after the point
ck "STR$ 1E20", STR$(1E20, 1, 2), "1.00e+20"
ck "STR$ -1E20", STR$(-1E20, 1, 2), "-1.00e+20"
ck "STR$ 2^63", STR$(9223372036854775808.0, 1, 3), "9.223e+18"
ck "STR$ 9E18", STR$(9E18, 1, 2), "9000000000000000000.00"
ck "STR$ 1.5E300", STR$(1.5E300, 0, 4), "1.5000e+300"
ck "STR$ 1E20 as it is", STR$(1E20), "1e+20"
ck "STR$ 12.345", STR$(12.345, 4, 2), "  12.35"
b(0) = 1.5E300 : b(1) = -1E19 : b(2) = 2 : b(3) = -0.5
MATH V_PRINT b()
' a turn of 90 degrees a second, 10 steps of 100 ms, seen from the gyroscope alone; each step turns 2 * atan(half of it)
w = RAD(90)
FOR i = 1 TO 2
  IF i = 1 THEN MATH SENSORFUSION MAHONY 0, 0, 1, 0, 0, 0, , , , p, r, y0
  IF i = 2 THEN MATH SENSORFUSION MADGWICK 0, 0, 1, 0, 0, 0, , , , p, r, y0, 0
  IF i = 2 THEN MATH SENSORFUSION MAHONY 0, 0, 1, 0, 0, 0, , , , p, r, y0
  t0 = TIMER : turned = 0
  FOR n = 1 TO 10
    PAUSE 100
    t1 = TIMER
    IF i = 1 THEN MATH SENSORFUSION MAHONY 0, 0, 1, 0, 0, w, , , , p, r, y
    IF i = 2 THEN MATH SENSORFUSION MADGWICK 0, 0, 1, 0, 0, w, , , , p, r, y, 0
    INC turned, 2 * ATN(w * (t1 - t0) / 2000) : t0 = t1
  NEXT
  y = DEG(y - y0) : IF y < 0 THEN INC y, 360
  ck CHOICE(i = 1, "MAHONY", "MADGWICK") + "'s turn within 0.25 degrees", CHOICE(ABS(y - DEG(turned)) < 0.25, "yes", STR$(y, 1, 2)), "yes"
NEXT
PRINT "right"; ok; ", wrong"; bad
END

FUNCTION nr(v) AS FLOAT
  INC n : nr = v
END FUNCTION
FUNCTION ni(v) AS INTEGER
  INC n : ni = v
END FUNCTION
SUB ck(what$, got$, want$)
  IF got$ = want$ THEN
    INC ok
  ELSE
    INC bad : PRINT what$; ": "; got$; " and not "; want$
  ENDIF
END SUB
