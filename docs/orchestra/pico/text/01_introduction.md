# Introduction

The Maximite Orchestra plays your songs. You give it the chords, and a tune if you have one, by touching the screen; you choose a style, such as a bossa nova or a slow ballad; and a band of sampled instruments plays it, with an introduction, fills between the parts and an ending. It runs on the PicoMite by itself, with no PC and no other software.

You do not need to read music, or to know any harmony. The buttons for chords are only ever the ones that fit your song's key, and each is heard as you touch it.

![](docs/orchestra/pico/images/cover.png){width=10.5}

## What It Can Do

- **Make a band play from a few touches.** Four chords are enough to hear drums, bass, guitar, piano and strings.
- **Take a tune** that you tap in note by note, or play along with the band, and suggest chords for it.
- **Change its style while it plays.** The new band comes in at a bar line, in time.
- **Mix the band:** each player has a volume, an instrument of your choice, a Solo button, and can be asked to play more or less.
- **Play the same song differently** each time you ask for a new take, as people do.
- **Make a file of a song:** a WAV file of the sound, a MIDI file of the notes for another program, or a MOD file to play in a game of your own.
- **Learn new styles.** A style is a text file, and half of this manual is about changing them and writing your own.

## What It Is Not

It does not record sound: there is no microphone, and no singer. The tune is one note at a time. The band plays in 4/4 or in 3/4, at one speed through a song, and in one key at a time, though the chords can go wherever you like.

## What You Need

- An RP2350 PicoMite with HDMI and PSRAM, and firmware V8.00.00RC6 or later. It has been run on a Pico Computer 3, with the PicoMitePC3 firmware. The same firmware is for the Pico Computer 2 and the Olimex RP2350pc, and the PicoMiteHDMIUSB firmware should do on a board with PSRAM, but it has not been tried on those yet. It does not run on a PicoCalc or with an LCD panel.
- `OPTION RESOLUTION 640x480`. It has been tried with the processor at 378 MHz, `OPTION RESOLUTION 640,378000`, where a band takes about a fifth of its time.
- `OPTION AUDIO` set for your sound output. It has been tried with I2S.
- A USB touch screen, or a mouse. Either is enough for everything, and both can be used at once. A touch screen is the better of the two for the piano keys.
- Headphones, speakers or an amplifier on the sound output.
- About 8 MB of the SD card, and 10 MB for each minute of the WAV files that you make.

A keyboard is useful but not needed. The program has one on the screen for naming a song.

## About This Manual

Getting Started and Your First Song take about ten minutes, and are all you need to enjoy it. Getting the Best Out of It is a way of working that takes a song from an idea to a finished file. Then there is a chapter for each of the four screens, and four on style files: changing one, writing a new one, and the full reference for both, with the song files after them.

In this manual **bold** words are the names of buttons, and what you type is `in this type`. To *touch* something also means to click it with the mouse's left button.
