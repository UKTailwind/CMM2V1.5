**The Maximite Orchestra now makes MOD files, for music in your games**

This was asked for here, and it turned out to fit very well. The Orchestra can now write your song as a MOD file, with the instruments inside it, and MMBasic plays it while your game runs. It works on the Colour Maximite 2 and on the PicoMite version.

Open your song, go to the **Song** screen and touch **MOD file...** There are two choices to make:

- **Full** has 32 channels and the best sound. **Small** has 16 and is about half the size.
- **Over and over** is for games: the intro plays once, then the song goes round without a gap. **As it is** plays it from start to end.

Then one line plays it in your program:

```
PLAY MODFILE "A:/orchestra/export/summer.mod"
```

On the PicoMite it is on B:. PLAY STOP stops it.

A full one of a minute or two is 400 to 800 KB, where a WAV file is 10 MB a minute. Playing it takes 20 to 25% of the processor on a Colour Maximite 2 and about 15% on a Pico Computer 3. The sound is 8-bit with no reverb, so it is a little rougher than the WAV file.

**To get it**, download the new zip for your machine and unzip it over the old one:

- **Colour Maximite 2**, 25 MB: https://github.com/UKTailwind/CMM2V1.5/releases/download/orchestra/CMM2_Maximite_Orchestra.zip
- **PicoMite**, 7.5 MB: https://github.com/UKTailwind/CMM2V1.5/releases/download/orchestra/PicoMite_Maximite_Orchestra.zip

The Colour Maximite 2's programs zip in 8.00.00RC4 has the new version too.

If you have changed one of the songs or styles that came with it, save yours under another name first. The manual in the zip has a new section on MOD files.

You are free to put the MOD files in your own games, sold or free. Please put a copy of the instruments' licence with them, from the licences folder.

I have tried it on a G1, a G3 and a Pico Computer 3. Please tell me how you get on, and I would like to hear the games.
