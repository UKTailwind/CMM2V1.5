' EVAL, MID$() =, LMID() =, AES128 DECRYPT and MATH V_PRINT past the end of what they were given
' (CMM2V1.5 issue 27; the PicoMite's 183)
OPTION DEFAULT NONE
DIM INTEGER ok, bad, i, r, r2, r3, l%(3), a%(1) = (-9223372036854775807 - 1, 5)
DIM STRING s$(3) LENGTH 7, e$, t$
DIM FLOAT f(1) = (1.5E14, -123456789012345.25), g(2) = (1, 2, 3)
' EVAL: a zero is a space, the length counts, the statements after it are kept
CK "eval zero", STR$(EVAL("3" + CHR$(0) + "+ 4")), "7"
e$ = STRING$(251, " ") + "+7"
CK "eval 253", STR$(EVAL("" + e$)), "7"
ON ERROR SKIP : r = EVAL(e$ + " ")
CK "eval 254", MM.ERRMSG$, "Error : String too long"
ON ERROR SKIP : r = EVAL(e$ + "  ")
CK "eval 255", MM.ERRMSG$, "Error : String too long"
e$ = "100+200+300+400+500+600" : t$ = "done"
EXECUTE "r = Eval(e$) + Eval(LEFT$(e$, 7))"
CK "execute", STR$(r) + t$, "2400done"
CK "eval case", EVAL(CHR$(34) + "aB" + CHR$(34) + " + lcase$(" + CHR$(34) + "XY" + CHR$(34) + ")"), "aBxy"
' MID$ with no length stops at the end of the string
s$(0) = "ABCDE" : s$(1) = "second" : s$(2) = "third"
MID$(s$(0), 4) = "0123456789"
CK "mid$", s$(0) + "," + s$(1) + "," + s$(2), "ABC01,second,third"
MID$(s$(0), 2) = "xy" : CK "mid$ short", s$(0), "Axy01"
MID$(s$(0), 5) = "" : CK "mid$ empty", s$(0), "Axy01"
MID$(s$(0), 5, 1) = "789" : CK "mid$ 1 for 3", s$(0), "Axy0789"
MID$(s$(0), 2, 4) = "" : CK "mid$ 4 for 0", s$(0), "A89"
' LMID too
LONGSTRING APPEND l%(), "ABCDE" : POKE BYTE PEEK(VARADDR l%()) + 13, 33
LMID(l%(), 4) = "0123456789"
CK "lmid", LGETSTR$(l%(), 1, 5) + STR$(LLEN(l%())) + STR$(PEEK(BYTE PEEK(VARADDR l%()) + 13)), "ABC01533"
LMID(l%(), 2, 1) = "xyz" : CK "lmid 1 for 3", LGETSTR$(l%(), 1, 7) + STR$(LLEN(l%())), "AxyzC017"
' AES128 DECRYPT of nothing
DIM INTEGER n%(3), m%(3)
DIM STRING k$ = STRING$(16, "k"), v$ = STRING$(16, "v"), d$
t$ = ""
e$ = SPACE$(32) : r = 0
ON ERROR SKIP : MATH AES128 DECRYPT CBC k$, t$, e$
CK "aes cbc", MM.ERRMSG$, "Error : input must be at least 16 elements long"
ON ERROR SKIP : MATH AES128 DECRYPT CTR k$, t$, e$
CK "aes ctr", MM.ERRMSG$, "Error : input must be at least 16 elements long"
ON ERROR SKIP : LONGSTRING AES128 DECRYPT CBC k$, n%(), m%()
CK "long aes cbc", MM.ERRMSG$, "Error : input must be at least 16 elements long"
ON ERROR SKIP : LONGSTRING AES128 DECRYPT CTR k$, n%(), m%()
CK "long aes ctr", MM.ERRMSG$, "Error : input must be at least 16 elements long"
t$ = "sixteen bytes ok"
MATH AES128 ENCRYPT CBC k$, t$, e$, v$
MATH AES128 DECRYPT CBC k$, e$, d$
CK "aes there and back", STR$(LEN(e$)) + d$, "32" + t$
' MATH V_PRINT: numbers of more than 19 characters
MATH V_PRINT f()
MATH V_PRINT a%()
MATH V_PRINT g()
PRINT "right"; ok; ", wrong"; bad
END
SUB CK(n$, got$, want$)
  LOCAL STRING g$ = got$
  IF INSTR(g$, "Error") THEN g$ = MID$(g$, INSTR(g$, "Error"))
  IF RIGHT$(g$, LEN(FIELD$(want$, 2, ":"))) = FIELD$(want$, 2, ":") AND INSTR(want$, "Error : ") THEN g$ = want$
  IF g$ = want$ THEN
    INC ok
  ELSE
    INC bad : PRINT n$; ": "; got$; " and not "; want$
  ENDIF
END SUB
