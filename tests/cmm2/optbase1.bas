' OPTION BASE and SORT's start and count, LONGSTRING SETBYTE, LGETBYTE and LINPUT (CMM2V1.5 issue 29; the PicoMite's 185)
' the same checks with base 0 and base 1
OPTION DEFAULT INTEGER
DIM ok, bad
all 0
PRINT "base 0: right"; ok; ", wrong"; bad
CLEAR
OPTION BASE 1
DIM ok, bad
all 1
PRINT "base 1: right"; ok; ", wrong"; bad
END

SUB all(b)
  LOCAL i, e$
  DIM INTEGER a%(b + 4), x%(b + 4), l%(b + 2)
  DIM FLOAT f!(b + 4)
  DIM STRING s$(b + 4) LENGTH 3
  ' SORT: from a place, so many
  fives b : SORT a%(), x%() : ck "all", b, "12345", "54321"
  fives b : SORT a%(), x%(), , b : ck "from the first", b, "12345", "54321"
  fives b : SORT a%(), x%(), , b, 2 : ck "the first 2", b, "45321", "21345"
  fives b : SORT a%(), x%(), , b + 1 : ck "from the second", b, "51234", "15432"
  fives b : SORT a%(), x%(), , b + 1, 2 : ck "2 from the second", b, "53421", "13245"
  fives b : SORT a%(), x%(), , b + 4 : ck "from the last", b, "54321", "12345"
  fives b : SORT a%(), x%(), , , 5 : ck "a count of 5", b, "12345", "54321"
  fives b : SORT f!(), , , b + 1, 2 : e$ = ""
  FOR i = b TO b + 4 : e$ = e$ + STR$(f!(i)) : NEXT : ck1 "floats", b, e$, "53421"
  SORT s$(), , , b + 1 : e$ = ""
  FOR i = b TO b + 4 : e$ = e$ + s$(i) : NEXT : ck1 "strings", b, e$, "51234"
  ON ERROR SKIP : SORT a%(), , , , 6 : ck1 "a count of 6", b, STR$(MM.ERRNO <> 0), "1"
  ON ERROR SKIP : SORT a%(), , , b + 1, 5 : ck1 "5 from the second", b, STR$(MM.ERRNO <> 0), "1"
  ON ERROR SKIP : SORT a%(), , , b + 5 : ck1 "from past the last", b, STR$(MM.ERRNO <> 0), "1"
  ' the bytes of a LONGSTRING of 16
  LONGSTRING RESIZE l%(), 16
  FOR i = 0 TO 15 : LONGSTRING SETBYTE l%(), b + i, 65 + i : NEXT
  ck1 "setbyte", b, LGETSTR$(l%(), 1, 16), "ABCDEFGHIJKLMNOP"
  e$ = "" : FOR i = 0 TO 15 : e$ = e$ + CHR$(LGETBYTE(l%(), b + i)) : NEXT
  ck1 "lgetbyte", b, e$, "ABCDEFGHIJKLMNOP"
  ON ERROR SKIP : LONGSTRING SETBYTE l%(), b + 16, 1 : ck1 "setbyte past the end", b, STR$(MM.ERRNO <> 0), "1"
  ON ERROR SKIP : i = LGETBYTE(l%(), b + 16) : ck1 "lgetbyte past the end", b, STR$(MM.ERRNO <> 0), "1"
  ON ERROR SKIP : LONGSTRING SETBYTE l%(), b - 1, 1 : ck1 "setbyte before the start", b, STR$(MM.ERRNO <> 0), "1"
  ' LINPUT: a count
  OPEN "optbase1.tmp" FOR OUTPUT AS #1 : PRINT #1, "0123456789abcdefXYZ"; : CLOSE #1
  OPEN "optbase1.tmp" FOR INPUT AS #1
  i = LINPUT(l%(), 1, 16) : ck1 "linput 16", b, STR$(i) + LGETSTR$(l%(), 1, 16), "160123456789abcdef"
  i = LINPUT(l%(), 1, 1) : ck1 "linput 1", b, STR$(i) + LGETSTR$(l%(), 1, 1), "1X"
  i = LINPUT(l%(), 1, 0) : ck1 "linput 0", b, STR$(i) + STR$(LLEN(l%())), "00"
  ON ERROR SKIP : i = LINPUT(l%(), 1, 17) : ck1 "linput 17", b, STR$(MM.ERRNO <> 0), "1"
  CLOSE #1 : KILL "optbase1.tmp"
END SUB

SUB fives b
  LOCAL i
  FOR i = 0 TO 4 : a%(b + i) = 5 - i : f!(b + i) = 5 - i : s$(b + i) = STR$(5 - i) : NEXT
END SUB

' the array's values, and the index's as places from 1
SUB ck(n$, b, want$, xwant$)
  LOCAL i, e$, g$
  FOR i = b TO b + 4 : e$ = e$ + STR$(a%(i)) : g$ = g$ + STR$(x%(i) - b + 1) : NEXT
  ck1 n$, b, e$, want$ : ck1 n$ + " index", b, g$, xwant$
END SUB

SUB ck1(n$, b, g$, want$)
  IF g$ = want$ THEN
    INC ok
  ELSE
    INC bad : PRINT "base"; b; " "; n$; ": "; g$; " and not "; want$
  ENDIF
END SUB
