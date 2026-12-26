# Text to speech for the Colour Maximite 2: PLAY TTS and tts.app

The Maximite speaks, in five languages and six voices, with SVOX PicoTTS: the voices Android had until 2013. Everything is done on the board, and all it needs is the module and the voices' files on the SD card. It is the PicoMite's `apps/tts`: `speech.c`, `resample.c`, `tts.c`, `tts_mod.c`, the patches and the tests are the same but for names and drives.

There are two ways to use it. `PLAY TTS` is a command of the firmware's, which speaks while the BASIC program goes on; it loads `A:/tts/tts.mod`, and is SAM's old voice, with SAM's parameters, when that file is not there. `tts.app` is a program of its own, for what you type, for WAV files, and for a firmware without the new command.

## PLAY TTS

```basic
PLAY TTS "Hello from the Maximite."          ' returns at once
PLAY TTS "And this follows it.", Done        ' waits its turn; SUB Done is called when it has been said
PLAY TTS text%()                             ' a LONGSTRING
PLAY TTS FILE "A:/story.txt"                 ' a text file, in UTF-8 or Windows-1252
PLAY TTS VOICE "de", 120, 90                 ' for the texts that follow: voice, speed, pitch
PLAY TTS CLOSE                               ' it stops, and its memory is given back
```

The voices are `gb` (at first), `us`, `de`, `fr`, `es` and `it`. The speed (20 to 500) and the pitch (50 to 200) are in per cent, 100 if not given; `""` as the voice keeps the one there is. A text already waiting keeps the voice it was given with.

`PLAY STOP`, `PLAY PAUSE`, `PLAY RESUME` and `PLAY VOLUME` work as for a WAV file, and `MM.INFO(SOUND)` is `TTS` until the last word has been heard (`PAUSED` while it is paused). As with a WAV file, the speech ends with the program: wait for it with `DO WHILE MM.INFO(SOUND) = "TTS" : LOOP`. Only one sound plays at a time. `PLAY STOP` forgets the texts waiting too, and calls no interrupt, as for a WAV file.

Each text's interrupt comes when its own last sample has been played, so with several waiting the first comes while the next is being said. To know when everything has been said, give the interrupt with the last one.

The module needs 3 MB of the heap and its own code, about 3.2 MB, from the first `PLAY TTS` until `PLAY TTS CLOSE`, `RUN` or `NEW`. A Generation 1 has that much in one piece only with `OPTION COMPILE OFF` (its default), and then has about 1.1 MB left. The first one takes about a second, to read the voice from the card.
## tts.app

```
RUN "A:/tts/tts.app", "Hello, this is the Maximite."
RUN "A:/tts/tts.app", -l de -s 120 "Guten Tag."
RUN "A:/tts/tts.app", -f A:/story.txt
RUN "A:/tts/tts.app", -w A:/hello.wav "Hello."
RUN "A:/tts/tts.app"
```

The last one says what you then type, a line at a time: `/help` lists its commands, and Esc stops the speech, or ends the program when there is none. Ctrl-C ends it at any time.

A BASIC program can use it as a statement: it goes on with the next one when the speech is over. `RUN` gives it what follows the comma as it stands, without evaluating it: a text in a variable goes in a file, and so does one longer than a line, or `PLAY TTS` says it.

| Option | |
|---|---|
| `-l VOICE` | `gb` (if not given), `us`, `de`, `fr`, `es` or `it`; `en-GB` and the like will do too |
| `-s SPEED` | 20 to 500, 100 is the voice's own |
| `-p PITCH` | 50 to 200 |
| `-v VOLUME` | 0 to 400. 100 is as loud as the voice goes with hardly a clipped sample |
| `-f FILE` | says a text file, in UTF-8 or Windows-1252 |
| `-w FILE` | writes a WAV file (16 kHz, 16 bits, mono) and plays nothing |
| `-stats` | prints the times |
| `--` | the text follows, for one that starts with `-` |

## In the text

A full stop, a question mark or an exclamation mark ends a sentence, and so does an empty line; a line's end by itself is a space. Numbers, times, dates, sums of money and many abbreviations are read as such.

Tags change how what follows is said, up to the closing tag:

| Tag | |
|---|---|
| `<speed level="150">`, `</speed>` | also `<pitch>` and `<volume>`. This is the engine's own volume, not `-v` |
| `<break time="500ms"/>` | a pause, up to 4 s |
| `<spell>PSRAM</spell>` | letter by letter |
| `<p>`, `</p>`, `<s>`, `</s>` | a paragraph, a sentence |

In a BASIC string, write a tag's quotes as `'`: `<break time='500ms'/>`.

## Accented letters

MMBasic does not keep a letter such as `ü` in a program's text, nor take it at the prompt. These give the same speech:

- a text file, in UTF-8 or Windows-1252
- `CHR$(252)` in a string, by the letter's number in Windows-1252
- with `OPTION ESCAPE`, `\252` or `\&FC` in a string

What is typed into `tts.app` on a terminal can have them.

## Installing

`python apps/tts/make.py` fetches the engine and the voices once (8 MB, checked by SHA-256), builds `out/mod/tts.mod` and `out/tts.app`, and puts them with the voices and the licence in `out/tts/`. Copy `out/tts/tts/` to the card as `A:/tts`. Each voice is two files, and those of the voices you do not want can be left out.

On a Generation 3 (26 December 2026) a voice is read from the card in 0.9 to 1.4 s, and 9 s of speech is made in 1.6 s: about a sixth of the processor's time. `tts.app` is heard 0.1 to 0.3 s after the text is given, with no gaps, and the engine's longest single step was 1.6 ms. Each voice's test sentence gave the same file as on a PC, to the byte. While `PLAY TTS` speaks BASIC runs at 79% of its speed and is held up for 2.2 ms at most. There are no gaps beside file reads and writes, `COPY`, `SORT`, SQL, drawing, `SAVE IMAGE`, `PAUSE` or busy threads. 2.8 KB of the module's 16 KB stack is used. A Generation 1 or 2 has not been tried; on a Generation 1 the 3 MB is most of its memory.

## How it is made

| File | |
|---|---|
| `tts.c` | `tts.app`'s side of the board: options, sound, files, keys |
| `tts_mod.c` | `tts.mod`: the texts waiting, made into sound a little at a time. `Inc/ttsmod.h` has its functions, `Src/TTS.c` the command |
| `speech.c` | the engine's side: voices, text, and going on after a sentence the engine gives up on |
| `resample.c` | the engine's 16 kHz to the output's rate |
| `port/endian.h` | the one header the compiler's library lacks |
| `patches/` | faults of the engine's, and a long step of its work cut into short ones, each explained in its file |
| `test/` | `make.py test`, on Linux or on Windows with WSL, in about a minute; `playtts.bas`, for a board |

The patches matter: as published, the engine crashes on `<spell>`, writes past an array for a very long word, varies its pauses with what the memory held before, and lets `<genfile>` in a text write over any file.

`make.py test` checks the resampler, the module's queue with a simulated board, a sentence in each voice against known sums (which the board gives too), and random texts under the address sanitizer. A few of those, never seen in ordinary prose, stop the engine: it is started again at the next word, and the program says how many passages were left out.

## Licence

PicoTTS and its voices: Copyright (C) 2008-2009 SVOX AG, Apache License 2.0, from [ihuguet/picotts](https://github.com/ihuguet/picotts). Its NOTICE goes with the program. The rest is under the MIT License.
