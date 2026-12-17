# Changing a Style

A style is a text file in A:/orchestra/styles. Put another file there and it is in the list: there is nothing to install or convert. This chapter changes one that exists, which is the easiest way to begin. The next writes one from nothing, and the one after is the full reference.

## What a Style File Looks Like

This is the bass player of the bossa nova, with fewer patterns than the real file has:

```
part bass   line   play upright-bass  range E1-A2  volume 86  loose 4  vary 4  hold
  A weight 2
    notes   | 1--e e--1 | 1--e e--1 |
  A
    notes   | 1--5 5--1 | 1--e e-5> |
  B
    notes   | 1--5 8--5 | 1--e e--n |
  fill
    notes   | 1--e e-5> |
  ending
    notes   | 1--- ---- |
```

- The first line says who plays, what kind of part it is, on which instrument and how.
- A, B, fill and ending say where in a song the patterns under them are used.
- Between the bars, each character is one step in time: here an eighth note. A number is a note of the chord: 1 is its root, 3 its third, 5 its fifth. A - holds the note on, and a . is a step where nothing is struck.

So `1--5` is the chord's root for three steps and then its fifth. Because the notes are numbers and not names, the same pattern fits C, or Am, or any other chord.

## Make a Copy First

Never change the files that came with the program: the next release may replace them. Leave The Maximite Orchestra, and at the command prompt type:

```
COPY "A:/orchestra/styles/bossa.txt" TO "A:/orchestra/styles/mybossa.txt"
EDIT "A:/orchestra/styles/mybossa.txt"
```

A file's name can have up to 31 letters, figures and underlines before .txt. Change the line that gives the style its name in the list:

```
style   My Bossa
```

Press F1 to save it and leave the editor (not F2, which would try to run it as a BASIC program). Start The Maximite Orchestra, and My Bossa is in the list. You can also keep the card in a PC and use any editor that saves plain text.

## Changes to Try

Make one change at a time, and listen to it.

**Another instrument.** Find the guitar's line, and change `play nylon-guitar` to `play steel-guitar`. The names are in Appendix A.

**Louder, or somewhere else.** Change `volume 70` to another number up to 100. `pan -35` puts the player to the left; 35 would be the right.

**Tidier, or looser.** `loose 5` is how uneven the timing and the loudness are. 0 is a machine, 5 is a good player, 15 is a party. `vary 6` is how often the player changes a pattern: 0 plays exactly what is written.

**One player less.** Put a ' at the start of each line of the part. Everything after a ' is a comment, as in BASIC.

**A player who comes in later.** Write `chorus 2+` after a section's name, and its pattern is kept for the second time through the song and after. If all of a player's A patterns say so, that player is silent in A the first time.

**Another pattern.** This is the change that does most. Add a second or a third pattern under a section, and the player chooses between them. Copy one that is there, change a few characters, and see that each bar still has as many as before:

```
  A
    notes   | 1--- e--1 | 1--3 5--> |
```

**The drummer.** Each row is one drum. Take a row away, or add one:

```
    cowbell | x... x... | x... x... |
```

**The speed.** In `tempo 100-160 usual 128` the first two numbers are the range the style suits, and the third is what a new song gets.

## If There Is a Mistake

When you choose a style that has a mistake, a window says which file, which line and what is wrong. The style that was playing goes on.

![](docs/orchestra/images/mistake.png){width=13}

The commonest is a bar with a character too many or too few. Leave the program, correct the line with EDIT, and start it again. The meanings of the messages are at the end of the reference.

The editor shows the line number at the foot of its screen, so you can go straight to it.
