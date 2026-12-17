# The style language of The Maximite Orchestra

*16 December 2026. Eight styles are written in it so far: Bossa Nova, Pop, Slow Ballad, Rock, Swing, Blues Shuffle, Ragtime and, in 3/4, Waltz, in
[apps/orchestra/styles](../apps/orchestra/styles). [arrange.py](../apps/orchestra/host/arrange.py) tries a style on the PC. For users, the language is described in
[The Maximite Orchestra User Manual](orchestra/The_Maximite_Orchestra_User_Manual.pdf), with a style built step by step.*

A style is a text file in `A:/orchestra/styles`. Put a new file there and it is in the program's list: nothing is
compiled, and EDIT on the Colour Maximite 2 is enough to write one. It says what each player plays in two bars or so,
**relative to the chord**, so the same pattern fits any song.

## A complete small style

```
style   Plain Rock
meter   4/4
tempo   100-150 usual 124
grid    8                             ' eighth notes: 8 cells in a bar

part drums  drums  kit rock
  A
    hat     | xxxx xxxx |
    kick    | x... xx.. |
    snare   | ..x. ..x. |
  fill
    snare   | ..x. xxxX |

part bass   line   play pick-bass  range E1-G2
  A
    notes   | 1111 111> |

part guitar chords play rock-guitar  range E3-E5  voices 3
  A
    hits    | x--- --x- |
```

One character is one step in time, so a pattern looks like its rhythm. Spaces inside the bars are ignored; use them to
group the beats. `|` marks the bars, and a pattern may have several. A `'` starts a comment, as in BASIC.

## The start of the file

| Line | Meaning |
|---|---|
| `style NAME` | The name in the list |
| `meter 4/4` | Or 3/4. A song can only use styles in its own time |
| `tempo 100-160 usual 128` | The speeds it suits, and the one a new song gets |
| `grid 8` | Cells in a bar. In 4/4: 8 for eighths, 16 for sixteenths, 12 for triplets |
| `swing 50` | Where the second half of each beat falls, in hundredths of the beat: 50 is even, 67 a full swing. With `grid 16` and `swing 67` the first three cells of a beat are its three triplets, and the fourth is a grace before the next beat |
| `build 18` | How much louder the last chorus is than the first, in hundredths |

## The players

`part NAME KIND options`, one for each player. The kind says how its cells are read.

| Kind | For | Row names | Cells |
|---|---|---|---|
| `drums` | The drum kit | One row for each drum: `kick snare rim hat open pedal ride crash lowtom...` | `.` nothing, `o` soft, `x` normal, `X` loud |
| `line` | One note at a time: bass, riffs, arpeggios | `notes` | The degrees below, `-` hold, `.` silence |
| `chords` | Whole chords: piano, guitar, strings | `hits` | `o x X` the chord, `n` the next chord early, `-` hold, `.` silence |

| Option | Meaning |
|---|---|
| `play upright-bass`, `kit brush` | The instrument or the drum kit |
| `range E1-G2` | Its lowest and highest notes, an octave apart or more. C4 is middle C |
| `voices 4` | The most notes in a chord |
| `volume 80` | 0 to 100: where the slider starts |
| `pan -35` | Where the player sits: -100 left to 100 right |
| `loose 5` | How human the timing and loudness are: 0 exact, 5 natural, 15 sloppy |
| `hold` | Each note rings until the next one, or until the chord changes. Without it a note lasts its own cells only, which sounds clipped on a guitar or a piano |
| `power` | Only the root, its fifth and the octave, whatever the chord: a rock guitar's power chords |
| `legato` | As `hold`, and notes that two chords share are not struck again (strings, organ) |
| `strum 16` | A chord's notes spread over this many milliseconds, as fingers or a plectrum do |
| `vary 5` | How freely the player changes the patterns, 0 to 10: a hit left out or added, a fifth above instead of below, another position for the chord, hands higher as the song goes on, four bars that swell and fall. A drum part's kick, rim, crash and claves are never changed |

### The notes of a line

| Cell | Plays |
|---|---|
| `1` to `7` | That degree of the chord: 1 the root, 3 **the chord's own** third (minor under Am), 5 and 7 likewise |
| `8` | The root an octave up |
| `a` to `g` | Degrees 1 to 7 an octave down: `e` is the fifth below |
| `n` | The next beat's root, early |
| `>` | A semitone below or above the next beat's root, leading to it |

Under C/E the 1 is E. If the chord has no seventh, 7 plays the sixth, or the minor seventh of a minor chord.

A row called `loud` under a line's or chords' row gives each step a loudness from 1 to 9, where `o x X` are not enough.

**Nobody writes the notes of the chords.** Each chords player takes the arrangement of the chord's notes that moves
least from its last one, inside its range, and leaves the root to the bass when there are more notes than voices.

## The sections

Under a part, a section's name starts a pattern:

| Section | When it is played |
|---|---|
| `A`, `B`, `C`, `D` | In that part of the song. A part with no B plays its A |
| `fill` | The last bar before the song changes part. One bar |
| `intro` | Before the song. Without one, A is played |
| `ending` | The last bar, on the key's chord |

After the name:

| Option | Meaning |
|---|---|
| `weight 3` | Chosen three times as often as a pattern of weight 1. Two or more patterns for one section are what keep a song from sounding like a machine. The one just played is three times less likely to come next |
| `chorus 2`, `chorus 2+`, `chorus last` | Only that time through the song, or from that time on. This is how a band grows: congas from the second chorus, the ride cymbal in the last |
| `simple`, `busy` | Used when the Band screen's button for this player says so |
| `every 4` | Played only in each fourth bar |
| `first` | Played only as a section begins: the crash after a fill |

A pattern that names this chorus, this level or this bar is used **instead of** those that name none.

A player with no pattern for a section is silent in it. That is useful: the bossa's strings wait for the first B.

## What makes a style sound alive

Learnt from the first bossa nova, which Peter heard as "sparse, too staccato, not enough variance between the loops":

- **Let chords ring:** `hold` on guitars and pianos, `legato` on strings. The guitar went from sounding 61% of the time to
  over 90%.
- **Write at least three patterns** for each player's A and B, and some for `chorus 2+` and `chorus last`.
- **Bring players in one by one,** and give every player some `vary`.
- **A song may be all A** (a twelve-bar blues is). Then only `chorus 2+` and `chorus last` can make it grow.
- **Balance by the kit and the bass.** Beside the bossa's, the first volumes of the other five had their drums too low.
- **[measure.py](../apps/orchestra/host/measure.py)** shows it in figures: how much of the time each player sounds, and how
  alike the choruses are.

## What the song does to a style

| In the song | What happens |
|---|---|
| `Dm7 G7` in one bar | The pattern goes on, each note taking the chord of its moment |
| `<F7` (Early) | The chord comes half a beat ahead |
| `Gm7!` (Stop hit) | The whole band hits it once, then silence until the next chord |
| `Bb6_` (Hold) | The whole band hits it and lets it ring |
| `rest` | Silence |

## Mistakes

The program names the file, the line and what is wrong. These are arrange.py's own words:

```
bossa.txt, line 12: bar 1 of "hat" has 7 cells, not 8
bossa.txt, line 39: "z" cannot be a cell of "notes"
bossa.txt, line 53: no instrument is called "nylon-gitar"
```

A style with a mistake stays in the list, in grey, and tapping it shows the message.

## Trying a style on the PC

```
python apps/orchestra/host/arrange.py --check apps/orchestra/styles/bossa.txt
python apps/orchestra/host/arrange.py apps/orchestra/songs/summer.txt summer.mid --style bossa --level busy
```

The MIDI file plays on the PC, or on the Colour Maximite 2 with `PLAY MIDIFILE "summer.mid"`. **Do not judge a full style on
the Colour Maximite 2's FM sound:** its 18 voices cut off nearly every held string note. render.py plays the song with
sampled instruments into a WAV file instead, as the program will:

```
python apps/orchestra/host/render.py apps/orchestra/songs/summer.txt summer.wav
```

It uses the instruments that come with Windows, which are for listening on the PC and are not ours to give away. On a Colour
Maximite 2 with the instruments on its card, `RUN "A:/orchestra/play.app", summer.mid` plays it live with our own.

## Not in it yet

- Styles in 6/8, and patterns longer than the song's section.
- Patterns chosen by the kind of chord (a walk that differs under minor chords). It fits as an option later, without
  changing existing files.
