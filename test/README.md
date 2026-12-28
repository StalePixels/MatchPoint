# Tests

`MATCHPOI.TAP` must be in `original/`. `rules/` needs Python with SkoolKit, and a C compiler. A test stops and names a variable that is missing.

| Variable | |
|---|---|
| `MP_HARNESS` | the folder of pinesy-harness, for the tests on the Next |
| `MP_BUILD` | `release` or `debug`: the NEX for them. `release` is the default |
| `MP_PICTURES` | how many pictures of a match `next.py` compares |

- `rules/rules.py [NAME ...]` plays the matches of `rules/matches.py` in the original, in a simulator, and in `src/rules` on this computer, with the same keys and random numbers. Both must have the same state at each picture. It also shows how many frames each needs. Run it first: the others need its files.
- `next/next.py [NAME ...]` plays the same matches with the NEX, started from an SD card, and compares them with the rules on this computer.
  With `-60`, the display has 60 frames a second.
- `next/look.sh` runs the NEX with keys and a Lua probe, for a look at one thing. `next/scene.lua` is a probe that ends a match at once, for the scenes after it.
- `boot/boot.py` compares the loading screen on the Next with `art/`, which the painters make. `boot/boot.py download` starts without the tape, and compares the download with `original/`. That needs the internet.
- `leaks.py NEX` searches a NEX and the files for git for anything of the original.
