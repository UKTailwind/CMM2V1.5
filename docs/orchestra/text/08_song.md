# The Song Screen

![](docs/orchestra/images/song.png){width=17}

{widths: 5,47}
| No. | What it is |
| 1 | The whole song on one line. The green mark moves along it as the band plays. Touch it anywhere to play from there |
| 2 | The song's title. Touch it to save the song under another name |
| 3 | The demonstration |
| 4 | Lines up the touch screen with the picture |
| 5 | How many times the song is played through, 1 to 8 |
| 6 | The introduction: the last bars of the song, played first |
| 7 | An ending: one more bar on the home chord |
| 8 | Beats in a bar: 4/4, or 3/4 |
| 9 | The take: the same song, played a little differently |
| 10 | Makes a WAV file |
| 11 | Makes a MIDI file |
| 12 | Makes a MOD file |

## Opening and Saving

![](docs/orchestra/images/open_song.png){width=13}

**Save** keeps the song under its name, and asks for one the first time. The songs are text files in A:/orchestra/songs, so they can be copied, sent to someone, or edited (see Song and Demonstration Files). The program asks before anything that would lose changes you have not saved.

Nine songs come with the program. Summer Rain and Blue Kitchen were written to try styles with, and The Maximite Rag for the demonstration. The others are old tunes that belong to nobody: Amazing Grace, House of the Rising Sun, Ode to Joy, When the Saints, Oh Susanna and Twinkle Twinkle. Oh Susanna has a tune and no chords, so the tune is all you will hear: it is there to try **Find the chords...** on.

## Three Beats or Four

Touching **3** makes the song a waltz: it changes to a style in 3/4. Each bar keeps its first three beats. A chord on the fourth beat moves to the third, and a tune loses what it had on the fourth. **Undo** takes it all back.

![](docs/orchestra/images/waltz.png){width=13}

## Making a WAV File

**WAV file** makes a file of the sound, exactly as you would hear it. The speaker is silent while it is made. It is faster than playing: a song of a minute takes about 20 seconds on a Generation 3. **Stop** gives up, and leaves no file.

![](docs/orchestra/images/wav.png){width=13}

It is 16-bit stereo at 44,100 samples a second, 10 MB for each minute. MMBasic plays it:

```
PLAY WAV "A:/orchestra/export/summer.wav"
```

## Making a MIDI File

**MIDI file** writes the notes, with a track for each player and one for the tune, named as on the Band screen. Music programs read it, and so does MMBasic, on its own FM synthesiser:

```
PLAY MIDIFILE "A:/orchestra/export/summer.mid"
```

That will sound much thinner than the WAV file: a MIDI file holds the notes and not the instruments.

## Making a MOD File for a Game

A **MOD file** has the notes and the sounds together, usually in less than a tenth of the room that a WAV file takes. MMBasic plays it while your program runs, so it is the one to choose for music in a game:

```
PLAY MODFILE "A:/orchestra/export/summer.mod"
```

**MOD file...** asks two things first.

![](docs/orchestra/images/mod.png){width=13}

{widths: 12,40}
| Choice | What you get |
| Full | 32 channels, and the best sound. A song of a minute or two is 400 to 800 KB. Playing it takes 20 to 25% of the processor |
| Small | 16 channels, and shorter and duller sounds, in about half the room. It takes a little less of the processor. In a busy song some notes are cut short |
| Over and over | For a game. The intro is played once. Then the song goes round without a gap, with no ending, until PLAY STOP |
| As it is | From the intro to the ending. It starts again by itself unless you give PLAY MODFILE an interrupt, which is called when it ends |

It takes a few seconds to make. The sounds are 8-bit and have no reverb, so it is a little rougher than the WAV file. Only one kind of song does not fit: one with more than about 500 bars, counting every time through.

Other MOD players on a PC can play it if they know files of 16 and 32 channels. The trackers of the Amiga, which have four, cannot.

## Where the Files Go

All three kinds have the song's file name and go in A:/orchestra/export. Making one again replaces the one before. Players that are off are left out.
