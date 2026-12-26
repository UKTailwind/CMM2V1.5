' MATH ADD evaluates its value once: a function in it was called twice (CMM2V1.5 issue 34)
OPTION EXPLICIT
DIM INTEGER ok, bad, n, a(2) = (1, 2, 3), b(2)
DIM FLOAT af(2) = (1.5, 2.5, 3.5), bf(2)
DIM STRING s(1) LENGTH 20 = ("a", "b"), t(1) LENGTH 20
MATH ADD a(), f(7), b() : ck "MATH ADD, calls", n, 1 : ck "integers", b(0) * 10000 + b(1) * 100 + b(2), 80910
n = 0 : MATH ADD af(), f(7), bf() : ck "floats, calls", n, 1 : ck "floats", bf(2), 10.5
n = 0 : MATH ADD a(), f(0), b() : ck "zero, calls", n, 1 : ck "zero", b(2), 3
n = 0 : MATH ADD a(), g(), bf() : ck "a float, calls", n, 1 : ck "a float", bf(1), 2.25
n = 0 : MATH ADD af(), g(), b() : ck "to integers, calls", n, 1
n = 0 : MATH ADD s(), more$(), t() : ck "strings, calls", n, 1 : ck "strings", t(0) = "a1" AND t(1) = "b1", 1
MATH ADD a(), 9007199254740993, b() : ck "a large integer", b(0) = 9007199254740994, 1
PRINT "right"; ok; ", wrong"; bad
END

FUNCTION f(v) AS INTEGER
  INC n : f = v
END FUNCTION
FUNCTION g() AS FLOAT
  INC n : g = n / 4
END FUNCTION
FUNCTION more$()
  INC n : more$ = STR$(n)
END FUNCTION
SUB ck(m$, got AS FLOAT, want AS FLOAT)
  IF got = want THEN
    INC ok
  ELSE
    INC bad : PRINT m$; ":"; got; " and not"; want
  ENDIF
END SUB
