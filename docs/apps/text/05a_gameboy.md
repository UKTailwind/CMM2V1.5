# The Game Boy Emulator

This is pico-gameboy, DnCraptor's emulator of the Game Boy for the Raspberry Pi Pico, which began as xrip's and has Mahyar Koshkouei's Peanut-GB in it. It plays the games of the Game Boy, of 1989, and of the Game Boy Color, of 1998. A Game Boy game can have the colours that a Game Boy Color or a Super Game Boy gave it, or others.

It saves games as the cartridge's battery did, keeps the clock that some cartridges have, and has eight saved states a game, Game Genie codes and gamepads.

It runs at the Game Boy's own speed, 59.7 pictures a second, and shows every one, on all three generations. A Generation 2 and a Generation 3 have more than half of their time to spare, and a Generation 1 has 43% or more.

## Installing It

Firmware 8.00.00RC7, or later. It has not been tried with earlier firmware.

Copy the gameboy folder of the programs zip to the root of the SD card, so that the program is A:/gameboy/gameboy.app. The PicoMite's copy has the same name, and the Colour Maximite 2 refuses it.

The emulator was first posted on the Back Shed forum by itself, in Game_Boy_Emulator.zip. If you have that one, it is the same program.

No game comes with it, and it needs no boot ROM. Copy your games to A:/gameboy: .gb, .gbc and .sgb files, or .zip files with one of those in each. Homebrew Hub, hh.gbdev.io, has hundreds of newer ones for both machines, free to download: a game's page has a Download ROM button.

## Starting It

```
CHDIR "A:/gameboy"
RUN "gameboy.app"
```

It lists the files: choose a game with the arrows, and Enter starts it. To start one straight away, give its name. A name without a folder is looked for in the current folder and then in the program's:

```
RUN "gameboy.app", mygame.gb
RUN "gameboy.app", mygame.zip -size 5
```

{widths: 13,39}
| Words | What they do |
| -size 1 | The picture's size, from 1 to 5: see The Picture below |
| -nosound | No sound |
| -stats | Prints the speed, the time to spare and the sound's reserve every 5 seconds, on the serial console |

## The Controls

{widths: 18,17,17}
| Gamepad | Keyboard | Game Boy |
| D-pad or left stick | The arrows or WASD | The direction pad |
| A or X (Circle, Triangle) | Z or O | A |
| B or Y (Cross, Square) | X or P | B |
| Start | Enter | START |
| Select | Backspace or the right Shift | SELECT |

These work at any time:

{widths: 24,28}
| Keys | What they do |
| Esc, or Start and Select together, or the pad's home button | The menu |
| Tab, held down | Fast forward |
| Ctrl with F1 to F8 | Save state 1 to 8 |
| Alt with F1 to F8 | Load it |
| Select and the right shoulder button | Save the state whose number is in the menu |
| Select and the left shoulder button | Load it |
| F5 | The picture's next size |
| F10 | Another game |
| F12 | Back to MMBasic |
| Ctrl+Alt+End | Back to MMBasic at once (or Ctrl-] on the serial console) |

Ctrl-C does not end the program.

## The Serial Console

The same keys work there, except Tab, the right Shift, and Ctrl or Alt with a function key. The space bar is A too. Each press is a short one. Ctrl-T saves the screen as gb00.png, gb01.png and so on in the current folder.

## The Menu

Up and down choose a line, left and right change it, and Enter or the Game Boy's A does it. Esc or B goes back to the game.

{widths: 18,34}
| Line | What it does |
| SAVE STATE, LOAD STATE | One of eight, chosen with left and right |
| COLOURS, 16 SHADES | A Game Boy game's colours (see below) |
| LCD GHOSTING | A Game Boy's screen was slow to change, and games used that: something shown in every second picture looked half transparent. ON shows it that way, and OFF makes it flicker |
| PICTURE | Its size |
| VOLUME | How loud it is |
| A AND B | Swaps the two buttons |
| GAME GENIE | Codes such as ABC-DEF or ABC-DEF-GHI, each of them on or off |
| RESET, ANOTHER GAME | Starts the game again, or goes back to the list |
| LEAVE TO MMBASIC | The same as F12 |

## The Picture

The Game Boy's screen has 160 by 144 dots. The size that you choose is remembered:

{widths: 7,11,34}
| -size | Name | What it is on the 800x600 screen |
| 1 | LARGE | 640x576, each dot 4 by 4. The program starts with this one |
| 2 | WIDE | 800x576, the whole width of the screen |
| 4 | MEDIUM | 480x432 |
| 5 | SMALL | 320x288, each dot 2 by 2 |

The third, FULL, is for the PicoMite. If the picture is suddenly small, F5 has been pressed: press it again until it is as you want it.

## A Game Boy Game's Colours

A Game Boy had four greys. The program starts with the colours that a Game Boy Color gives the game, by its name. The menu has the Game Boy Color's twelve sets and many more, and these keys make new ones as you play. A Game Boy Color game has its own colours, so they do nothing there:

{widths: 13,39}
| Keys | What they do |
| F1, F2, F3 | New random colours for the background, the first sprites, or the second sprites |
| F6 | New random colours for all three |
| F7 | Keep these colours for this game |
| F8 | Forget them, and use every game's colours again |
| F9 | The colours that a Game Boy Color gives the game |

## What It Saves

They are ordinary files beside the game, with the game's name and one of these endings, so you can copy them to keep them safe, or to go on with a game on another card:

{widths: 13,39}
| File | What is in it |
| .sav | What the cartridge's battery kept: saved games and high scores, as other emulators have it. It is written two seconds after the game last changed it, and when you leave |
| .s1 to .s8 | The saved states. Only this program can read them |
| .cht | The Game Genie codes |
| .ini | The colours kept with F7 |

gameboy.ini, beside the program, has the menu's settings. The CUSTOM colours are changed there: custom= has twelve, four each for the background, the first sprites and the second sprites, and custom16= has the sixteen of 16 SHADES, each as RRGGBB.

A cartridge's clock goes on while the Colour Maximite 2 is off, by its own clock, so set TIME$ and DATE$ first.

## What Has Been Tried

On a Generation 1, a Generation 2 and a Generation 3, worked from the serial console: two Game Boy games and two Game Boy Color games, the menu, the colours (on the last two), the sizes, saved games and saved states, with no gaps in the sound. Not yet tried here: a USB keyboard and a gamepad.

pico-gameboy's picture frames, its demo, its recording of a game and its palette editor are not in this version.
