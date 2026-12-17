# Doom, Heretic and Hexen

All three are the original games. They run at full speed on either generation.

## Doom

```
CHDIR "A:/Doom"
RUN "doom.app"
```

This plays Freedoom Phase 1, a free replacement for Doom's game data. The music is played on the firmware's FM synthesiser.

Always start it from its folder, so that its settings and saved games are kept there.

### Your Own Copy of Doom

If you have Doom's own game data, there are two ways to use it:

- Copy it into A:/Doom as doom.wad or doom1.wad, and remove freedoom1.wad.
- Name it on RUN's line:

```
RUN "doom.app", -iwad x.wad
```

## Heretic

```
CHDIR "A:/heretic"
RUN "heretic.app"
```

The folder holds the whole of Heretic's shareware version 1.2, the first episode, unchanged. HERETIC1.WAD is what the game plays, and the DOS programs beside it are not used here.

If you have the full game, put its heretic.wad in the folder and it is used in place of the shareware.

LICENSE.DOC, in the same folder, says how the shareware may be passed on: free of charge, and compressed if it is sent electronically.

Its settings and saved games are kept in the folder it is started from (in heretic/saves).

## Hexen

```
CHDIR "A:/hexen"
RUN "hexen.app"
```

Hexen: Beyond Heretic is still sold, so its game data is not in the zip: copy your own hexen.wad, from the CD or the GOG or Steam release, into A:/hexen beside hexen.app. For the add-on Deathkings of the Dark Citadel, put hexdd.wad there too and start it with `RUN "hexen.app", -file hexdd.wad`. The 4-level demo version of hexen.wad works as well, and roms.bas, in the root of the programs zip, fetches it.

It takes about 9 seconds to load, then runs at the game's 35 frames a second, a little less while its music plays. A new game starts by choosing the Fighter, the Cleric or the Mage. Its settings and saved games are kept in an idtech1 folder in the folder it is started from: Hexen also saves each hub's levels there as you move between them, so leave room on the card.

It runs on a Generation 1 too: its timed demo, with the sound off, ran at 88 frames a second there and at 110 on a Generation 2. Only the demo's levels have been tried on a Generation 1, not a full hexen.wad.

## The Keys

{widths: 22,15,15,15}
| Action | Doom | Heretic | Hexen |
| Move and turn | The arrows | The arrows | The arrows |
| Fire | Ctrl | Ctrl | Ctrl |
| Open, use | Space | Space | Space |
| Run | Shift | Shift | Shift |
| Strafe | Alt with the arrows, or , and . | Alt with the arrows, or , and . | Alt with the arrows, or , and . |
| Jump | | | / |
| Look up, down, ahead | | PgDn, Del, End | PgDn, Del, End |
| Fly up, down, stop | | PgUp, Ins, Home | PgUp, Ins, Home |
| The menu | Esc | Esc | Esc |
| Choose an artifact | | [ and ] | [ and ] |
| Use an artifact | | Enter | Enter |
| Use one of each artifact | | | Backspace |
| Leave the game | Ctrl-C | Ctrl-C | Ctrl-C |

Saving and loading are in the game's own menu, under Esc.
