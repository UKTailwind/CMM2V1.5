' A FUNCTION AS FLOAT (or AS INTEGER) as an array's index, and an expression passed for an array
' (CMM2V1.5 issue 28; the PicoMite's 184)
DIM FLOAT a(5)
DIM INTEGER i, c%(3) = (10, 11, 12, 13)
DIM STRING s$(2) = ("zero", "one", "two")
a(two()) = 9 : a(three!()) = 7 : a(ifive()) = 5
FOR i = 0 TO 5 : PRINT a(i); : NEXT
PRINT
PRINT "read"; a(two()); a(three!()); c%(two()); " "; s$(two()); " "; MID$("abcdef", two(), 2)
a(two() + 1) = 1 : INC a(two()) : PRINT "and"; a(2); a(3)
DIM FLOAT x(3), y = 0
ON ERROR SKIP
y = a(big())
PRINT "2^32+1: "; tail$(MM.ERRMSG$)
ON ERROR SKIP
show 1.5 + 1
PRINT "an expression: "; tail$(MM.ERRMSG$)
ON ERROR SKIP
show two()
PRINT "a function: "; tail$(MM.ERRMSG$)
ON ERROR SKIP
show y
PRINT "a number: "; tail$(MM.ERRMSG$)
ON ERROR SKIP
show c%()
PRINT "an integer array: "; tail$(MM.ERRMSG$)
show a()
END
FUNCTION two() AS FLOAT
  two = 2
END FUNCTION
FUNCTION three!()
  three! = 3
END FUNCTION
FUNCTION ifive() AS INTEGER
  ifive = 5
END FUNCTION
FUNCTION big() AS INTEGER
  big = 4294967297
END FUNCTION
FUNCTION tail$(m$)
  tail$ = CHOICE(INSTR(m$, " : "), MID$(m$, INSTR(m$, " : ") + 3), m$)
END FUNCTION
SUB show(b())
  PRINT "array of"; BOUND(b()); b(2); b(3)
END SUB
