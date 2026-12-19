# Murph's Gemsplosion: Controlled Detonation

A falling-gem puzzle game for the Sega Genesis / Mega Drive, written in C with
SGDK.

![Gameplay](docs/images/gameplay.gif)

## When it was made

- January to August 2026.
- Written by Cypress, with art and audio help from Birb64 (see Credits).

## What it does

- Falling-pair puzzle game in the Puyo Puyo style on a 6x12 playfield.
- Pairs of gems drop from the top. Connect 4 or more of one color to pop
  them. Gems above fall into the gap, and if that makes a new group it pops
  too, as a chain.
- 1 player: play until the stack reaches the top.
- 2 players: side-by-side grids on one screen. The last player still alive
  wins.
- Startup splash, an animated title intro, and a menu.
- Murph stands between the grids, blinks while idle and gets dizzy when gems
  pop.
- Pop animation, sparkles on resting gems, a small screen shake on each pop,
  XGM music and PCM sound effects.

## How to play

- Controls:
  - D-pad left/right: move the pair
  - D-pad down: soft drop
  - A: rotate clockwise
  - B: rotate counter-clockwise
  - Menus: up/down to pick, A or Start to confirm, B to go back to the title
  - Game over: Start on pad 1 goes back to the menu
- Rules:
  - A pair turns around its main gem (the bottom one when it appears).
    Rotating into a wall, the floor or another gem pushes the pair one cell
    away (wall/floor kick).
  - 4 or more gems of one color touching up, down, left or right pop.
  - Pairs come in at the top of the middle-right column. If that cell is
    already filled, the game is over.
  - The game speed stays the same the whole time (one row every 30 frames).
  - In 2P there are no garbage attacks. It's a survival race.
- Scoring:
  - 10 points per popped gem, times the chain step.
  - Pop 4 gems, and the fall that follows pops 5 more: 4 x 10 x 1 + 5 x 10 x 2
    = 140 points.

## How to build

- Requires SGDK 2.00. Built with the
  [MarsDev](https://github.com/andwn/marsdev) toolchain (m68k-elf GCC 15.1,
  rescomp 3.83). Java is needed for rescomp.
- Point `GDK` at the directory containing `makefile.gen`. The default is
  `/opt/toolchains/mars/m68k-elf`.
- From the repository root:

  ```sh
  make            # or: make GDK=/path/to/m68k-elf
  ```

- Output is `out/rom.bin` (256 KB). `out/` is not tracked.
- The processed graphics in `res/` are committed, so a normal build only needs
  SGDK. To rebuild them from the originals in `assets/`, install ImageMagick 7
  and Python 3 with Pillow, then run `./tools/build-assets.sh`.

## Running it

- A prebuilt ROM is attached to the GitHub Releases page, or build your own
  as above.
- Emulator: load `out/rom.bin` in BlastEm, Genesis Plus GX, PicoDrive or any
  other Genesis emulator. `./run.sh` builds the ROM and opens it in BlastEm.
- Real hardware: copy `rom.bin` to a flash cart such as a Mega EverDrive and
  run it. The game doesn't use save RAM or a mapper.
- Timing is counted in frames and tuned for 60 Hz. On 50 Hz PAL consoles
  everything runs about 17% slower.

## Art

- Title screen and intro:

  ![Title screen](docs/images/title-screen.png)

- Gameplay, 1 player and 2 players:

  ![1 player](docs/images/gameplay-1p.png)
  ![2 players](docs/images/gameplay-2p.png)

- Menu and splash screen:

  ![Menu](docs/images/menu.png)
  ![Splash screen](docs/images/splash.png)

- Murph's animation frames (idle, blink, dizzy) and the gem/pop sprites, at 3x
  and 4x:

  ![Murph animation frames](docs/images/murph-frames.png)
  ![Gems and pop animation](docs/images/gems-and-pop.png)

- The screenshots and GIF come from the current ROM, run headless in the
  Genesis Plus GX libretro core with a scripted player.

## Project layout

- `src/`: game logic (`game.c`), input, and the scene system (splash, title,
  menu, game).
- `assets/`: original art, music and sound effects.
- `res/`: SGDK-ready images and the `resources.res` manifest.
- `tools/`: asset build scripts.

## Credits

- Programming: Cypress
- Graphics: Cypress and Birb64
- Audio: Birb64
- Built with [SGDK](https://github.com/Stephane-D/SGDK). SGDK is a build-time
  dependency and is not included here.

## License

- Source code: [MIT License](LICENSE-CODE).
- Game content (art, audio, characters, logos, everything in `assets/`,
  `docs/images/` and the generated resources in `res/`) is not covered by the
  MIT License and remains the property of its copyright holders. Murph is
  proprietary to Cypress. See [LICENSE](LICENSE) for the full terms.
