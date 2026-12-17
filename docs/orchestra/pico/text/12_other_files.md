# Song and Demonstration Files

Songs and demonstrations are text files as well. You need never look inside one, but they can be edited, kept with your programs, or written by a program of your own.

## A Song File

This is Twinkle Twinkle, whole:

```
title     Twinkle Twinkle
key       C
tempo     120
style     bossa
choruses  1
intro     0
ending    on
take      1

  | C | F C | F C | G7 C |
  | G7 | C G7 | C F | C G7 |
  | C | F C | F C | G7 C |

melody    flute 90
tune | C4:1 C4:1 G4:1 G4:1 | A4:1 A4:1 G4:2 | F4:1 F4:1 E4:1 E4:1 | D4:1 D4:1 C4:2 |
tune | G4:1 G4:1 F4:1 F4:1 | E4:1 E4:1 D4:2 | G4:1 G4:1 F4:1 F4:1 | E4:1 E4:1 D4:2 |
tune | C4:1 C4:1 G4:1 G4:1 | A4:1 A4:1 G4:2 | F4:1 F4:1 E4:1 E4:1 | D4:1 D4:1 C4:2 |
```

{widths: 20,32}
| Line | What it means |
| title | The song's title |
| key C | The key: C, F#, Bb. An m after it for a minor key, as in Am |
| meter 3/4 | Only for a song in three. It goes above the bars |
| tempo 120 | Beats a minute |
| style bossa | The style's file name, without .txt |
| choruses 2 | Times through, 1 to 8 |
| intro 2 | Bars of introduction |
| ending on | Or off |
| take 1 | The take |
| mix piano 60 busy play organ | What you have changed of a player on the Band screen: a volume, simple or busy, an instrument. A word may be left out |
| mix strings off | A player that is off |
| melody flute 90 | Who plays the tune, and how loudly |

**The bars** have an upright bar on each side. A bar holds one chord, or two, or four (three in 3/4), which share it equally, and a `.` where the chord before goes on. A letter A to D at the start of a row marks a new part. By custom there are four bars to a row:

```
A | Cmaj7 | Am7   | Dm7 . G7 . | Cmaj7 |
B | F     | <Fm6  | C/E  A7    | Gm7!  |
  | Dm7   | G7sus4 G7 | C6_    | rest  |
```

A < before a chord is Early, a ! after it is a Stop hit, and a _ is Hold. Appendix B has the names of the chords.

**The tune** follows the bars, a bar at a time in rows that begin with the word tune. Each note is its pitch, a colon and its length in beats: `E5:1` is an E for one beat, `G4:3/2` a dotted quarter, `C5:1/3` an eighth of a triplet. `r` is a rest. A ~ after a note joins it to the next one, which is how a note goes on into the next bar: `D5:3~`. Each bar must add up to no more than its beats. C4 is middle C.

A song can have 200 bars and 800 notes.

## A Song Made by a Program

As a song is only text, an MMBasic program can write one. This makes eight bars of chords by chance and starts The Maximite Orchestra to play them:

```
' A song of chords chosen by chance
OPTION EXPLICIT
OPTION DEFAULT NONE
DIM INTEGER i
DIM STRING chord(5) = ("C", "Am", "F", "G7", "Dm", "Em")
DIM STRING bars

OPEN "B:/orchestra/songs/chance.txt" FOR OUTPUT AS #1
PRINT #1, "title     Chance"
PRINT #1, "key       C"
PRINT #1, "tempo     112"
PRINT #1, "style     pop"
PRINT #1, "choruses  2"
PRINT #1, "ending    on"
bars = "A |"
FOR i = 1 TO 7
  bars = bars + " " + chord(INT(RND * 6)) + " |"
NEXT i
PRINT #1, bars + " G7 |"
CLOSE #1
RUN "B:/orchestra/orchestra.app", "chance"
```

## A Demonstration of Your Own

The demonstration is the file B:/orchestra/demo.txt. Keep a copy of it before you change it. Each line says when, and what:

```
+0      open summer
+1      say Summer Rain / A song in sixteen bars
+3      tap Play
11      tap Band
13      slide bass 95
15.3    tap Solo guitar
19      tap Solo guitar
```

**When** is a number of seconds after the line before, with a + in front; or a bar of the music, with the beat after a full stop: 15.3 is the third beat of bar 15. The bars are counted from the first that is heard, the introduction included. A tap's time is when the finger comes down, as it sets off a little earlier.

{widths: 20,32}
| What | What it does |
| say One line / another | A caption. The / begins its second line |
| tap Play | Presses the button with that name |
| tap Solo bass | On the Band screen, presses that player's button: Solo, Off, or Plays for the one that says Normal |
| slide bass 60 | Draws the player's slider to 60 |
| open summer | Opens a song |
| new | Starts an empty song |
| style pop | Changes the style at once, with no finger |
| stop | Stops the music |

It can have up to 90 lines. A line that names a button which is not on the screen is passed over.
