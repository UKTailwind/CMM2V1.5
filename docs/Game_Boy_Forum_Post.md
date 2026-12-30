# A Game Boy for the Colour Maximite 2 and the PicoMite

The Colour Maximite 2 and the PicoMite can now be a Nintendo Game Boy or a Game Boy Color. The new emulator, **gameboy.app**, runs the games at their own speed, with sound. It is a port of **pico-gameboy**, the emulator for the Raspberry Pi Pico by **DnCraptor**, also known as **MikeV73**.

The firmware has not changed. Both computers' programs are in **Game_Boy_Emulator.zip**, attached to this post.

## What it runs on

- **Colour Maximite 2:** firmware 8.00.00RC7 or later. It has been run on a Generation 2 and a Generation 3, with test builds of the next version, RC8. It uses nothing that is not in RC7. It should start on a Generation 1, but nobody has tried it on one yet.
- **PicoMite:** firmware 8.00.00RC9 or later, on a board with PSRAM and HDMI, set to OPTION RESOLUTION 640x480. The PicoComputer 3 is the only HDMI board tried.
- **PicoCalc:** firmware 8.00.00RC9 or later, and a processor module with PSRAM. It uses the PicoCalc's own screen and keys.

## What it does

- Plays .gb, .gbc and .sgb files, or a .zip with one of them in it. It needs no boot ROM.
- Gives a Game Boy game the colours that a Game Boy Color gave it, or any of some 90 other sets, or random ones at a key.
- Saves your place as the cartridge's battery did, in a .sav file that other emulators can read. It keeps the clock that some cartridges have.
- Eight saved states for each game, fast forward, and Game Genie codes.
- A USB keyboard or a gamepad, or the PicoCalc's keyboard.
- Several sizes of picture. On a CMM2 the first is 640x576, each of the Game Boy's dots being 4 by 4.

## To install it

1. Unzip **Game_Boy_Emulator.zip**. Copy the **gameboy** folder inside **CMM2** to the root of A: on a CMM2, or the one inside **PicoMite** to the root of B: on a PicoMite or a PicoCalc. The two are not the same, and the wrong one is refused.
2. Copy your games to the same folder.

Then, on a CMM2:

```
CHDIR "A:/gameboy"
RUN "gameboy.app"
```

or on a PicoMite or a PicoCalc:

```
DRIVE "B:" : CHDIR "/gameboy"
RUN "gameboy.app"
```

It lists your games: choose one with the arrows and press Enter.

## The keys

- The arrows or WASD are the direction pad
- Z is A, and X is B
- Enter is START, and Backspace is SELECT
- Esc is the menu, with everything in it
- Tab, held down, is fast forward
- Ctrl+F1 to F8 save a state, and Alt+F1 to F8 load it
- F5 changes the size of the picture
- F6 gives a Game Boy game new random colours
- F12 goes back to MMBasic

On a PicoCalc, F6 is Shift+F1 and F12 is Ctrl+Shift+F2.

README.txt in the zip has the rest. The next edition of each App User Guide has a chapter about it.

## Games to try

No game comes with it. Homebrew Hub has hundreds, for both the Game Boy and the Game Boy Color, written in the years since and free to download. A game's page there has a Download ROM button:

https://hh.gbdev.io

## What to expect

It makes the Game Boy's 59.7 pictures a second, with no gaps in the sound, on all four computers that I have tried. A CMM2 has more than half of its time to spare, and a PicoComputer 3 at 315 MHz has 18% or more. A PicoCalc's screen takes longer to fill than a Game Boy's picture lasts, so it shows every second one, but the game still runs at full speed.

So far it has been worked from the serial console, so USB keyboards and gamepads are the least tested part of it.

## Thanks

The emulator is the work of **DnCraptor (MikeV73)**, and my thanks go to them for it. I have only made it run on our computers. The original is here:

https://github.com/DnCraptor/pico-gameboy

It began as xrip's pico-gameboy, and has Peanut-GB by Mahyar Koshkouei in it, and minigb_apu by Alex Baines and Mahyar Koshkouei. All of them are free, under the MIT licence.

Please tell me which games do not work, how it runs on a Generation 1 or another HDMI board, and whether your keyboard and gamepad do what they should.
