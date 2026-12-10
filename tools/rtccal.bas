' rtccal.bas: sets OPTION RTC CALIBRATE by measuring the Colour Maximite 2's clock against a GPS receiver,
' a time server on the Internet or the processor's own crystal, and then checks what is left.
'
'   RUN "rtccal.bas"                 against a GPS receiver on COM4 at 9600 baud: 15 minutes
'   RUN "rtccal.bas", GPS COM1 30    the port, and the minutes to measure for (longer is more exact)
'   RUN "rtccal.bas", NTP 60         against a time server (WEB NTP), for 60 minutes
'   RUN "rtccal.bas", CPU 5          against the processor's crystal (TIMER), for 5 minutes: needs nothing
'                                    else, but is only as right as that crystal is
'   RUN "rtccal.bas", CHECK          and afterwards measure again, for as long, to show what is left
'
' It measures the clock's rate with the calibration at 0 and sets OPTION RTC CALIBRATE from it. The option
' is saved, so it need be run only once. With CHECK it then measures the rate that is left.
'
' How good it is. A GPS receiver's sentences arrive within a few thousandths of a second of the same point
' in each second, so 15 minutes gives the rate to about 3 parts in a million (a quarter of a second a day).
' A time server's answer is good only to a few hundredths of a second. Nine are taken at each end and the
' middle one used, but 15 minutes still gives the rate only to 10 or 20 parts in a million: with NTP give
' it an hour or more (NTP 60), or use CHECK to see what a run achieved.
' The processor's crystal can be compared to a ten-thousandth of a second, so a few minutes is enough to
' match the clock to it; but that crystal is itself some parts in a million out, and what it is out by is
' what is left in the clock.
' One step of OPTION RTC CALIBRATE is 0.954 parts in a million: 0.0824 seconds a day.
'
' While it runs OPTION TIMEZONE is OFF, so that the firmware does not set the clock itself from the GPS
' receiver in the middle of a measurement. It is put back at the end.

Option Explicit
Option Default None

Const STEP_PPM! = 0.95367          ' one step of OPTION RTC CALIBRATE, in parts in a million
Const FIXES% = 31                  ' the fixes read for one reading of the clock against the GPS (about a minute)
Const ASKS% = 9                    ' the time server's answers taken for one reading of the clock against NTP

Dim src$ = "GPS", port$ = "COM4", mins% = 15, chk% = 0
Dim a$ = UCase$(MM.CmdLine$), w$
Dim i%

' the command line: GPS or NTP, a port, a number of minutes, in any order
Do While a$ <> ""
  i% = Instr(a$, " ")
  If i% = 0 Then i% = Len(a$) + 1
  w$ = Left$(a$, i% - 1)
  a$ = Mid$(a$, i% + 1)
  If w$ = "GPS" Or w$ = "NTP" Or w$ = "CPU" Then
    src$ = w$
  ElseIf w$ = "CHECK" Then
    chk% = 1
  ElseIf Left$(w$, 3) = "COM" Then
    port$ = w$
  ElseIf Val(w$) > 0 Then
    mins% = Val(w$)
  EndIf
Loop
If Right$(port$, 1) = ":" Then port$ = Left$(port$, Len(port$) - 1)

Dim zone$ = MM.Info$(Option Timezone)
Dim t1!, ppm!, left!, n%
Dim ntpleft!                       ' how far the clock was left from the middle answer by the last WEB NTP

Print "Calibrating the clock against ";
If src$ = "GPS" Then
  Print "a GPS receiver on " + port$;
ElseIf src$ = "NTP" Then
  Print "a time server";
Else
  Print "the processor's crystal";
EndIf
Print ", for " + Str$(mins%) + " minutes."
Print "It takes about " + Str$((1 + chk%) * (mins% + 2) + 1) + " minutes in all."

Option Milliseconds On
If zone$ <> "OFF" Then Execute "OPTION TIMEZONE OFF"
Option RTC Calibrate 0
Pause 35000                        ' (the calibration works over 32 seconds)

If src$ = "GPS" Then
  Open port$ + ":9600" As GPS
  Print "Waiting for the receiver's fix ";
  t1! = Timer
  Do While GPS(VALID) = 0
    If Timer - t1! > 300000 Then Finish "No valid fix from the GPS receiver in 5 minutes."
    Pause 1000 : Print ".";
  Loop
  Print " it has one, with " + Str$(GPS(SATELLITES)) + " satellites."
ElseIf src$ = "NTP" And mins% < 60 Then
  Print "(Against a time server an hour or more gives a much better figure: NTP 60.)"
EndIf

' the first measurement: the clock's own rate
Print "Measuring the clock's rate with OPTION RTC CALIBRATE 0 ..."
ppm! = Rate!()
n% = Cint(-ppm! / STEP_PPM!)
If n% < -511 Then n% = -511
If n% > 512 Then n% = 512
Print "The clock ";
PrintRate ppm!
Print "Setting OPTION RTC CALIBRATE " + Str$(n%)
Option RTC Calibrate n%
If chk% = 0 Then Finish "Done. RUN it with CHECK to measure what is left."
Pause 35000

' the second: what is left
Print "Measuring the rate again ..."
left! = Rate!()
Print "With OPTION RTC CALIBRATE " + Str$(n%) + " the clock ";
PrintRate left!
If src$ = "CPU" Then
  Print "The clock now keeps step with the processor's crystal. How right it is depends on that crystal,"
  Print "which is usually some parts in a million out itself: a GPS receiver or NTP 60 will show."
ElseIf Abs(left!) < Abs(ppm!) Then
  Print "That is " + Str$(Abs(ppm!) / Max(Abs(left!), 0.01), 0, 1) + " times better."
Else
  Print "That is no better: the measurement may have been disturbed. Run it again, for longer."
EndIf
Finish ""

' the clock's rate against the source over mins% minutes, in parts in a million (+ if the clock is fast)
Function Rate!()
  Local s1!, s2!, c1!, c2!
  If src$ = "GPS" Then
    s1! = GpsPhase!() : c1! = Timer
    Minutes mins%
    s2! = GpsPhase!() : c2! = Timer
    Rate! = (s2! - s1!) / ((c2! - c1!) / 1000) * 1000000
  ElseIf src$ = "CPU" Then
    s1! = CpuPhase!() : c1! = Timer
    Minutes mins%
    s2! = CpuPhase!() : c2! = Timer
    Rate! = Wrap!(s2! - s1!) / ((c2! - c1!) / 1000) * 1000000
  Else
    s1! = NtpError!() : s1! = ntpleft! : c1! = Timer
    Minutes mins%
    c2! = Timer : s2! = NtpError!()
    Rate! = (s2! - s1!) / ((c2! - c1!) / 1000) * 1000000
  EndIf
End Function

' the clock minus the GPS receiver's time, in seconds: the middle one of FIXES% readings, each taken as a
' fix arrives (the receiver's time is that of the start of its second, and its sentence comes a steady
' tenth of a second or so later, which is the same at both ends of a measurement)
Function GpsPhase!()
  Local d!(FIXES% - 1), g$, t$, k%
  For k% = 0 To FIXES% - 1
    g$ = GPS(TIME)
    Do : Loop Until GPS(TIME) <> g$
    t$ = Time$ : g$ = GPS(TIME)
    d!(k%) = Wrap!(Secs!(t$) - Secs!(g$))
  Next
  Sort d!()
  GpsPhase! = d!(FIXES% \ 2)
End Function

' the clock minus the processor's count of time (TIMER), in seconds within the day: the middle one of
' FIXES% readings, each taken as TIME$'s milliseconds change
Function CpuPhase!()
  Local d!(FIXES% - 1), t$, u$, x!, k%
  For k% = 0 To FIXES% - 1
    t$ = Time$
    Do : u$ = Time$ : Loop Until u$ <> t$
    x! = Timer / 1000
    d!(k%) = Wrap!(Secs!(u$) - (x! - 86400 * Int(x! / 86400)))
    Pause 37
  Next
  Sort d!()
  CpuPhase! = d!(FIXES% \ 2)
End Function

' the clock minus the time server's time, in seconds, as it was when this was called. WEB NTP sets the
' clock, so it is asked ASKS% times and how far each answer moved the clock is added up: that gives where
' each answer put the clock, and the middle one of those is taken as the true time. ntpleft! is how far
' the last answer left the clock from it (the next reading starts from there)
Function NtpError!()
  Local x!(ASKS% - 1), k%, moved! = 0, c1!, c2!, tm!
  For k% = 0 To ASKS% - 1
    c1! = Secs!(Time$) : tm! = Timer
    NtpOnce
    c2! = Secs!(Time$)
    moved! = moved! + Wrap!(c2! - c1! - (Timer - tm!) / 1000)
    x!(k%) = moved!
    Pause 300
  Next
  Sort x!()
  ntpleft! = moved! - x!(ASKS% \ 2)
  NtpError! = -x!(ASKS% \ 2)
End Function

' WEB NTP, tried up to three times
Sub NtpOnce
  Local k%
  For k% = 1 To 3
    On Error Skip
    WEB NTP
    If MM.Errno = 0 Then Exit Sub
    Pause 2000
  Next
  Finish "The time server did not answer: " + MM.ErrMsg$
End Sub

' "hh:mm:ss" or "hh:mm:ss.mmm" as seconds
Function Secs!(t$)
  Secs! = Val(Mid$(t$, 1, 2)) * 3600 + Val(Mid$(t$, 4, 2)) * 60 + Val(Mid$(t$, 7))
End Function

' a difference of two times of day, across midnight
Function Wrap!(d!)
  Wrap! = d!
  If d! > 43200 Then Wrap! = d! - 86400
  If d! < -43200 Then Wrap! = d! + 86400
End Function

Sub Minutes m%
  Local k%
  For k% = m% To 1 Step -1
    Print "  " + Str$(k%) + " min ";
    Pause 60000
  Next
  Print
End Sub

Sub PrintRate r!
  Local d! = Abs(r!) * 0.0864
  If r! > 0 Then Print "gains "; Else Print "loses ";
  Print Str$(Abs(r!), 0, 1) + " parts in a million: " + Str$(d!, 0, 2) + " seconds a day, " + Str$(d! / 24, 0, 3) + " an hour."
End Sub

' everything put back, a message, and the end
Sub Finish m$
  On Error Skip
  Close GPS
  Option Milliseconds Off
  If zone$ <> "OFF" Then Execute "OPTION TIMEZONE " + zone$
  If m$ <> "" Then Print m$
  End
End Sub
