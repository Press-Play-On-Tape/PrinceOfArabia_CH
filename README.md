# Prince of Arabia for CHGame

Escape the Sultan's dungeons, outwit the guards, the traps and your own shadow, and free the princess before the hour runs out.

This is Press Play On Tape's Arduboy FX game *Prince of Arabia*, ported to CHGame. The Arduboy project is kept, untouched, in [original/](original/).

- Code and graphics: Filmote and Press Play On Tape
- Splash screen: Press Play On Tape's, from Regicide for CHGame

## The SD card

On the Arduboy FX the game's levels, pictures, cut scenes and movement tables were on the FX flash chip (about 600 KB). CHGame has 50 KB of flash, so they live on the SD card in one file:

**Copy [sdcard/POA.DAT](sdcard/) to the top level (root) of the card.** The game also finds it in a folder called `SDCARD` at the top level, in case the whole folder was copied.

- The card must be FAT16 or FAT32, which is how cards up to 32 GB come. A 64 GB or larger card is exFAT and must be reformatted as FAT32.
- The file goes with the game that was built with it. After changing the art or the data and rebuilding, copy the new file to the card too: an older or newer file is refused.

If something is wrong, the game shows **SD CARD PROBLEM** and two numbers, and tries again every second:

| First number | Meaning | Second number (from the SD library) |
|---|---|---|
| 1 | No card the game can read | -1: the card didn't answer. -10: not FAT16 / FAT32. -11: exFAT, so reformat as FAT32 |
| 2 | The file isn't there | -12: no `POA.DAT` at the top level or in `SDCARD/`. -13: the file is in more than 8 pieces, so copy it to a freshly formatted card |
| 3 | The file doesn't match the program | 2: it's from another build, so copy the `POA.DAT` made with this build. 1: it isn't this game's file at all |
| 4 | The card stopped answering while reading | |

The `.chgame` cart carries only the program, so players need the file from this folder as well.

## Controls

| Button | Exploring | Fighting | Title |
|---|---|---|---|
| D-pad | LEFT / RIGHT: run and turn. UP: climb, or jump up. DOWN: crouch | LEFT / RIGHT: step. UP: block | LEFT / RIGHT: choose |
| A | Jump; with LEFT / RIGHT, a running jump. Crouching: pick up the sword, drink a potion | Put the sword away | Choose |
| B | Draw the sword when a guard is near. Held: the game menu (resume, save, sound, quit) | Strike | Sound on / off |
| START | Hold for 3 s to go back to the CHGame menu. In a test build, a press skips to the end of the level (see below) | | |

**For testing, START can end the level.** It's off as shipped. On levels 1–12 it does what walking out through the gate does: the next cut scene, then the next level, keeping your health. On level 13 it goes to the ending, without a high score. Rename `_POA_START_SKIPS_LEVEL` to `POA_START_SKIPS_LEVEL` in [src/utils/Constants.h](src/utils/Constants.h) and rebuild to turn it on. The host test always turns it on, to leave each level.

**Two more switches for testing**, in the same place in [src/utils/Constants.h](src/utils/Constants.h), both off as shipped:

- `GIVE_SWORD`: the prince has the sword from the start. Rename `_GIVE_SWORD` to `GIVE_SWORD`.
- `STARTING_LEVEL`: the level a new game starts on, 1–13. Change the `1`. The cut scene after each level is still the one a full game would show there.

Either can also be given to the build instead of edited in: `GAMEFLAGS="-DGIVE_SWORD -DSTARTING_LEVEL=9" sh scripts/build.sh`. The host test takes them the same way in `HOSTFLAGS`. Rebuild without them (and rerun `make_chgame.py`) before sharing the cart.

The buttons are the Arduboy's A and B. CHGame's SELECT isn't used.

## Screen layout

The Arduboy's screen was 128 × 64. A room is 10 tiles of 12 × 31, so 120 × 93: the Arduboy showed two of its three rows of tiles and scrolled between them. CHGame's screen is 128 × 128, so here (nothing is scaled):

- **The game** shows the whole room, still, with the edges of the rooms around it (the bottom of the room above, the top of the room below, a sliver on each side). The HUD is a row along the bottom: the prince's health, the sword and float potion when he has them, the time left (minutes : seconds) and, in a fight, the guard's health. The Arduboy's HUD was a column on the right.
- **The title** shows the logo at the top and the whole palace below it, with the menu along the bottom, all at once. On the Arduboy they overlapped, and the palace slid up to show the menu. The palace is one picture, `art/title/Title_Palace.png`. The menu row below it is one of four, `art/title/Title_Menu_NC.png`, `_NCH`, `_NRC` and `_NRCH`, chosen by what's saved: H adds HIGH when there's a high score, R adds RESUME and NEW when there's a saved game. The Arduboy had four whole palaces, one per menu; they are kept in `art/Backup/title/before_split/`.
- **The story text, the ending text and the credits** scroll up through rows 12–116, leaving 12 rows clear above and below. Their frame lists in `fxdata/cutscenes/` have 40 frames added at the start, so they scroll at the same speed as before.
- **The cut scenes** are the Arduboy's 128 × 64, in the middle of the screen.
- **The splash** uses the whole screen.

The layouts are in [src/platform/CHPlatform.h](src/platform/CHPlatform.h).

## Art

Every picture is a PNG in [art/](art/), at the size it's drawn, with the same names and folders as the Arduboy's [original/images/](original/images/). The prince, guards, tiles and others are at the top level. `art/tiles/`, `art/items/`, `art/falling/`, `art/title/`, `art/hud/` and `art/invaders/` hold the rest. `art/splash/` holds the splash, and `art/hud/HUD_Health_3x5_1.png` and `HUD_Float.png` are upright versions of the Arduboy's sideways HUD marks for the new bottom HUD.

After editing any of them, rebuild the data file, then the game:

```
python3 scripts/make_data.py
sh scripts/build.sh
```

`make_data.py` reads [fxdata/fxdata.txt](fxdata/fxdata.txt) the way the Arduboy's `fxdata-build.py` does (levels, movements, cut scenes, tunes), with each picture taken from `art/`. It writes:

- `sdcard/POA.DAT`, and `fxdata/fxdata.h` (where everything is in it);
- `src/platform/Palette.h`, `Tunes.h` (the tunes, played from flash) and `Tables.h` (the stance tables the game reads every frame, kept in flash too);
- `art/sheet.png`, every picture at 2×, so you can check the result.

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** the game has 16 colours (`PAL` in [scripts/palette.py](scripts/palette.py)), and any other colour becomes the nearest of those. To pick colours in an editor, use [art/palette/PrinceOfArabia.clr](art/palette/) (the Mac colour picker: Colour Palettes tab, menu > Open..., or copy it to `~/Library/Colors`), `.ase` (Photoshop, Aseprite, Affinity, Pixelmator) or `.gpl` (GIMP, Aseprite). `PrinceOfArabia_Splash.*` hold the splash's colours. If you change `PAL`, run `python3 scripts/make_swatches.py` to remake them.
- **Drawing modes:** the game draws some pictures inverted or as a white or black silhouette, as the Arduboy did. In colour, inverted means black becomes cream and everything else black, and a silhouette keeps the picture's own colours or turns them black.
- **The invert flash** (drinking a potion, a sword hit) shows the frame with every colour inverted.

`scripts/convert_arduboy_art.py` made the first coloured PNGs from the Arduboy's black and white ones. Each kind of picture got its own colours, for example stone for the walls, flame colours for the torches, sand for the guards and purple for Jaffar. It never overwrites a PNG already in art/ unless you name it or pass `--force`, so your edits are safe.

## Sound

CHGame has one buzzer and plays one note at a time, as the Arduboy did. The Arduboy's tunes, in frequency and length pairs, become CHGame melodies when the data is built. They're played from flash.

## Changes from the Arduboy version

- **Colour, and the whole room on screen** (see Screen layout). The room no longer scrolls up and down inside itself.
- **The pictures are read from the SD card as they're needed**, through a cache in RAM (`POA_ARENA_SIZE` and `POA_DATA_BLOCKS` in [src/platform/FXData.cpp](src/platform/FXData.cpp)). Playing, most frames read nothing from the card or a block or two. Entering a new room reads its new tiles, up to about ten blocks. The title and cut scenes stream their pictures from the card, about four blocks a frame.
- **The saved game and the sound setting** are kept in the CH32X035's own flash, in the last 1 KB of the game's space (where the Arduboy FX used its save page and EEPROM). Installing a new build may clear them.
- **10% faster.** The game runs at 50 frames a second (45 on the Arduboy) and the Invaders mini-game at 66 (60), set by `Constants::FrameRate` in [src/utils/Constants.h](src/utils/Constants.h) and `CH::FrameRate`. The level clock still counts real seconds.
- **The splash** is Press Play On Tape's, from Regicide for CHGame.
- **No RGB LED.** CHGame doesn't have one.
- **Fixes:** a stray character after `saveSoundState();` in the menu's "sound off" (`PrinceOfArabia_Game.ino`) is removed. The once-a-second clock no longer skips a second when the 16-bit frame count wraps around. The game's own `DEBUG` switches are renamed `POA_DEBUG` (the CH32 core defines `DEBUG`).

## Building

Open `PrinceOfArabia_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
```

This uses the board package's own compiler and settings. It writes `build/rev0/PrinceOfArabia_CH.bin` and `build/rev1/PrinceOfArabia_CH.bin`. The game uses about 46.7 KB of flash and 18.3 KB of RAM (the stack is the rest). The program must end before the saved game's flash, at 49,920 bytes, and `build.sh` stops with an error if it doesn't.

[PrinceOfArabia_Prototypes.h](PrinceOfArabia_Prototypes.h) declares the functions of the sketch's tabs. The Arduino IDE would declare them itself, but `build.sh` joins the tabs without doing that. Add a line there for any new function in a tab.

To pack both into `build/PrinceOfArabia_CH.chgame` for the SD card menu:

```
python3 scripts/make_chgame.py
```

The menu picture is [docs/cart.png](docs/cart.png), the title page without its menu row, made by `python3 scripts/make_cart.py` after a host test run. The Arduboy original has no licence file, so the package has none either.

## Testing on a computer

```
sh scripts/host_test/run.sh [frames]
```

This plays the game on a Mac with stand-ins for the CHGame libraries, reading `sdcard/POA.DAT` as the card. It stops on any undefined behaviour, bad colour, drawing or card reading while a frame is being sent to the screen, or card error. It:

- checks that a missing card file is reported, and that one in `SDCARD/` is found;
- runs an autopilot through the splash, the title, the credits and intro, every level (wandering about at random, opening the game menu, then pressing START to end it), every cut scene, the Invaders game and the ending, and back to the title;
- saves and loads a game, and checks it comes back the same;
- saves a frame of each screen to `scripts/host_test/shots/`, and reports how many card blocks the game reads a frame.

`START_AT=10` presses START that many frames into each level (1500 if not given). `TRACE=a-b` prints the prince's position, pose and room for every frame from a to b.

To look at an animation frame by frame, `SHOT_RANGE=2020-2060 sh scripts/host_test/run.sh` saves every frame in that range, and `SHOT_MODE=13 SHOT_EVERY=2` every second frame of one title-screen mode (the numbers in `TitleScreenMode`, [src/utils/Enums.h](src/utils/Enums.h)).
