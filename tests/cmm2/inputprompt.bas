' inputprompt.bas - INPUT's prompt is an expression: "A" + "B" printed the program's text (issue #25). Answers: inputprompt.in
Option Explicit
Dim a$, b$, c, n = 3
Input "A" + "B:", a$
Input "Name " + Str$(n) + Chr$(33); a$, b$
Input "Plain"; c
Print a$; "|"; b$; "|"; c
