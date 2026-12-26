# Text to Speech

The folder tts makes the Colour Maximite 2 speak in six natural voices: British and American English, German, French, Spanish and Italian. They are the voices Android phones had until 2013, SVOX PicoTTS. Everything is done on the board, without the internet.

There are two ways to use it:

- **The command PLAY TTS,** with which a BASIC program speaks while it goes on. It is described in the User Manual, under Speech in the chapter Sound Output and under PLAY TTS in the command listing.
- **The program tts.app,** which this chapter is about. It says what you type or a text file, and can write the speech to a WAV file.

It needs firmware 8.00.00RC7 or later for PLAY TTS. It has been run on a Generation 1 and a Generation 3, and not yet on a Generation 2. On a Generation 1 PLAY TTS takes most of the memory: it needs OPTION COMPILE OFF, which is the default, and the SQL command's module does not fit beside it. tts.app runs there with either setting.

## Installing It

Copy the folder tts of the programs zip to the root of the SD card, so that the card has A:/tts. Each voice is two files there, and you can leave out those of the voices you do not want.

With the file A:/tts/tts.mod on the card, PLAY TTS has the natural voices and new parameters. BASIC programs written for the old robot voice stop with an error if they set its speed or pitch. To run one of them, rename tts.mod.

## Saying What You Type

```
RUN "A:/tts/tts.app"
```

Type a line and press Enter, and it is said. Esc stops the speech, and ends the program when nothing is being said. Ctrl-C ends it at any time.

A line that starts with / is a command:

{widths: 14,38}
| Command | What it does |
| /voice de | Changes the voice: gb, us, de, fr, es or it. /voice by itself lists them |
| /speed 120 | Sets the speed in per cent, 20 to 500. 100 is the voice's own |
| /pitch 90 | Sets the pitch in per cent, 50 to 200 |
| /volume 150 | Sets the volume in per cent, 0 to 400. Over 100 the sound may distort |
| /file A:/story.txt | Reads a text file out |
| /help | Lists the commands |
| /quit | Ends the program |

## Saying One Text

Put the text after the program's name. This says it and comes back to MMBasic:

```
RUN "A:/tts/tts.app", "Hello, this is the Maximite."
```

Options go before the text, outside its quotes:

```
RUN "A:/tts/tts.app", -l de -s 120 "Guten Tag."
RUN "A:/tts/tts.app", -f A:/story.txt
RUN "A:/tts/tts.app", -w A:/hello.wav "Hello."
```

{widths: 14,38}
| Option | What it does |
| -l VOICE | The voice: gb (if none is given), us, de, fr, es or it |
| -s SPEED | The speed in per cent, 20 to 500 |
| -p PITCH | The pitch in per cent, 50 to 200 |
| -v VOLUME | The volume in per cent, 0 to 400 |
| -f FILE | Says a text file, in UTF-8 or Windows-1252 |
| -w FILE | Writes the speech to a WAV file (16 kHz, 16 bits, mono) and plays nothing |

PLAY WAV plays such a file at once and needs no memory for the voice, so it suits a program that says the same few things.

## What It Makes of a Text

A full stop, a question mark, an exclamation mark or an empty line ends a sentence. Numbers, times, dates, sums of money and many abbreviations are read out as words. The text must be in the voice's language: the German voice reads English as if it were German.

Tags in the text change how it is said. They work with PLAY TTS too, where the quotes in them are written ':

{widths: 24,28}
| Tag | What it does |
| <break time='500ms'/> | A pause, of up to 4 seconds |
| <spell>PSRAM</spell> | Says the letters one by one |
| <speed level='150'> ... </speed> | Another speed for a part of the text. <pitch> and <volume> are used in the same way |

MMBasic does not keep accented letters in a program or at its prompt. Put a text that has them in a file, or use CHR$ with PLAY TTS.
