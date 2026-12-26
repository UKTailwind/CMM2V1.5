# Plumb

A puzzle game in 3-D for the Colour Maximite 2, Generation 2 or 3, drawn by Quake's renderer. There is nobody to shoot.

**Every wall is a floor.** Go right up to a brass panel, face it, and press Space: the whole room turns until that wall is under
your feet, and everything loose in it falls. There are eighteen rooms, and each has a way out.

- **Stones** fall the way you do.
- **Pale crates** fall up.
- **A pad** with a block on it opens the gates of its colour. Two pads of one colour must both be held.
- **An iron frame** lets you through, and stops blocks.
- **The sky** is where a wall is missing. What falls into it is gone; U brings it back.
- **The way out** lets you through only when it stands upright.

The plumb bob in your hand always hangs towards the floor.

## Playing it

Copy `plumb.app` and `pak0.pak` to a folder on the SD card, then:

```
CHDIR "A:/plumb"
RUN "plumb.app"
```

| | Keys and mouse | USB gamepad |
|---|---|---|
| Walk | arrows up and down, W A S D, `,` and `.` | left stick, d-pad |
| Turn and look | mouse, arrows left and right, Page Up and Down | right stick, d-pad |
| Turn the room | Space, Enter, left button | A |
| Take back a turn | U, Backspace, right button | B |
| Start the room again | R | Select |
| Menu | Esc | Start |

Ctrl-C leaves it. How far you have got, your fewest turns in each room and the settings are kept in `plumb.sav`, in the same
folder. In the list of rooms, a red figure means that no way out takes fewer turns.

`-stats` prints the frames a second in each room at the end. `-mem N` gives the engine N MB of MMBasic's heap (5 if not said).
Options are typed without quotes, so that each is a word of its own: `RUN "plumb.app", -stats -mem 6`.

## State

On a G3 at 480 MHz (8.00.00RC6, 25 December 2026) the bot played all eighteen rooms and printed the same lines as on the PC. A
picture takes about 9 ms to draw, 19 at most in the three slowest rooms; shown in step with MODE 7's 75 Hz, those three run at 72 to
74 frames a second. Going from room to room takes about a third of a second at most.

Still to be tried: a G2, and on any board the keyboard, mouse and gamepad, the saving, and the sound by ear.

`RUN "plumb.app", -auto` has the bot play every room, which takes about seven minutes, and should print the same eighteen lines as
`make.py test` does on the PC. `-auto 16 18` plays only those rooms.

## Building it

Needs Python with numpy, and Visual C++ (for the tools and the PC version). `apps/quake/make.py` fetches the engine's sources, and
is run if they are not there.

```
python apps/plumb/make.py data     out/pak0.pak: the rooms compiled and lit, the pictures and sounds made
python apps/plumb/make.py pc       out/pc/plumb.exe, to try it in a window (run it from out)
python apps/plumb/make.py test     every room, by the bot and at random
python apps/plumb/make.py cmm2     out/plumb.app
```

The test has a bot walk every room by a shortest way out, moving as a player does, at 25, 60 and 75 frames a second. Then it
presses keys at random for 25 minutes of play in each room, at two frame rates, and fails if you are ever somewhere the rules say
you cannot be.

## How it is made

- `src/rules.c` is the puzzle, on whole cells: what falls where, which cells can be walked to, and the fewest turns to the way
  out. The game, the level finder, the map compiler and the bot all use this one copy.
- `src/game.c` is the game; `src/engine.c` is what stands in for the rest of Quake; `src/main_cmm2.c` and `src/main_pc.c` are the
  two machines.
- The room itself never turns. The view, and which way is down, do, so a room needs only one map and one set of baked light.
- `levels/*.txt` are the rooms as text. `tools/mapc.cpp` makes each into a Quake map with its light, and works out the fewest
  turns. It refuses a room with no way out, or one that is shorter if you slip round a corner.
- `tools/find.py` and `tools/gen.cpp` look for new rooms: they change a room at random and keep what makes it a better puzzle.
  Room 1 was made by hand, and the other seventeen were found this way, then picked, named and put in order.
- `tools/art.py` and `tools/sounds.py` draw every texture and make every sound.

## Licence

GPL-2.0 (`LICENSE`), because the renderer, map loader and sound mixer are id Software's Quake, by way of
[quakegeneric](https://github.com/erysdren/quakegeneric). `make.py` copies those files and lists each change it makes to them.
The capitals and figures of the font are from Sprocket Parade and Lanternfall (MIT). Nothing in the rooms, pictures or sounds
comes from Quake or any other game.
