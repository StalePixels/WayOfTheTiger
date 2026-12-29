# WayOfTheTiger

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/WayOfTheTiger.nex`. `make release` builds `build/release/WayOfTheTiger.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How the game works

`docs/map.md` describes the original. The rules here come from it, with the same numbers and the same faults. The game never runs the original's code.

| Files | Where | What |
|---|---|---|
| `src/main.c` | main memory | the start-up |
| `src/rules/` | bank 16, and `state.c` in main memory | the rules: `desert.c` is event 1, `duel.c` events 2 and 3, `scenery.c` what moves behind them, `common.c` what all share |
| `src/game/stage.c` | main memory | sprites, the lines that scroll, the time of a pass |
| `src/game/machine.c`, `sound.c` | main memory | keys, the dials, the speaker |
| `src/view/master.c` | bank 17 | the menu, the way from event to event, the loop of an event |
| `src/view/load.c`, `draw.c`, `notes.c` | bank 17 | loads an event and makes its pictures, draws texts and the scene, plays the notes on the AY |

`src/game/game.h` has the page plan. The game fits a Next with 1 MB. An event loads when it is chosen, and nothing reads the card during play.

**The rules** change `game` and never the screen. They give each picture to `put`, from the back to the front. The end of `rules.h` lists what they need from outside, and `test/rules/host.c` has another version of that for a computer. Tables come from the player's file with `ORIG`: the page from 0xA000 on is in MMU3 while the rules run. No table of the original is in the source.

**Time.** The original has no pace of its own: a pass takes as long as its drawing. `stage_show` works out that time from the pictures, in units of 64 T-states of a 48K Spectrum, and takes off one frame of the display for each interrupt. During that time everything slides from its last place to the new one. The rules know only the new place. The rules of the next pass run one frame before the end of this one, when no sound comes between: they and the tiles together take almost a whole frame. So there are two lists of pictures, and `rules_next` can have run when `stage_show` returns.

**Sprites.** A picture is up to 12 tiles of 16x16 pixels with 4 bits for each. Pattern RAM is a cache: the tiles of the pass on the screen stay until the next one shows. `who` in `put` is the same for the same thing in each pass, or it cannot slide. Index 3 of each group of 16 is clear. The enemy with the player's pictures has the last palette offset.

**Layer 2** has the frame and the panel of the loading screen, and the scene inside. In events 1 and 3 the lines from `strip_first` on come from pages with each line twice, copied by DMA from another start: the floor moves faster towards the front, and the mountains of event 3 turn. Indexes 0 to 63 are the common colours, 64 to 223 those of the event.

**Sound.** The noises and tones are on the speaker at 3.5 MHz, with interrupts off, and the game stands still for them, as in the original. The noise reads the ROM, and so do the texts: the ROM must be in MMU0 and MMU1. The notes at the start of an event are on the AY.

## The pictures

The original's pictures are maps of cells, so `gfx/pictures.json` is empty. The loading screen has its mask in `gfx/masks/`. For the others:

1. `tools/art/figures.py` paints all that moves, `scenes.py` the scenes and the loading screen, from the player's files, to `art/`.
2. `tools/pack_game.py` cuts the tiles and writes the masks, the tables and the colours to `data/game.bin`. Its first lines have the layout. It also writes `src/game/sizes.h`.
3. The `Makefile` puts `data/game.bin` after the program in the NEX. `src/view/load.c` reads it, brings the original's pictures to the same plain form as `pack_game.py`, and puts the masks over them.

`pack_game.py` and `load.c` must agree on the plain form. After a change of the loading screen, run `tools/masks.py palette loading art/loading/screen.png` and `tools/masks.py make loading`. `art/` and `original/` are not in git. The painters make every PNG again.

## Rules for a change

- After a change in `src/rules/`, run `test/rules/rules.py`. After a change of pictures, sprites or time, run `test/next/next.py`. `test/README.md` has all tests.
- `game_t` has no pointers, and `test/next/next.py` reads its fields from `rules.h`. Keep one kind and its names on a line.
- An index into an array of a 16K bank can make z80asm warn "integer range". The site with `WORKAROUND(z88dk bank-array-integer-range)` says what to do.
- MMU2 hides the NextZXOS system variables. `load_event` does all its reads before it uses that window.
- `tools/map/items.py` writes `tools/map/map.json`, and `tools/map/check.py` checks it against the files.
