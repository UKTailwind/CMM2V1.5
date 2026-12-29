# The Colour Maximite 2 can speak, and the PicoMite is next

With 8.00.00RC7 the Colour Maximite 2 has natural voices. A BASIC program can speak with one line, and there is a program that says whatever you type. It is all done on the board, with no internet connection.

**https://github.com/UKTailwind/CMM2V1.5/releases/tag/v8.00.00RC7**

There are six voices: British and American English, German, French, Spanish and Italian. They are SVOX PicoTTS, the voices that Android phones had until 2013. Until now PLAY TTS has been SAM, the robot voice of 1982. SAM is still there if you want him.

## To install it

Update to 8.00.00RC7, then copy the **tts** folder of CMM2_Programs_8.00.00RC7.zip to the root of the SD card. It is about 7 MB. Each voice is two files, and you can delete those of the voices you do not want.

It runs on the Generation 1, 2 and 3. On a Generation 1 PLAY TTS needs OPTION COMPILE OFF, which is the default.

## In a BASIC program

This is a complete program:

```
PLAY TTS "Good morning."
PLAY TTS VOICE "fr"
PLAY TTS "Bonjour tout le monde."
PLAY TTS VOICE "de", 120
PLAY TTS "Guten Morgen."
DO WHILE MM.INFO(SOUND) = "TTS" : LOOP
```

- **Your program goes on while it speaks.** A text given while another is being said waits its turn. The last line is there because the speech stops when the program ends.
- **It reads what a program has to say.** Numbers, times, dates and sums of money come out as words, so PLAY TTS "The temperature is " + STR$(t) + " degrees." works as you would hope.
- **PLAY TTS FILE "A:/story.txt"** reads out a text file.
- **PLAY TTS VOICE** also sets the speed and the pitch, in per cent. The German above is spoken at 120% of its normal speed.
- **PLAY PAUSE, RESUME, STOP and VOLUME** work as they do for a WAV file.
- **An interrupt** can be called when a text has been said: PLAY TTS "Ready.", Done calls SUB Done.
- **Tags in the text** make a pause, spell a word out or change the speed of a few words:

```
PLAY TTS "Ready.<break time='800ms'/> Go!"
PLAY TTS "The chip is an <spell>STM</spell> 32."
```

## The program: tts.app

Without writing any BASIC, this says each line you type. Esc stops the speech, and ends the program when nothing is being said. /help lists its commands:

```
RUN "A:/tts/tts.app"
```

It can also say one text, read a file out, or write the speech to a WAV file:

```
RUN "A:/tts/tts.app", "Hello, this is the Maximite."
RUN "A:/tts/tts.app", -l fr -f A:/histoire.txt
RUN "A:/tts/tts.app", -w A:/hello.wav "Hello."
```

The WAV file is useful for a program that always says the same few things: PLAY WAV plays it at once, and needs no memory for the voice.

## What to know

- **Memory:** PLAY TTS takes about 3.2 MB of the memory for variables, until PLAY TTS CLOSE, RUN or NEW. On a Generation 1 that is most of it.
- **Speed:** a BASIC program ran at 74 to 79% of its normal speed while it spoke. The first PLAY TTS takes about a second, to read the voice from the card.
- **The language:** a voice reads everything as its own language, so the German voice reads English as if it were German.
- **Accented letters:** MMBasic does not keep them in a program. Put the text in a file, or use CHR$: CHR$(252) is a u with an umlaut.
- **Older programs that use the robot's voice:** if they set its speed, pitch, mouth or throat, they stop with an error when the new voices are on the card. Rename A:/tts/tts.mod and SAM is back. PLAY TTS PHONETIC is always SAM.

## The PicoMite

PicoMite 8.00.00RC9 will have it too, when it is released: the same six voices, the same PLAY TTS commands and the same tts.app. It will need an RP2350 board with PSRAM and OPTION AUDIO, and a version of the firmware that runs loadable programs: PicoMitePC3, PicoMiteHDMIUSB, PicoMiteHDMIUSBWEB, PicoMitePicoCalc or WebMiteRP2350USB. The PicoMite's programs zip will have its own tts folder. Please do not copy the Colour Maximite 2's, as its programs do not run on a PicoMite.

## Tell me how it sounds

It has been tested by measurement so far, and not by ear: the speech has no gaps, and each voice gives the same sound on the board as on a PC. It has not been tried over HDMI or Bluetooth. So please tell me how the voices sound to you, above all if German, French, Spanish or Italian is your own language, and what you use them for.

The User Manual has PLAY TTS in full, and the App User Guide has a chapter on tts.app. Both are with the release.
