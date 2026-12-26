' pull.bas: GIT PULL when only the case of a name changes, and when the transfer breaks (issue #24), with GitHub played by
' files of the card and the module's test build: fakegh.py makes both and says where they go
OPTION EXPLICIT
OPTION DEFAULT NONE
CONST BIG$ = "A:/fakegh/cdaa98e76d64"
DIM INTEGER pass, fail
ON ERROR SKIP
KILL "A:/g24/proj/*", ALL
CHDIR "A:/g24"
WipeProj
At "1"
GIT CLONE "t/proj", "main"
CHDIR "A:/g24/proj"
PRINT "---- 1: Readme.txt became README.txt, Docs/guide.txt Docs/GUIDE.txt with a new text"
At "2"
GIT PULL
Check "the readme is there", First$("README.txt"), "the readme"
Check "under its new name", Shown$("README.TXT", ""), "README.txt"
Check "the guide is the second edition", First$("Docs/GUIDE.txt"), "the guide, second edition"
Check "under its new name", Shown$("GUIDE.TXT", "Docs/"), "GUIDE.txt"
Check "nothing counted as changed", STR$(MM.INFO(GIT STATUS)), "0"
PRINT "---- 2: the connection lost in the middle of big.txt"
At "3"
ON ERROR SKIP
GIT PULL
PRINT "  "; MM.ERRMSG$
Check "big.txt is the old one", First$("big.txt"), "line 1 of the big file"
Check "whole", STR$(MM.INFO(FILESIZE "big.txt")), "10266"
Check "nothing counted as changed", STR$(MM.INFO(GIT STATUS)), "0"
Swap BIG$ + ".bad"
ON ERROR SKIP
GIT PULL
PRINT "  "; MM.ERRMSG$
Check "a damaged one: big.txt is the old one", First$("big.txt"), "line 1 of the big file"
Check "nothing counted as changed", STR$(MM.INFO(GIT STATUS)), "0"
Swap BIG$ + ".whole"
GIT PULL
Check "the whole one: big.txt is the new one", First$("big.txt"), "LINE 1 OF THE BIG FILE, CHANGED"
Check "nothing counted as changed", STR$(MM.INFO(GIT STATUS)), "0"
PRINT "---- 3: README.txt changed here, readme.txt with another text on GitHub; NOTES.TXT and SAME.TXT new here"
Make "README.txt", "the readme, changed here"
Make "NOTES.TXT", "my notes"
Make "SAME.TXT", "the same"
At "4"
GIT PULL
Check "the readme changed here is kept", First$("readme.txt"), "the readme, changed here"
Check "GitHub's is beside it", First$("readme.txt.remote"), "the readme, changed on GitHub"
Check "the notes made here are kept", First$("notes.txt"), "my notes"
Check "GitHub's are beside them", First$("notes.txt.remote"), "GitHub's notes"
Check "the same text on both sides", First$("same.txt"), "the same"
Check "keep.bas is deleted", STR$(MM.INFO(EXISTS FILE "keep.bas")), "0"
Check "the two changed here count as changed", STR$(MM.INFO(GIT STATUS)), "2"
Check "no temporary file left", STR$(MM.INFO(EXISTS FILE ".cmm2git.part")), "0"
GIT STATUS
GIT CLOSE
CHDIR "A:/g24"
PRINT pass; " passed,"; fail; " failed"
END

SUB At n$
  ON ERROR SKIP
  KILL "A:/fakegh/main"
  COPY "A:/fakegh/main." + n$ TO "A:/fakegh/main"
END SUB
SUB Swap f$
  KILL BIG$
  COPY f$ TO BIG$
END SUB
SUB WipeProj
  LOCAL STRING f$, d$ = "A:/g24/proj"
  LOCAL INTEGER i
  FOR i = 1 TO 2
    IF NOT MM.INFO(EXISTS DIR CHOICE(i = 1, d$ + "/Docs", d$)) THEN CONTINUE FOR
    f$ = DIR$(CHOICE(i = 1, d$ + "/Docs/*", d$ + "/*"), FILE)
    DO WHILE f$ <> ""
      KILL CHOICE(i = 1, d$ + "/Docs/", d$ + "/") + f$
      f$ = DIR$(CHOICE(i = 1, d$ + "/Docs/*", d$ + "/*"), FILE)
    LOOP
    ON ERROR SKIP
    RMDIR CHOICE(i = 1, d$ + "/Docs", d$)
  NEXT
END SUB
SUB Make n$, t$
  OPEN n$ FOR OUTPUT AS #1
  PRINT #1, t$
  CLOSE #1
END SUB
FUNCTION First$(n$)
  IF NOT MM.INFO(EXISTS FILE n$) THEN
    First$ = "(no file)"
    EXIT FUNCTION
  ENDIF
  OPEN n$ FOR INPUT AS #1
  IF NOT EOF(#1) THEN LINE INPUT #1, First$
  CLOSE #1
END FUNCTION
FUNCTION Shown$(n$, d$)
  LOCAL STRING f$ = DIR$(d$ + "*", FILE)
  DO WHILE f$ <> ""
    IF UCASE$(f$) = n$ THEN Shown$ = f$
    f$ = DIR$()
  LOOP
END FUNCTION
SUB Check what$, got$, want$
  IF got$ = want$ THEN
    pass = pass + 1
    PRINT "  ok    "; what$
  ELSE
    fail = fail + 1
    PRINT "  WRONG "; what$; ": "; got$; ", not "; want$
  ENDIF
END SUB
