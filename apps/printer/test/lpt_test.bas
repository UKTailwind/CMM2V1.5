' lpt_test.bas: OPEN "LPT1:" (the CMM2's Src/Lpt.c, the PicoMite's misc/Lpt.c), with printer.app 1.4 in A:/printer, or in
' B:/printer on a PicoMite with an SD card. Nothing is printed:
' each job is written to a file by printer.app's -o. What is on the pages has to be looked at
Option Explicit
Option Default None
Dim Integer good, bad, i, ti, cmm2 = (Instr(MM.Device$, "Colour Maximite 2") > 0)
Dim String d = "B:/printer/", out, w
If cmm2 Then d = "A:/printer/"
out = d + "t"
Dim Float kept = 1.25
Sub Check what$, ok%
  If ok% Then
    good = good + 1
  Else
    bad = bad + 1
    Print "FAILED: "; what$; "  "; MM.ERRMSG$
  EndIf
End Sub
Function Made%(n%)
  Made% = MM.Info(FILESIZE out + Str$(n%) + ".prn")
End Function
Sub Gone n%
  If Made%(n%) > 0 Then Kill out + Str$(n%) + ".prn"
End Sub
For i = 1 To 9: Gone i: Next i
If MM.CmdLine$ = "errors" Then GoTo errors   ' (the second half alone: RUN "lpt_test.bas", "errors")

' 1: PRINT and every listing with a file number, on file number 3
Open "LPT1:-o " + out + "1.prn" For Output As #3
Print #3, "BMP: a page that starts as a picture would"
Print #3, "Caf"; Chr$(233); " "; 21.5; Chr$(176); "C"; Tab(40); "column 40"
Memory #3
List Options #3
If cmm2 Then List Pages #3
List Variables #3
List Collisions #3
List Type #3
Option List #3
Print #3, Chr$(12);
List Pins #3
Print #3, Chr$(12);
List Commands #3
List Functions #3
Print #3, Chr$(12);
List All #3
Print "This line is on the screen"
Check "file number 3 is open", Lof(#3) > 5000
ti = Timer
Close #3
Print "Job 1 took "; Timer - ti; " ms"
Check "job 1 was made", Made%(1) > 100000
Check "a variable is kept", kept = 1.25

' 2: AS #n alone, no #, both sides
Open "LPT1: -ds -o " + out + "2.prn" As #1
For i = 1 To 100: Print #1, "line"; i: Next i
Close #1
Check "job 2 was made", Made%(2) > 100000

' 3: nothing written, nothing made
Open "lpt1:-o " + out + "3.prn" For Output As #1
Close #1
Check "an empty job makes nothing", Made%(3) <= 0

' 4: two files closed at once, with the printer first
Open "LPT1:-o " + out + "4.prn" For Output As #1
Open d + "other.txt" For Output As #2
Print #1, "job 4"
Print #2, "not printed"
Close #1, #2
Check "job 4 was made", Made%(4) > 0
Check "the other file is closed", MM.Info(FILESIZE d + "other.txt") = 13
Kill d + "other.txt"

' 5: by EXECUTE, which has a second
Open "LPT1:-o " + out + "5.prn" For Output As #1
For i = 1 To 600: Print #1, "by EXECUTE"; i: Next i
Execute "CLOSE #1"
Check "job 5 was made", Made%(5) > 0

errors:
On Error Skip: Open "LPT1:" For Input As #1
Check "FOR INPUT is an error", MM.Errno <> 0
On Error Clear
On Error Skip: Open "LPT1:" For Append As #1
Check "FOR APPEND is an error", MM.Errno <> 0
On Error Clear
On Error Skip: Open "LPT1:" For Output As #11
Check "file number 11 is an error", MM.Errno <> 0
On Error Clear
Open "LPT1:" For Output As #1
On Error Skip: Open "LPT1:" For Output As #2
Check "a second LPT1: is an error", MM.Errno <> 0
On Error Clear
On Error Skip: Open d + "printout.txt" For Input As #1
Check "its number is taken", MM.Errno <> 0
On Error Clear
Close #1
On Error Skip: Close #1
Check "closed twice is an error", MM.Errno <> 0
On Error Clear
If Not cmm2 Then Drive "B:"                   ' (RENAME is for the current drive)
Rename d + "printer.app" As d + "away.app"
On Error Skip: Open "LPT1:" For Output As #1
Check "no printer.app is an error at OPEN", MM.Errno <> 0
w = MM.ErrMsg$
On Error Clear
Rename d + "away.app" As d + "printer.app"
If Not cmm2 Then Drive "A:"
Print w

' a CLOSE that fails: an error, the text kept, the number free again
Open "LPT1:-o A:/nofolder/x.prn" For Output As #1
Print #1, "this text is kept"
On Error Skip: Close #1
Check "a job that fails is an error", MM.Errno <> 0
Print MM.ErrMsg$
On Error Clear
Check "the text is kept", MM.Info(FILESIZE d + "printout.txt") = 19
Open "LPT1:-o " + out + "6.prn" For Output As #1
Print #1, "and it works again"
Close #1
Check "job 6 was made", Made%(6) > 0

Print good; " good,"; bad; " bad"
End
