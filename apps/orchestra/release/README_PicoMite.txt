The Maximite Orchestra, for the PicoMite
========================================

A band for your songs. Touch some chords, choose a style and press Play: sampled
drums, bass, guitar, piano, strings and others play them, with an introduction,
fills and an ending. Add a tune, change the style while it plays, mix the band,
and make a WAV, MIDI or MOD file of the result. It needs no knowledge of music.

What you need
-------------
An RP2350 PicoMite with HDMI and PSRAM, firmware V8.00.00RC6 or later, and:

  a USB touch screen or a mouse
  OPTION RESOLUTION 640x480
  OPTION AUDIO set for your sound output
  an SD card (drive B:) with 8 MB free

It has been run on a Pico Computer 3, with the PicoMitePC3 firmware at
OPTION RESOLUTION 640,378000 and I2S sound. A band then takes about a fifth of
the processor's time. Not tried yet: the Pico Computer 2, the Olimex RP2350pc,
the PicoMiteHDMIUSB firmware, other processor speeds, and PWM sound. It does not
run on a PicoCalc or with an LCD panel.

Installing it
-------------
Unzip everything to the root of the SD card, keeping the folders, so that the
card has a folder B:/orchestra. Put the card in a PC to do this, or copy the
files by TFTP. XMODEM will not do for orchestra.app: it makes the file a little
longer, and RUN then refuses it.

Keep it on B: and not on A:, which is the flash memory: the sound stops while
that is written to.

Starting it
-----------
At the MMBasic prompt:

  RUN "B:/orchestra/orchestra.app"

To see what it can do, touch Song at the top right, then Demo. Touch the screen,
click or press a key to stop the demo. For a demo that goes round and round:

  RUN "B:/orchestra/orchestra.app", "-demo"

Quit, at the bottom right, leaves it. If a touch presses the wrong place, use
Line up touch, on the Song screen.

The manual
----------
The_Maximite_Orchestra_PicoMite_User_Manual.pdf is in the same folder, to read on
a PC. It has a first song in ten minutes, a way of working that gets the best out
of the program, each of its screens, and how to change its styles and write your
own.

What is in the folder
---------------------
  orchestra.app   the program, for the PicoMite only
  inst_g1         the instruments
  styles          the styles, a text file each
  songs           the songs, a text file each. Yours are saved here
  demo.txt        what the demo does
  licences        the licences of its parts

Songs and styles are the same files as the Colour Maximite 2's, so yours can go
from one machine to the other.

If you install a later version over this one, songs and styles of your own are
kept, but those that came with it are replaced: give a copy that you change a
name of its own.

Licences
--------
The program, its styles and its own songs are copyright 2026 Peter Mather, under
the MIT licence. The instruments are made from MuseScore_General.sf2, by S.
Christian Collins from the work of Frank Wen, Michael Cowgill and others, also
under the MIT licence. The lettering is the DejaVu fonts. The licences folder
has all three. Any song, or WAV, MIDI or MOD file, that you make is yours.

The latest version: https://github.com/UKTailwind/CMM2V1.5/releases/tag/orchestra
Questions and problems: the Back Shed forum, https://www.thebackshed.com/forum
