# Style File Reference

Everything that a style file can hold. The examples are all from styles that work.

## The File

- It is plain text, named something.txt, in A:/orchestra/styles. The list shows up to 24 styles, in the order of their file names.
- A ' starts a comment, which goes on to the end of the line. Blank lines are ignored.
- Spaces at the start of a line are only for looks. Between the words of a line any number will do.
- Capitals matter: `x` and `X` are different, and the words are all in small letters, but for A, B, C, D and the names of notes.

It has a head, then a part for each player. Under each part are its sections, and under each section the rows of a pattern.

## The Head

{widths: 17,35}
| Line | What it means |
| style My Bossa | The name in the list, up to 27 characters |
| meter 4/4 | 4/4 or 3/4. A song can only use styles in its own time |
| tempo 100-160 usual 128 | The slowest and the fastest speed it suits, and the one a new song gets, in beats a minute |
| grid 8 | The steps in a bar, from 3 to 48. It must be a multiple of the beats in the bar |
| swing 50 | Where the middle of each beat falls, in hundredths of the beat: 50 is even, 67 a full swing. From 50 to 75 |
| build 18 | How much louder the last time through is than the first, in hundredths. From 0 to 50 |

Leave one out and you get 4/4, tempo 60-200 usual 120, grid 8, swing 50 and build 0.

**Choosing the grid.** In 4/4, 8 gives eighth notes and 16 sixteenths. In 3/4 they are 6 and 12. Use the smallest that holds what you want: patterns are easier to write and to read.

**Swing.** It moves what falls between the beats and leaves the beats alone. With grid 16 and swing 67, the first three steps of a beat are its three triplets, and the fourth comes just before the next beat:

![](docs/orchestra/images/swing.png){width=15}

So a shuffle on the hi-hat is `x.x.` for each beat, and a run of triplets is `xxx.`. The tune swings with the band.

## The Players

A player is one line: `part`, a name, a kind, then options in any order.

```
part guitar chords play nylon-guitar  range E3-F5  volume 70  strum 16  hold  pan -35
```

The name is up to 15 characters, with no spaces. It is shown over the player's slider. Use the usual names (drums, bass, guitar, piano, strings): a song keeps its volumes by the players' names, so they carry over from one style to another. There can be 12 players.

{widths: 9,25,9,14}
| Kind | For | Its rows | Its steps |
| drums | A drum kit, or some drums of it | One for each drum, by its name | . o x X |
| line | One note at a time: a bass, a riff, a solo instrument | notes | . - 1 to 8, a to g, n, > |
| chords | Whole chords: a piano, a guitar, strings | hits | . - o x X n |

These are the options. Hold, legato and power are words by themselves, and the others have something after them:

{widths: 15,9,33}
| Option | If left out | What it does |
| play upright-bass | Needed | The instrument (Appendix A has the names) |
| kit brush | Needed | For drums, in place of play: standard, rock, jazz, brush or electronic |
| range E1-G2 | Needed, but not for drums | The lowest and highest notes, an octave apart or more. C4 is middle C |
| voices 4 | 4 | The most notes in a chord, 1 to 6 |
| volume 80 | 80 | 0 to 100: where the slider starts |
| pan -35 | 0 | From -100, the left, to 100, the right |
| loose 5 | 0 | How uneven the player is in time and loudness, 0 to 30. 3 to 5 is natural |
| vary 5 | 0 | How freely the player changes the patterns, 0 to 10 |
| strum 16 | 0 | Spreads a chord's notes over this many thousandths of a second, as fingers or a plectrum do, 0 to 60 |
| hold | | Each note or chord lasts until the player's next one, or until the chord of the song changes |
| legato | | As hold, and notes that two chords share are not struck again |
| power | | For chords: only the root, its fifth and the octave above, whatever the chord. For a distorted guitar |

**How long a note lasts.** Without hold, a note lasts for its own step and the steps with a - after it, and a . is silence. With hold, it lasts until the next one, however many steps that is, and a . after it does not stop it.

**The bass.** A line whose range starts below A2 is taken to be the bass. The chords players then leave the root to it when a chord has more notes than they have voices, and it is kept out of the reverberation, as drums are.

**What vary does.** At 10, about one soft drum stroke in four is changed or left out, one hit in seven of a chords player is left out, and some are added. A bass goes now to the fifth above and now to the one below, and slides into the next bar. Chords players also take other positions of the same chord, higher as the song goes on. The kick, the rim, the crash and the claves are never changed, as the rhythm hangs on them, and a chords player never leaves out the first hit of a bar. At 5 all of this is half as common.

## Drum Rows

{widths: 12,14,12,14}
| Row | Drum | Row | Drum |
| kick | Bass drum | ride | Ride cymbal |
| snare | Snare drum | bell | Bell of the ride |
| rim | Stick across the snare | crash | Crash cymbal |
| hat | Closed hi-hat | tambourine | Tambourine |
| open | Open hi-hat | cowbell | Cowbell |
| pedal | Hi-hat closed by the foot | shaker | Shaker (maracas) |
| lowtom | Low tom | cabasa | Cabasa |
| midtom | Middle tom | claves | Claves |
| hightom | High tom | triangle | Triangle |
| clap | Hand clap | hibongo, lobongo | Bongos |
| | | hiconga, loconga | Congas |

A closed hi-hat or the pedal stops an open one, as on a real kit. Every kit has every drum. A pattern can have ten rows, and a style can have two drums players, such as a drummer and a percussionist with a slider of his own.

## The Notes of a Line

{widths: 11,41}
| Step | What it plays |
| 1 to 7 | That degree of the chord. 1 is the root. 3, 5 and 7 are the chord's own: 3 is minor under Am |
| 8 | The root, an octave up |
| a to g | Degrees 1 to 7, an octave down: e is the fifth below |
| n | The root of the next beat's chord, early |
| > | The note a semitone away from the next beat's root, leading into it |
| - | Goes on with the note before |
| . | Nothing |

2, 4 and 6 are the notes between. If the chord has no seventh, 7 plays the minor seventh of a minor chord and the sixth of a major one, which both fit. Under C/E the 1 is E, as the bass of that chord is E. A note that falls outside the player's range is moved by an octave until it is inside.

## The Hits of a Chords Player

`o` is soft, `x` normal and `X` loud. `n` plays the chord of the next beat, early, which pushes the music on. The player chooses the notes: of all the ways to play the chord inside the range, the one nearest to the last.

A wider range gives more choice, and the player wanders more. An octave and a half to two octaves suits most parts.

## Loudness in More Steps

Where o, x and X are not enough, put a row called loud under a line's or a chords player's row, with a figure from 1, the softest, to 9 over each step that plays:

```
part bass   line   play finger-bass  range E1-A2
  A
    notes   | 1--1 5-8- |
    loud    | 9..3 6.4. |
```

o is about 3, x about 6 and X about 8 on the same scale.

## The Sections

{widths: 11,41}
| Section | When it is played |
| A, B, C, D | In that part of the song. A player with no pattern at all for B, C or D plays A there |
| fill | The last bar before the song changes part, and the last bar of the introduction and of each time through. One bar long. A player without one goes on with his pattern |
| intro | The introduction. A player without one plays A |
| ending | The last bar, on the home chord. A player without one is silent |

A song with no marks is all A.

After the section's name come its options. They say when the pattern may be used:

{widths: 15,37}
| Option | When |
| weight 3 | Any time, but chosen three times as often as a pattern of weight 1. From 1 to 16 |
| first | Only as the section begins |
| every 4 | Only in the fourth bar of the section, the eighth and so on |
| chorus 2 | Only the second time through the song |
| chorus 2+ | The second time through and after |
| chorus last | The last time through |
| simple, busy | Only when the button on the Band screen says so |

## How a Pattern Is Chosen

A player chooses a pattern when a section begins, after a fill, and when the last pattern has come to its end. The choice is made like this:

1. The patterns for the section are taken, less those whose options say not now.

2. If any of them asks for this moment by name, the others are put aside. Simple or busy comes first, then first, then every, then chorus. So a pattern marked chorus last replaces the plain ones in the last chorus, and does not merely join them.

3. One is chosen by chance, by the weights. The one just played counts for a third of its weight, so that patterns seldom repeat.

If there is none left, the player is silent for that bar.

It is not chance alone, though: it all follows from the number of the song's take, so a take is the same each time it is played.

**About every.** It is looked at only when a pattern is chosen. If the player's other patterns in that section are two bars long, the fourth bar falls in the middle of one, and the special pattern is never reached. Make the others one bar long.

## What the Song Does to the Patterns

{widths: 17,35}
| In the song | What happens |
| Two chords in a bar | The pattern goes on, and each note takes the chord of its moment |
| Early | The chord is taken from half a beat before |
| Stop hit | All the players strike the chord together, then are silent until the next chord. The drums play the kick and the snare |
| Hold | All strike it and let it ring. The drums play the kick and the crash |
| Rest | Silence |

## Limits

12 players, 160 patterns, 10 rows in a pattern, and 199 steps in a row: 12 bars with a grid of 16. The whole file can be 59,000 characters. The styles that come with the program have from 37 to 70 patterns and are under 7,000.

## Messages

{widths: 26,26}
| Message | What to do |
| bar 1 of "hat" has 7 cells, not 8 | A bar has a character too many or too few. Count them, leaving out the spaces |
| "kick" has 2 bars where the rows above have 1 | The rows of one pattern must all have the same number of bars |
| no drum is called "bongo" | Use a name from the table of drum rows |
| "9" cannot be a cell of "notes" | That character means nothing in this kind of row. Look at the table for the kind |
| "hits" is not a row of a line part | A line has a row called notes, and a chords player one called hits |
| no instrument is called "upright" | The name is not in Appendix A. A hyphen joins its words |
| no kit is called "loud" | The kits are standard, rock, jazz, brush and electronic |
| "E1" is not a range such as E1-G2 | A range is two notes with a hyphen and no spaces |
| a range must be an octave or more | Give the player more room |
| the part needs a range, such as range E1-G2 | Only drums need no range |
| the part needs play and an instrument | The player has no instrument. For drums it asks for a kit |
| part needs a name and a kind: drums, line or chords | A word is missing after the name |
| part does not know "loud" | The word is not one of the options of a player |
| volume needs a number from 0 to 100 | Other options say the same with their own limits |
| a section does not know "twice" | The word after the section is not one of its options |
| chorus is written: chorus 2, chorus 2+ or chorus last | Use a figure, or last |
| a row of cells with no section above it (A, B, fill...) | The row has no player, or no section such as A, above it |
| a fill is one bar | Fills are one bar long. Write two fills instead |
| a section with no rows | A section has been named and no rows follow it |
| grid 10 does not divide into 4 beats | Use a multiple of 4 in 4/4, or of 3 in 3/4 |
| tempo is written: tempo 100-160 usual 128 | Write all three numbers, in that form |
| "metre" is not a word it knows | A word at the start of a line is spelt wrongly, or a row has lost its upright bars |

The number at the start of a message is the line in the file, with blank lines and comments counted. One without a number is about the whole file.

The program stops at the first mistake, so there may be another after you have put it right.
