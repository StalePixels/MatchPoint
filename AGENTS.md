# MatchPoint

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
- `make` builds `build/debug/MatchPoint.nex`. `make release` builds `build/release/MatchPoint.nex`,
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
| `src/main.c` | main memory | the start-up, then menu, match and what comes after, for ever |
| `src/rules/` | bank 16, and `state.c` in main memory | the rules of a match |
| `src/game/run.c` | bank 16 | starts a match with the choices of the menu |
| `src/game/machine.c` | main memory | time, sprites, the crowd, keys, the click, and the calls to bank `view` |
| `src/view/load.c` | bank 17 | the load: all pictures and tables, the tiles, the net |
| `src/view/text.c`, `board.c` | bank 17 | letters, the court, the scoreboard, the line of text |
| `src/view/menu.c` | bank 17 | the menus, new keys, names |
| `src/view/after.c` | bank 17 | the last scene, the cup, the next round |

`src/game/game.h` has the page plan. The game fits a Next with 1 MB. Nothing reads the card after the load.

**The rules** change `g` and never the screen. The end of `rules.h` lists what they need from outside. `test/rules/host.c` has another version of that, for a computer. Their numbers come from the tables of the player's file, which `load.c` copies to `orig_ends`, `orig_tables`, `orig_bodies` and `orig_places`. An address in a comment or a `#define` is one of the original.

**Time.** A pass of the rules is one fiftieth of a second. They call `next_frame` for each. With a display of 60 Hz, the interrupt leaves out one frame in six. The rules move a player in every second pass, and `show` lets him slide there in two halves. `click` stands still for a frame, as the original does.

**Sprites.** The pictures become tiles of 16x16 pixels with 4 bits for each, once, at the load. All tiles of a match are in pattern RAM from the start. The end of a match sends one of two more sets. `table_make` writes the sprites with the nearest first: the near player, the net, the far player. The net is cut from the finished court, by its colours. Palette offsets: 0 and 1 the sides, 2 the ball boys, 3 the net, 4 the ball. A pixel with low bits 3 is transparent, so no colour of a sprite may have an index that ends in 3.

**Layer 2** has the court, 256x192 at bank 9, or the menu, or the picture for a match won. A letter first brings back what is behind it. `behind` says which picture that is.

**Memory.** `see_a` and `see_b` show a page at 0x4000 and at 0x6000. The first hides the variables of NextZXOS, so call `see_none` before the card is read.

**Sound.** One click on the DACs, as long as the original's.

## The pictures

1. `tools/art/court.py`, `people.py` and `screens.py` paint the PNGs in `art/`, from the player's file. `common.py` has their colours.
2. `tools/masks.py palette SET FILE` and `tools/masks.py make` write the palettes and the masks. The sets are `court`, `people` and `loading`.
3. The original has the picture for a match won in a form that `gfx/pictures.json` cannot describe. `tools/pack_end.py` writes its mask to `data/end.bin`, the `Makefile` puts that after the program in the NEX, and `load.c` puts it over the original's bytes.

`tools/map/items.py` writes `tools/map/map.json` and `gfx/pictures.json`. `shape_t` and `SHAPE()` need the order of the pictures in it.

`art/` and `original/` are not in git. The painters make every PNG again.

## Rules for a change

- After a change in `src/rules/`, run `test/rules/rules.py`, then `test/next/next.py`. `test/README.md` has all tests.
- After a change of the map, run `tools/map/items.py` and `tools/map/check.py`.
