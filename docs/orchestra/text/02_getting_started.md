# Getting Started

## Installing It

Everything is in one folder, orchestra. Unzip it to the root of the SD card, so that the card has A:/orchestra. Put the card in a PC to do it, as the instruments are about 27 MB.

{widths: 18,34}
| In A:/orchestra | What it is |
| orchestra.app | The program |
| inst | The instruments, for a Generation 2 or a Generation 3 |
| inst_g1 | Smaller instruments, for a Generation 1 |
| styles | The styles, a text file each |
| songs | The songs, a text file each. Yours are saved here |
| demo.txt | What the demonstration does |
| README.txt, licences | A short note, and the licences of the program's parts |
| The_Maximite_Orchestra_User_Manual.pdf | This manual, to read on a PC |
| export | The WAV, MIDI and MOD files that you make. The program makes this folder |
| orchestra.ini | What the program remembers: the last song, and how the touch screen is lined up. It makes this file too |

The program uses the instruments that suit the machine. On a Generation 1 it uses inst_g1, so the same card works in either. If the card will only ever be used in a Generation 1 you can leave out the folder inst, and if it never will be you can leave out inst_g1.

## Starting It

```
RUN "A:/orchestra/orchestra.app"
```

It opens the song you had last, and says Loading the band while it reads the instruments, which takes from two to six seconds. You can begin work at once. To open another song, put its name after a comma, without quotes:

```
RUN "A:/orchestra/orchestra.app", summer
```

The screen changes to 1024 x 600, so your monitor may take a moment to lock on.

## The Demonstration

The best introduction is to watch it for three minutes:

1. Touch **Song**, at the top right.

2. Touch **Demo**.

A finger is seen working the real screens, with captions. It makes a song from four touches, then plays The Maximite Rag, which was written for this program, as ragtime, as a bossa nova, as swing, and as ragtime again. Touch the screen, click or press a key at any moment to stop it. The rag is left there for you to try things on.

![](docs/orchestra/images/demo.png){width=13}

For a show, or a shop window, this plays it again and again until it is touched:

```
RUN "A:/orchestra/orchestra.app", -demo
```

## Finding Your Way About

Every screen has the same two rows. The one along the top says what the song is:

{widths: 14,38}
| Along the top | What it is |
| The song's title | Touch it for the Song screen, to open, save or start a song. A * after the title means there are changes that are not saved |
| The key | Touch it to choose another. The song can be moved to the new key, or only the buttons changed |
| The tempo | The speed, in beats a minute. Touch it to change it, or to tap the beat yourself |
| The style | Touch it for the list of styles |
| Chords, Melody, Band, Song | The four screens. The yellow one is the one you are on |

The row along the bottom plays the song, and is the way back from a mistake:

{widths: 14,38}
| Along the bottom | What it does |
| Play | Plays the whole song from its beginning. While it plays it is **Stop** |
| From here | Plays from the bar you are on |
| Loop | Plays round and round: the song, or the bars you have picked |
| Count in | One bar of clicks first. Touch it to have none |
| The message | Where you are, what is playing, or what to do next |
| Undo, Redo | Take back your changes one by one: the last 60, or 16 on a Generation 1 |
| Quit | Leaves the program, asking first if anything is not saved |

The music goes on while you change screens, and while you change the song: a chord you alter is heard when the band comes to it. The band has its next two bars ready, so a change just ahead of it is heard the next time round.

{widths: 16,18,18}
| To do this | Touch screen | Mouse |
| Press a button, a piano key or a bar | Touch it | Left button |
| Pick several bars or notes; move a slider | Draw a finger along | Drag |
| See what can be done with a bar | Hold a finger on it | Right button |
| Change the tempo or a volume a little | | Turn the wheel over it |

## If the Touch Screen Presses the Wrong Place

Some monitors do not stretch the picture over the whole of the glass. On the Song screen use **Line up touch...** and touch the middle of two crosses. It can be pressed with the mouse if touching it does not work. The correction is remembered.

## Leaving It

Touch **Quit**, or press Ctrl-C. Ctrl-C leaves at once, and does not ask about changes that are not saved.
