' PLAY TTS PHONETIC, which is always SAM's: long words, more than 10 seconds of speech, and what else is in memory
' (CMM2V1.5 issue 31)
OPTION EXPLICIT
OPTION DEFAULT INTEGER
DIM ok, bad, i, same
DIM FLOAT t
DIM STRING a$(200), s$
PLAY VOLUME 10, 10
FOR i = 0 TO 200 : a$(i) = "string " + STR$(i) : NEXT
' a word with no pause in it (this hung), and one that fills the phoneme table
says "a long word", "SUWPERKAELIHFRAEJIHLIHSTIHKEHKSPIYAELIHDOWSHAHS", 72, 3.19
says "40 twos", "TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4TUW4", 20, 0
says "254 Ms", STRING$(254, "M"), 10, 0
says "a stress mark first", "4AY", 72, 0
says "two words", "/HEH4LOW, WER4LD.", 72, 1.45
' 12.9 seconds: the buffer was 10, and the rest went over what comes after it
says "more than 10 seconds", "DHAX KWIH4K BRAW4N FAA4KS JAH4MPS OW4VER DHAX LEY4ZIY DAO4G.", 255, 12.9
same = 1
FOR i = 0 TO 200 : IF a$(i) <> "string " + STR$(i) THEN same = 0
NEXT
ck "the program's strings", STR$(same), "1"
ON ERROR SKIP
PLAY TTS PHONETIC "** &&"
s$ = MM.ERRMSG$ : ck "not phonetic", STR$(INSTR(s$, "Invalid phonetic text") > 0), "1"
ck "no sound left", MM.INFO$(SOUND), "OFF"
PRINT "right"; ok; ", wrong"; bad
END

' it speaks, and for so many seconds (0: only that it ends)
SUB says(what$, x$, speed, secs AS FLOAT)
  PLAY TTS PHONETIC x$, speed
  t = TIMER
  ck what$ + ", speaks", MM.INFO$(SOUND), "TTS"
  DO WHILE MM.INFO$(SOUND) = "TTS" AND TIMER - t < 30000 : PAUSE 1 : LOOP
  t = (TIMER - t) / 1000
  ck what$ + ", ends", MM.INFO$(SOUND), "OFF"
  IF secs THEN ck what$ + "'s seconds", CHOICE(ABS(t - secs) < 0.1, "right", STR$(t, 1, 2)), "right"
END SUB
SUB ck(what$, got$, want$)
  IF got$ = want$ THEN
    INC ok
  ELSE
    INC bad : PRINT what$; ": "; got$; " and not "; want$
  ENDIF
END SUB
