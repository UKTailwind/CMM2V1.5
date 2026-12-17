**The Maximite Orchestra: a band for your songs, on the Colour Maximite 2**

Touch four chords, press Play, and a band plays them: drums, bass, guitar, piano and strings, with an introduction, fills and an ending. That is The Maximite Orchestra, a new program for the Colour Maximite 2. It is made for a USB touch screen, works as well with a mouse, and you do not need to know any music to use it.

This video is its demo, which the program plays by itself. The tune is The Maximite Rag, written for the occasion:

**https://www.youtube.com/watch?v=g-nnDlfEUQs**

<<< put 1_chords.png here >>>

*The Chords screen. The big buttons are the chords that fit the key, so it is hard to go wrong.*

## What it does

- **Chords by touch.** Each one is heard as you touch it, and goes into the song.
- **A tune,** tapped in on a piano on the screen or recorded as you play along. It can also suggest chords for a tune that has none.
- **Eight styles:** bossa nova, pop, slow ballad, rock, swing, blues shuffle, ragtime and waltz. Change the style while it plays, and the new band comes in on the bar.
- **A mixer.** Every player has a volume, Off and Solo, can be asked to play more or less, and can be given another instrument.
- **WAV and MIDI files** of the finished song.

<<< put 2_band.png here >>>

*The Band screen, with the ragtime band at work.*

<<< put 3_melody.png here >>>

*The Melody screen, where the tune is tapped in or played. The green dots show the notes of the chord being played.*

The instruments are sampled, not the FM synthesiser, and the program mixes them itself. A whole band takes about 10 to 16% of the processor, on a G1 as well as a G3.

## What you need

- A Colour Maximite 2 with firmware 8.00.00RC2 or later.
- A USB touch screen or a mouse.
- A monitor that accepts 1024 x 600.

## Installing it

**1.** Download the zip, about 25 MB, nearly all of it instruments:

**https://github.com/UKTailwind/CMM2V1.5/releases/download/orchestra/CMM2_Maximite_Orchestra.zip**

**2.** Unzip it to the root of your SD card, with the card in a PC. Everything goes into one folder, `orchestra`.

**3.** Start it:

```
RUN "A:/orchestra/orchestra.app"
```

Touch **Song** and then **Demo** to see what is in the video. This plays the demo round and round, until it is touched:

```
RUN "A:/orchestra/orchestra.app", -demo
```

The manual is in the same folder, as a PDF. It starts with a first song in ten minutes.

## On the PicoMite too

It also runs on a Pico Computer 3, in 640 x 480. That version is a smaller zip, about 7.5 MB, with its own manual:

**https://github.com/UKTailwind/CMM2V1.5/releases/download/orchestra/PicoMite_Maximite_Orchestra.zip**

It needs firmware V8.00.00RC6 or later, OPTION RESOLUTION 640x480, OPTION AUDIO, and a USB touch screen or a mouse. Unzip it to the root of the SD card and start it:

```
RUN "B:/orchestra/orchestra.app"
```

It has not been tried on other PicoMite boards yet, and it does not run on the PicoCalc. Songs and styles are the same files on both machines.

## Write your own styles

A style is a text file, so you can change one with EDIT or write a new one. This is enough for a bass and drums that play:

```
style   Plain Rock
meter   4/4
tempo   100-150 usual 124
grid    8

part drums  drums  kit rock
  A
    hat     | xxxx xxxx |
    kick    | x... xx.. |
    snare   | ..x. ..x. |

part bass   line   play pick-bass  range E1-G2
  A
    notes   | 1111 1115 |
```

Each character is a step in time, and the numbers are notes of whatever chord is being played, so one pattern fits every song. The manual builds a complete reggae style step by step and describes everything a style can do.

## Please try

This is a first release. It has been run on a G1 and a G3. I would like to know:

- whether it runs on a G2, which it has not been tried on
- how it is with your touch screen, and whether recorded notes land where you meant them
- which styles you would like next

If you write a song or a style that you like, post it here. They are small text files.

The program is free under the MIT licence. Its instruments are made from the MuseScore_General SoundFont, by S. Christian Collins, from the work of Frank Wen and Michael Cowgill, also under the MIT licence.
