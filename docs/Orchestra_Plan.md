# The Maximite Orchestra

*16 December 2026. A plan for orchestra.app: chords or a tune go in by touch or mouse, and a band plays them in a chosen
style. The facts below were checked against v8-dev at a24e2e7 (8.00.00RC4). Peter's decisions of the same day are in it
(the last section). Built so far, the same day: the mixer, the arranger, the chord, melody, band and song screens, export
to MIDI and WAV files (steps 1 to 6 and part of 7, below), eight styles, and a demonstration. All of it runs on the G1 and the G3 as orchestra.app.*

Peter, 16 Dec 2026:

> I think we should be able to do something similar from scratch on the CMM2 using the midi/ogg sound capabilities of
> the CMM2 [...] It needs to have an easy user-friendly gui for entering the chords or notes and durations. The hdmi
> touch screen should be perfect for this.

## Summary

- **It can be done, with no change to the firmware.** It is a loadable program in C,
  `RUN "A:/orchestra/orchestra.app"`, on all three generations. The sound stream, the touch
  screen and the drawing it needs are all services already.
- **There is no OGG in the firmware.** What Doom, Heretic and Hexen play their music on is OPL3, the FM synthesiser,
  driven by MIDI. pc386 has an AdLib and a Sound Blaster but no MIDI port, so the band you heard there was almost
  certainly FM as well, and FM alone would give that sound again.
- **The band plays recorded instruments instead** (decided). The program mixes short samples of a real piano, bass, drums
  and so on in its own sound stream. The finished mixer takes 12% of a G3 for a full band, measured; the FM
  synthesiser takes 20% to 54% and has too few voices for a band (below).
- **The screen is 1024x600, MODE 18** (decided on the figures below). 1280x720 works too, at a higher price.
- **Touch and mouse both work, at the same time.** Everything can be done with either alone.
- **Chords go in with one tap each.** The seven chords of the song's key are large buttons; a tap plays the chord,
  writes it in the song and moves on. A tune goes in on a piano on the screen, or by playing along, and the program can
  suggest chords for it.
- **Styles are text files in a small language of their own** ([Orchestra_Styles.md](Orchestra_Styles.md)), so you and
  others can write more. There are eight so far. Band-in-a-Box's name and style files belong to PG Music and are not
  used.
- **The first version worth using is step 4:** chords by touch, six styles, play, save.

## What the CMM2 gives us

| Need | What is there | Consequence |
|---|---|---|
| A steady sound stream | `audio_start`: 16-bit stereo at 44.1 kHz, buffers of 1,024 frames (23 ms), sent by DMA. On a G3 it goes to HDMI at 16 bits as well | The program's own mixer runs in `fill`; a tap is heard within about 50 ms |
| MIDI | `music_play`: a whole MIDI file in memory, on the FM synthesiser | Good for a first listen. It cannot jump to a bar, and a changed chord means starting again |
| Touch | `touch` (services version 25): the first finger, in the screen's pixels. The others by `basic_eval` of `TOUCH(XN n)` | Buttons take one finger; the piano can take several, for chords. Drags and long presses are worked out in the program |
| Mouse | `mouse` (version 4): position, buttons, wheel. Any mouse MMBasic can use | The program draws its own pointer |
| Drawing | `video_mode`, `dma2d_copy`, MMBasic's shapes and fonts | Each changed area is drawn in memory and copied, so nothing flickers |
| Memory | 8 MB on a G2 or G3; about 4.2 MB on a G1 | Only the instruments a song uses are loaded |
| Typing a name | The internet radio's on-screen keyboard (the PicoMite tree's apps/radio) | Reused |

**Why not BASIC?** PLAY NOTE is heard at the next buffer, 46 to 93 ms later, so a rhythm played note by note from BASIC
would be uneven. BASIC could write a MIDI file and play it, but not change the music as it plays.

### FM or samples

| | FM synthesiser (there now) | Sampled instruments (to write) |
|---|---|---|
| Sounds like | A DOS game's music | The instruments themselves |
| Voices | 18. The bank uses two for each note of 97 of the 128 instruments, piano, basses, guitars and strings among them | 32 on a G1, 64 on a G2 or G3, one for each note (two in stereo) |
| Processor | G2: 20% silent, 54% with all voices | G3: 11.5% on average and 13.8% at the busiest for the test song, all included, measured |
| Work | None | Done: a mixer of about 400 lines, and a PC tool that makes the instruments |

The test song in bossa nova has at most 14 notes sounding at once. On FM that needs up to 27 voices, and it is over the
18 for 19% of the time (39% with busy players), so notes would be cut off. FM stays as a way to hear a style before the
sampled instruments exist.

### The mixer, as built

`src/sampler.c`, with `src/play.c`, a player that gives it a MIDI file: `RUN "A:/orchestra/play.app", song.mid`. The second
bossa nova (98 s, 2,978 notes) on the G3 at 480 MHz, 16 Dec 2026, in MODE 1, as first built and as made fuller the same
evening:

| | First | Fuller | The target |
|---|---|---|---|
| The processor, on average and at its busiest | 8.1%, 9.3% | 11.5%, 13.8% | under 20% |
| The longest buffer of 23.2 ms | 3.3 ms | 4.6 ms | under 8 ms |
| Voices at once | 46 of 48 | 67 of 64 and those fading | |
| Notes cut short for want of a voice | none | none | none |
| Instruments | 4.2 MB, read in 4.1 s | 5.1 MB, read in 5.1 s | under 6.5 MB |

In MODE 18 it should take about an eighth more (The display, below).

- **A voice** reads a mono sample with linear interpolation, through a filter that makes a soft note duller, and has an
  envelope of attack, hold, decay, sustain and release. When voices run out the quietest gives way, over 25 ms; the FM
  driver takes the oldest, which is what cut off the strings.
- **The reverb** runs at half the rate and is fed by the guitar, piano, strings and solo instruments, and a little by the bass
  and drums.
- **Checked on the PC** from the same C (`host/make_host.sh`): pitch within 0.1 cent for a test tone, noise 64 dB down (linear
  interpolation's own), every note of the five instruments within 7 cents but the strings' lowest (their own vibrato), no clicks
  at the loops, and no memory errors (address and undefined behaviour checks).
- **Compared with the recording Peter liked** ("really very good"), player by player, with
  [compare.py](../apps/orchestra/host/compare.py). He found the first live version "less full but pretty good", and the
  figures showed why:

| The whole band | Recording | First live | Fuller live |
|---|---|---|---|
| Level of its quieter moments, against the average | -2.3 dB | -3.5 dB | -2.3 dB |
| Width in stereo | 0.32 | 0.22 | 0.31 |
| The piano's quieter moments | -4.7 dB | -14.7 dB | -5.4 dB |
| The guitar's | -3.2 dB | -8.5 dB | -3.9 dB |

  - The samples die away much faster than the recording's instruments: `mkinst.py` now slows their fall (SLOWEST, PLUCK).
  - A note struck again just before its last one ended was silenced by the old one's note off. Fixed in the mixer, and
    arrange.py no longer writes such notes.
  - The strings are in stereo (two voices a note), the drums are placed across the kit, and there is more reverb.
  - The guitar and strings are a little warmer (TONE).

**The instruments** are MuseScore_General's (206 MB, from FluidR3), [under the MIT
licence](https://src.fedoraproject.org/rpms/mscore/blob/f36/f/MuseScore_General_License.md), whose text must go in the zip.
`tools/mkinst.py` makes a file of 0.1 to 2 MB from each: one sample for every four notes or so, a short loop, the fall of
a plucked string measured and given to the envelope, and all at the loudness the liked recording had.

## The display: 1024x600 or 1280x720

The display is read from the SDRAM all the time, over the 16-bit bus that the samples come over. In 16-bit colour,
1280x720 is known to be too much beside a busy program: the web browser's screen showed torn lines (Src/main.c). So Peter
asked for 8-bit 1280x720 to be checked. Measured on the G3 at 480 MHz, 16 Dec, with
[bustest.c](../apps/orchestra/test/bustest.c): the time to mix one buffer of 23.2 ms.

| 8-bit | The display reads, on average | 32 voices | 48 voices | 32 voices, a quarter of the screen copied each frame | Longest of those | Torn lines |
|---|---|---|---|---|---|---|
| 800x600, in the processor's own RAM | nothing | 1.61 ms, 6.9% | 2.44 ms, 10.4% | | | none |
| **1024x600** | 37 MB/s | 1.80 ms, 7.7% | 2.73 ms, 11.7% | 1.99 ms, 8.5% | 3.5 ms | none |
| 1280x720 | 55 MB/s | 1.91 ms, 8.2% | 2.91 ms, 12.5% | 2.27 ms, 9.7% | 4.8 ms | none |

- **Both are usable.** Neither starved the display, even with the copying.
- **1024x600 is the choice.** The display takes a third less of the bus, the longest buffer is a quarter shorter,
  and the picture is 0.6 MB instead of 0.9. A G1, whose SDRAM is slower, gains the most.
- **The fast memories do not help.** With the mixer's code in the ITCM and its sums in the AXI RAM the times were within
  4%: the cost is fetching the samples. So there is no need for a special build.

**The G1** (measured 16 Dec, at 400 MHz, 1024x600) plays every style and every change of style. The sound takes 7 to 14%, its longest
buffer 5.7 ms, and the buffers stay 23.2 ms apart. Its program area leaves 3.1 MB for everything, so it has its own, smaller set of
instruments (`mkinst.py --small`): 1.2 to 1.9 MB a style. Compared on the PC with the full set, the band is as loud and within about
a decibel and a half as balanced up to 11 kHz, and 2 dB softer above. With 32 voices up to 33 notes in 3,047 were cut short. New styles come in
sooner than on a G3, as there is less to load: 0.1 to 1.8 s.

**The G2 and G3 are not held back for the G1** (D3). One program sizes itself as it starts: from the processor's speed
and the memory it is given it takes 32 or 64 voices, reverb or not, and the small or the full set of instruments.

## The screens

At 1024x600 every button is at least 43 pixels high: 12 mm on a 14-inch monitor, 9 mm on a 10-inch one. `-mode 11` gives
1280x720 to anyone who prefers it; the layout is worked out from the screen's size. The screens below are the
G3's own.

**Touch and mouse** share one piece of code, which turns either into press, move and release, so every button, slider
and bar works with both. On the G3 with both plugged in, the program saw both, with no option to set.

| | Touch | Mouse |
|---|---|---|
| Press a button, a piano key, a bar | Tap | Left button |
| Select bars, move a slider, scroll | Draw a finger along | Drag |
| A bar's menu | Hold | Right button, or hold |
| Change a tempo, a volume, scroll the song | | The wheel over it |
| The pointer | Hidden | Shown when the mouse moves; what is under it lights up |

The keyboard works as well: Space plays and stops, the arrows move, and typing `Dm7` and Enter enters a chord.

**Lining touch up with the picture.** MMBasic scales a touch to the whole panel, so a picture with borders would be
touched in the wrong place. That happens if the monitor keeps 1024x600's shape on a 16:9 panel, and on a VGA output,
where MODE 18 is 600 lines in the middle of a 768-line picture (Src/ltdc.c). Song has a **Line up touch** button: two
crosses to tap, and the correction is kept in `orchestra.ini`.

### Chords

![The chord screen](Orchestra_Plan_chords.png)

1. Choose the key once. The big buttons become that key's seven chords, coloured by their job: home, away, wants home.
   Someone who knows no harmony can tap among them and it will sound right.
2. Choose how long a chord lasts: two bars, a bar, two beats or one.
3. Tap chords. Each sounds at once, goes in at the cursor, and the cursor moves on by its length. To split a bar, choose 2
   beats or 1 beat, tap the part of the bar it is for, and tap the new chord.
4. **Make it** changes the chord just entered, or the one selected: 7, maj7, sus4, another bass note.
5. **Any chord...** gives all twelve roots. **Suggest** offers three likely next chords.

- **On the sheet:** tap a bar to go there; draw a finger along bars to select them, then copy, repeat or delete; hold
  one for its menu (insert, A or B part, rest). The sheet scrolls by dragging its left edge, where the part letters are.
- **The band's accents:** Rest (the band stops), Stop hit (one hit, then silence), Hold (the chord rings) and Early
  (the chord comes half a beat ahead).
- **Undo** goes back 60 steps, or 16 on a G1, so nothing a tap does is a worry.

### Melody

![The melody screen](Orchestra_Plan_melody.png)

- **Step by step:** choose a length and tap the piano: the note sounds, goes in at the yellow line, and the line moves on.
  Dotted, Triplet and Rest cover the rest; Join makes the last note longer, over a bar line too.
- **Changing a note:** tap it in the grid. Then a key of the piano gives it another pitch, a length button another length; or
  draw it up and down. Delete takes it out.
- **Several notes** are picked by pressing one and drawing sideways. Triplet then puts three in the time of each two: the
  third repeats the second and stays picked, so a key of the piano gives it its own pitch. Again, and three go back to two. A length is given to each of them, Join
  makes them one, and a key of the piano or drawing up and down moves them all.
- **Play along:** Record counts a bar in, the band plays, and what is played on the piano is put on the nearest eighth (or
  as Snap says). With no chords yet it ticks the beat and gives 16 bars.
- **Green dots** on the keys are the notes of the chord sounding there.
- **Find the chords** says what key the tune seems to be in, and puts chords under every bar or only under the empty ones.
- **Bars** are picked by drawing a finger along them, or with Copy bars: copy, paste, repeat, clear, up and down, loop.
- **The keyboard:** a to g are notes (the nearest one), the up and down arrows move the last by a semitone, 1 to 5 set the
  length, `.` dots it, `t` is a triplet, `r` a rest, `j` joins, and Tab changes between the screens.

The tune moves with the chords when bars are inserted, deleted or repeated and when the key is changed.

### Band

![The band screen](Orchestra_Plan_band.png)

- A new style can be tapped while the music plays. Its drums, bass and first chords player load as the old band plays on, and it
  starts at the next bar after that; its other players join as they arrive. If there is no room for both bands, the old one's
  players leave first, the strings before the bass and drums.
- **Measured on the G3,** eight changes in one performance: the new style came in 0.5 to 3.7 s after it was chosen, at a bar line,
  and its last player 2.6 to 8.3 s after.
- With the keyboard, the up and down arrows go through the styles.
- The volumes act at once. **Off** silences a player, **Solo** silences the others, and the last button makes it play less
  (Simple) or more (Busy).
- The button under a player's name gives it another instrument or kit.
- All but Solo is kept in the song, as lines such as `mix piano 60 busy play organ`.

### Song

![The song screen](Orchestra_Plan_song.png)

- **The picture along the top** is the whole song: the intro, each time through in its parts, the ending. A green line moves along it
  as the band plays. Tap it to play from there.
- **This song:** new, open, save, save under a new name. The song's title at the top left of every screen comes here too.
- **How it is played:** times through, intro, ending, beats in a bar, and takes: the same song played a little differently.
- **Beats in a bar** makes the song 3/4 or 4/4 and chooses a style to suit. A bar keeps its first beats, chords and tune; a chord on
  the fourth beat moves to the third. Undo takes it back. Styles in the other time are shown faintly.
- **Make a file of it:** MIDI (the notes, a track for each player and the tune) or WAV (the sound), into `A:/orchestra/export`. The
  speaker is silent while a WAV is made. On the G3 the 67 s of Amazing Grace took 19 s; MMBasic plays both files. Players that
  are Off are left out, and with Solo on only that one is in it, so the players can be taken to another program one by one.

### The demonstration

**Demo** on the Song screen, or `RUN "A:/orchestra/orchestra.app", -demo`, which goes round and round for a show. A finger is seen
working the real screens, with captions, in 3 minutes 25: four chords are tapped and a band plays them; then **The Maximite Rag** is
played through the Chords, Melody, Band and Song screens, its trio as a bossa nova and as swing, and its last part as ragtime again.
Any touch, click or key stops it and the music at once, presses nothing, and leaves the rag there to be changed. (At first the music
went on to the end of the song. Peter, 17 Dec: "I can't stop the demo".) On a G1 and a G3 each style comes in at the bar meant.

It is a text file, `A:/orchestra/demo.txt`: when (so many seconds later, or a bar and beat of the music) and what (`say`, `tap` a
button by its name, `slide` a player's volume, `open` a song). Anyone can write another.

The Maximite Rag was written for it: 102 bars in the classic form, an introduction, A, B in the minor, A, the trio twice a fourth higher,
and D with stops. A, B and D end on the same four notes, "Max-i-mite... Rag!"; the
others turn the last of them towards what comes next. The style Ragtime was written with it.

## From chords to music

**The song** is bars of four (or three) beats, each beat empty or holding a chord: root, kind (about 30), bass note and
accent. Marks say where part A and part B start. The tune is a list of notes: start, length, pitch.

**A style** is a text file in the language of [Orchestra_Styles.md](Orchestra_Styles.md). Each player has several short
patterns for part A, part B, the fills and the ending, drawn as rhythms and written relative to the chord. From the
bossa nova:

```
part guitar chords play nylon-guitar  range E3-F5  voices 4  vary 6  strum 16  hold
  A weight 2
    hits    | x..x ..x. | .x.. x..n |     ' x the chord, n the next chord early
  A chorus last
    hits    | x.xo x.xo | .x.x o.xn |     ' busier the last time round
```

It has been tried: [arrange.py](../apps/orchestra/host/arrange.py) reads the style and a 16-bar song and writes a MIDI
file. Peter heard the first version on the G3's FM sound, 16 Dec: "Overall it felt sparse, too staccato, not enough variance
between the loops". The causes, measured, and the second version:

| | First | Second |
|---|---|---|
| The guitar sounds, of the time | 61% | 91% |
| The piano sounds, of the time | 31% | 88% |
| Pitched notes at once, on average | 5.8 | 11.8 |
| The bass, the same as the chorus before | 97%, 97% | 55%, 36% |
| The drums, the same as the chorus before | 92%, 87% | 73%, 47% |

The FM chip had also cut off 94% of the string notes, so styles are now judged on sampled instruments, with
[render.py](../apps/orchestra/host/render.py). Peter, of the second version played that way: "much better by the way". The language gained choruses, ringing chords, strums and variation from this.

**For each bar** the program:

1. picks a pattern for each player by weight, with a fill in the bar before a part changes;
2. turns degrees into notes of the chord. Piano, guitar and strings take the voicing nearest to their last one, so the
   chords flow instead of jumping;
3. applies swing and the accents, and moves times and loudness slightly, as people do.

The random choices come from a number kept in the song, so a song plays the same every time until you ask for a new take.

**While it plays** the main loop keeps two bars of notes ready (about 4 seconds at 118 beats a minute), and `fill` starts
each at its exact sample. So a slow card read never disturbs the rhythm, and a changed chord is heard from the next bar
not yet made.

**The styles so far:** bossa nova, pop, slow ballad, rock, blues shuffle, swing, ragtime, and a waltz in 3/4. Candidates for more: country
and reggae.

## From a tune to chords

1. The key: the twelve major and twelve minor keys scored against the tune's notes, weighted by length.
2. The chords: for each half bar, the key's chords and a few neighbours are scored on how well they hold the notes on
   the strong beats.
3. The best path through the bars, counting how naturally each chord follows the last (G7 to C well, G7 to Dm badly),
   and ending at home.

It gives a sensible first version, not a musician's. Tried on five traditional tunes (`host/tunes`, printed by
`host/tunes.c`): the key was right for all five; Oh Susanna came out as a songbook has it and Twinkle Twinkle nearly so; the
others are playable and need some changes by hand.

## The program

`apps/orchestra/`, built by its own make.py like the others, with `--api 25`:

| File | What it does | On the PC too |
|---|---|---|
| export.c | A song as a MIDI or a WAV file | yes |
| music.c | Chords, songs, styles, the arranger, and the harmony the pads need | yes |
| sampler.c | The mixer: voices, envelopes, pan, reverb | yes |
| band.c | Playing live: instruments loaded in the background, the arranger two bars ahead, notes to the mixer at their samples | yes |
| ui.c | The screen, its buttons and windows, touch, mouse and keyboard | yes |
| gfx.c, fontdata.c | Drawing in memory, the palette, the type (DejaVu) | yes |
| plat_cmm2.c, main.c | The firmware's services; the main loop | host/plat_host.c takes their place |
| play.c | A MIDI file to the mixer: a test player | yes |
| tools/ | mkinst.py and sf2.py (SoundFont to instruments), mkfont.py (the type) | PC only |

**How it is tested, with no board:**

- `host/check_arrange.py`: the C arranger against arrange.py, note for note: 81 songs, styles, levels and takes, all the same.
- `host/check_export.py`: the exported files, in seven of the eight styles. The MIDI files have the same events as arrange.py's, and the WAV is the sound heard when
  it plays, to about -66 dB. It also checks that every note of the live band is struck and ended within 2 ms of its time. This
  found that a player's last note before a pause of a bar or more came late and was not heard, in every version until then.
- `host/ui_test.py`: the whole program worked by a scripted finger, mouse and keyboard, its pictures and its sound kept.
- `host/monkey.py`: thousands of presses at random with the memory checked. In all some 97,000 presses so far, 30,000 of them with the song screen in, no crash; they found a song losing its style when it was saved.
- `host/compare.py`: the sound against the recording Peter liked.

 The code that calls the services is kept in main.c and
ui.c, so that the PicoMite's PC3, whose loader is similar, could have it later.

**On the card:** `A:/orchestra/` with orchestra.app, `styles/*.txt`, `inst/*.ins` and `songs/*.txt`. A song is text, so it can be
mailed, edited, or made by a BASIC program. After the chords comes the tune, a bar at a time: notes with their lengths in
beats, `r` a rest, `~` a note that goes on into the next bar:

```
A | C | F C | F C | G7 C |

melody    flute 90
tune | C4:1 C4:1 G4:1 G4:1 | A4:1 A4:1 G4:2 | F4:3/2 F4:1/2 E4:1 E4:1 | D4:1 D4:1 C4:2 |
```


**Memory** (targets):

| | G1 (about 4.2 MB) | G2, G3 (8 MB) |
|---|---|---|
| Program and its data | 0.5 MB | 0.5 MB |
| The picture (1024 x 600) | 0.6 MB | 0.6 MB |
| Instruments | 1.2 to 1.9 MB a style | 2.8 to 5.6 MB a style: longer samples, higher rates, strings in stereo |

**How the instruments lie in memory.** A G3 gives the program 7.5 MB; the bossa nova with a flute for the tune brings what is in use
to 6.5 MB. Each recording of an instrument has a block of its own, 250 KB at the most: in one piece the strings are 2 MB, and
after a few changes of style there was no such block on the G3 with 2.7 MB free. 160 KB are always left for the rest of the
program, so that a song can be saved. On the PC, limited to between 3 and 7 MB, every change of style came in.

**Five things about the firmware to remember:**
- **A long read of the card holds up the main loop, not our sound.** Peter: "large sd reads can stall audio". They do where the main
  loop refills the player; `fill` is in an interrupt, which the card's driver leaves on. Its buffers stayed 23.2 ms apart on
  the G3 through reads of up to 165 ms.
- `fread` in the programs' C library takes 1 KB at a time, and one byte at a time after `setvbuf(_IONBF)`. `read` asks the
  firmware for the whole block. 32 KB took 130 ms unbuffered, and about 30 ms with `read`.
- Its USB messages (a touch screen or mouse connected) are drawn over a program's picture when it was run from the prompt,
  whatever `con_screen` says. The program sets OPTION CONSOLE SERIAL while it runs.
- `fill` runs in an interrupt on MMBasic's small stack and may call no service. Its tables are static and its locals
  few.
- Some touch monitors drop off USB for about 1.6 seconds after a mode change (the G3's present one does not). The program
  sets its mode once, and does not decide at the start that there is no touch screen.

## Steps

| # | Step | Done when |
|---|---|---|
| 1 | **The sound.** Done on the G3, 16 Dec; the G1 is left | Under 20% of a G3 and 8 ms a buffer: 10 to 14%, 4.4 ms, with the screen at 1024x600. Peter: "much better", then "really very good" of the recording, "less full but pretty good" of the first live version, since made fuller |
| 2 | **The music.** Done in C, and the same as arrange.py's | Three known songs sound like a band and not an exercise |
| 3 | **The player.** Done: orchestra.app plays a song's text file with the sampled band | It plays for 10 minutes while the card is read, with no gap (not yet tried) |
| 4 | **The chord screen.** Built, on the G3, 16 Dec: everything above | Someone who has not seen it enters a 16-bar song by touch, with no help and no keyboard; then the same with only a mouse |
| 5 | **The band screen** and five more styles. Built, 16 Dec; eight changes of style in one performance on the G3 with no gap in the sound. | Styles change while it plays, with no break in the beat |
| 6 | **The melody screen,** recording, finding chords. Built, on the G3, 16 Dec (before step 5, at Peter's word) | Recording feels right under a real finger; five well-known tunes get chords that need few changes (two of the five so far) |
| 7 | **Export and release.** The song screen, 3/4, and MIDI and WAV files: done, on the G3, 16 Dec. Tested on the G1 and G3. The manual, [The Maximite Orchestra User Manual](orchestra/The_Maximite_Orchestra_User_Manual.pdf), and a
chapter in the App User Guide that points to it: done, 17 Dec. Left: a test on a G2; the programs zip; licences | The release checklist passes |

Steps 1 and 2 do not depend on each other. Boards are used only when Peter says they are free, and a test that changes the
video mode holds each mode for 20 seconds or so, for the monitor's sake.

## Later, if wanted

- **Yamaha keyboard styles.** Thousands exist. A style file is a MIDI file with [a section saying how its notes follow
  the chord](https://wierzba.hier-im-netz.de/StyleFileDescription_v21.pdf). A PC tool could turn a user's own files into
  ours; we would ship none.
- **A MIDI keyboard or synthesiser** on COM1 at 31,250 baud, with the usual optocoupler circuit for input.
- **A solo player** who improvises over the chords, printed chord sheets, notes on a stave, 6/8 time.

## What could go wrong

| Risk | What we do |
|---|---|
| The music is correct but dull. This is the real difficulty, more than the code | Step 2 is judged by ear, before any screen is made. Styles are text, so they can be tuned without rebuilding |
| A style with more players than the bossa nova | There is room: the mixer uses about an eighth of the processor |
| Two bars ready make edits feel late | Reduce to one bar |
| A small touch panel (7 inches) makes the buttons too small | A second layout, with fewer buttons on each screen |

## Decided (Peter, 16 Dec 2026)

| | Question | Answer |
|---|---|---|
| D1 | Sampled instruments, or FM only? | "sampled" |
| D2 | The screen? | "1280x720 uses quite a lot of bus bandwidth - needs checking. Otherwise 1024x600". Checked above: 1024x600. The first target is the G3 with a multitouch monitor and a mouse |
| D3 | The G1 as well? | "yes, but don't compromise the performance of the G2/3" |
| D4 | The first styles? | "Tbd, need some sort of definition language so they can be added to. bossa-nova a good start" |
| D5 | Its name? | "The Maximite Orchestra" |
| | Mouse | "the UI should support mouse input as well" |
