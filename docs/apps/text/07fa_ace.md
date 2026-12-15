# The Jupiter Ace Emulator

This is pico-jupiter-ace, Blair Leduc's emulator of the Jupiter Ace, made to run on the Colour Maximite 2. The Ace was Jupiter Cantab's computer of 1982, from Richard Altwasser and Steven Vickers, two of the ZX Spectrum's designers. Unlike the other home computers of its day it runs Forth, not BASIC. It has a Z80 at 3.25 MHz, a screen of 32 by 24 characters, all of which can be redefined, and a one-bit speaker. The emulator runs it at its own 50 frames a second, with its sound, tapes and snapshots. The Ace's ROM is built in, so it needs nothing else on the card.

It shows the Ace's 256 x 192 screen in the middle of MODE 7, with a line of the emulator's own above and below it. It has about 90% of the processor to spare on every generation.

## Starting It

```
CHDIR "A:/ace"
RUN "ace.app"
```

The Ace starts with a blank screen and its cursor at the bottom. It prints OK only after a line has run: type 2 2 + . and Enter, and it prints 4  OK. VLIST lists every word it knows. *Jupiter Ace FORTH Programming* by Steven Vickers, the manual that came with the Ace, teaches Forth from the first line, and the Jupiter Ace Archive (www.jupiter-ace.co.uk) has it, with the Ace's programs, books and magazines.

The emulator keeps its files in the folder it is in. Started from another folder, as RUN "A:/ace/ace.app", it still uses its own.

## The Keys

The keys type what is printed on them, following OPTION USBKEYBOARD, and the emulator presses the Ace keys that give the same character. The ones that differ:

{widths: 20,32}
| On the Ace | On the Colour Maximite 2 |
| SHIFT | Shift |
| SYMBOL SHIFT | Ctrl, held with a key |
| DELETE | Backspace or Delete |
| The cursor: left, right, up and down | The arrow keys |
| BREAK, which stops a running word | Esc |
| CAPS LOCK | Alt+L |
| GRAPHICS | Alt+G |
| INVERSE VIDEO (on, then off) | Alt+V |
| DELETE LINE | Alt+X |
| The pound sign | The grave accent key, or £ on a UK keyboard |
| The copyright sign | Ctrl+I |

These keys are the emulator's own:

{widths: 16,36}
| Keys | What they do |
| Alt+M | The menu |
| F1, F3, F4, F5 | The menu's Tapes, Snapshots, Setup and Machine pages, then back to the Ace |
| F10 | The About page |
| Alt+H | A list of these keys |
| F6 | A screenshot, to A:/ace/shots |
| Alt+P | Pause: any key carries on |
| Alt+K | Reset the Ace, keeping its memory |
| Ctrl+Alt+End | Back to MMBasic |

Ctrl-C is an Ace key here, SYMBOL SHIFT and C, which types a question mark, so it does not end the program.

## The Menu

In the menu the arrows move, Enter chooses, left and right change a value, and Esc goes back a page, or to the Ace from the first page. A page opened with a function key or Alt+H goes back to the Ace when you leave it. The row at the bottom names the first problem the emulator has found, if there is one.

{widths: 14,38}
| Entry | What it is for |
| Tapes | Putting a tape in the deck, playing it, rewinding it, taking it out, and starting a blank one |
| Snapshots | Loading an .ace file, and saving and loading the whole machine in four slots |
| Setup | The status line and the perf line, the volume, the game layout of the keys, and fast tape |
| Machine | The 3K, 19K or 51K Ace |
| Reset | Resets the Ace, keeping its memory |
| Save settings | Keeps the settings in force for the next time (see Settings below) |
| Exit to MMBasic | Back to MMBasic |
| About | The emulator's version, the processor's clock, the machine and the ROM's SHA-1 |

The line under the Ace's screen, the status line, shows the tape in the deck. The line above it, the perf line, shows the emulator's own figures: how much of the processor the Ace takes, how many times real time it could run, and the sound's underruns. The Setup page turns each on or off; the status line starts on and the perf line off.

## Tapes

Tapes are .tap files in A:/ace/tapes. LOAD NAME loads NAME.tap, or failing that the first tape whose first file is called NAME. SAVE NAME writes NAME.tap, adding to it if it is there. BLOAD, BSAVE and VERIFY work the same way.

To use a tape whose file names do not match the program's, put it in the deck on the Tapes page, which shows each tape's first file. With a tape in the deck, LOAD reads it from where it stands, as a cassette would, unless the card has a file of the name asked for, and SAVE adds to the end of it. Rewind takes it back to the start, and Eject goes back to finding files by name. New tape makes TAPE01.tap (or the next free number) and puts it in the deck, and every SAVE adds to it.

**Fast tape** is on unless you turn it off on the Setup page. With it on, a load or save takes a fraction of a second. With it off, the Ace reads and writes the tape's signal, as a real one does, and the emulator runs the Ace as fast as it can while the tape plays, without sound. A few programs load through a loader of their own, and need fast tape off and Play on the Tapes page.

If LOAD asks for a name that is on no tape, the Ace waits for the tape's signal, as a real one does: Esc, its BREAK, stops it.

## Snapshots and Saved States

The Snapshots page loads .ace files from A:/ace/snaps, the snapshot format of the Ace's other emulators. A file saved on a 35K Ace loads into the 51K. A file for another machine is refused, and the page names the machine it needs: change it on the Machine page first.

The same page saves the whole machine to one of four slots in A:/ace/states, and loads it back. These are the emulator's own files, and load only into the machine that saved them.

## The Machine

The Ace was sold with 1 KB of RAM for programs, and is called the 3K after its total memory. RAM packs made it the 19K and the 51K. The emulator starts as the 19K, which most programs need. The Machine page changes it: left and right choose, and Apply and restart turns the Ace off and on again as the new machine. The program in memory is lost, so save it first. To start as another machine every time, choose Save settings afterwards.

## Game Layouts

Ace games read the keyboard themselves, and many move on keys that are awkward to reach. A game layout changes a few keys, and every other key types as before. The Keys row of the Setup page chooses one. Two are built in:

{widths: 10,8,8,8,8,10}
| Layout | Left | Up | Down | Right | ] |
| CURSOR | 5 | 6 | 7 | 8 | 0 |
| QAOP | O | Q | A | P | SPACE |

CURSOR is for games that move on the keys the Ace's own cursor arrows are on, and QAOP for games that use those letters. Fire is ], away from the arrows.

Further layouts are text files in A:/ace/keymaps, one key a line:

```
# Invaders: move on the arrows, fire on the space bar
name  = INVADERS
left  = Z
right = X
space = M
tapes = invaders, invade2
```

On the left is a key: left, right, up, down, space, enter, backspace, tab, del, esc, or any single character. On the right is an Ace key: A to Z, 0 to 9, SPACE, ENTER, SHIFT or SYMBOL. name is what the menu shows, at most 16 characters. The tapes line names up to four files, without their .tap or .ace: putting one of them in the deck, or loading it on the Snapshots page, chooses the layout. Save the file with a name ending .map.

## Settings

The emulator reads A:/ace/pico-ace.cfg as it starts, if there is one. Each line sets one thing, and anything the file leaves out keeps its default. This file sets everything to its default:

```
ram       = 19k        # 3k, 19k or 51k
volume    = 8          # 0-8
layout    = standard   # or a layout's name, as the Setup page shows it
boot_tape =            # a tape in tapes, in the deck at the start
perf_line = off        # the emulator's own figures along the top
status    = on         # the tape along the bottom
fast_tape = on         # off: the Ace reads and writes the tape's signal
```

Save settings on the menu's first page writes what is in force. It edits the file rather than replacing it, and makes one if there is none. A line that is wrong is skipped, and the menu's bottom row and the About page name the first problem.

## The Serial Console

What is typed on the serial console is typed on the Ace too, a character at a time. A few control characters are the emulator's own:

{widths: 16,36}
| Character | What it does |
| Ctrl-^ (30) | The menu. In the menu, Ctrl-P, Ctrl-N, Ctrl-B and Ctrl-F are the arrows, and Esc goes back |
| Ctrl-_ (31) | Pause |
| Ctrl-\ (28) | Prints the Ace's screen on the console as text |
| Ctrl-] (29) | Back to MMBasic |

While a key of the keyboard is held, what it types reaches the serial console as well, and is left out there.

RUN "ace.app", -log prints the emulator's own log on the serial console: the tapes, the snapshots, the menu and the settings. RUN "ace.app", -stats prints its frames a second and its time to spare every five seconds.

## Its Files

{widths: 16,36}
| In A:/ace | What it holds |
| ace.app | The emulator |
| tapes | Tapes, .tap files |
| snaps | Snapshots, .ace files |
| states | The four saved states, slot1.sav to slot4.sav |
| keymaps | Game layouts, .map files |
| shots | Screenshots, SHOT0001.bmp onwards: 320 x 320, the screen of the PicoCalc, which the emulator was first written for |
| pico-ace.cfg | The settings |

The emulator makes tapes, states and shots when it first writes to them. Make snaps and keymaps yourself, for the files you bring.

## What Has Been Tried

On a Generation 1 and a Generation 3, worked from the serial console: Forth, VLIST, a word defined, saved to a tape, forgotten and loaded back, the menu and its Snapshots page, a state saved, and loaded after leaving the emulator and starting it again, and pause.

Not yet tried on the Colour Maximite 2: a USB keyboard, .ace files, other tapes, fast tape turned off, the game layouts and the screenshot key.

## Leaving

Ctrl+Alt+End, or Exit to MMBasic on the menu.
