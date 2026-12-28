# Match Point Enhancer

A mod for the ZX Spectrum Next of the Spectrum tennis game Match Point, from Psion, 1984. The game plays as the original does, with the same rules, speed and controls. The court, the crowd and the players have 256 colours, everything that moves is a hardware sprite, and the players run behind and in front of a real net.

Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/cup.png" width="256" height="192" alt="Game, set and match: the winner and the cup"> <img src="docs/screenshots/rally.png" width="256" height="192" alt="A rally on the grass court"> <img src="docs/screenshots/serve.png" width="256" height="192" alt="A serve">

## Get the game

The game is on SPUN, the Next's package manager: [Match Point Enhancer](https://spun.nextbestnetwork.com/catalogue/5psrf9). On a Next with SPUN:

```
.spun get 5psrf9
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/5psrf9/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/match_point](https://www.stalepixels.com/dev/spooge/match_point/).

You need the original game as `MATCHPOI.TAP`. The program reads its pictures, texts and numbers from that file, and has none of them itself. If it is not in the folder of `MatchPoint.nex`, the program downloads it once, over WiFi. It never writes over a file that is on the card.

## Play

Open `MatchPoint.nex` in the NextZXOS Browser.

The menu has four lists: the round, who plays, how many sets, and the controls. SPACE goes to the next list, 0 to the next line, and ENTER starts. Then type a name for each player, or press ENTER for the names of the game.

| Controls | Player 1 | Player 2 |
|---|---|---|
| Sinclair joystick | 1 left, 2 right, 3 down, 4 up, 5 fire | 6 left, 7 right, 8 down, 9 up, 0 fire |
| Kempston joystick | the joystick | I left, P right, Z down, Q up, SPACE fire |
| Keyboard, one player | I left, P right, Z down, Q up, SPACE fire | |
| Keyboard, two players | S left, D right, Q down, 1 up, CAPS SHIFT fire | J left, K right, O down, 0 up, SPACE fire |

With the keyboard, R in the menu asks for keys of your own.

- **Serve.** Fire throws the ball up. Hold left or right for the corner, and up or down for a fast one.
- **Play.** Fire swings the racket to the side that you face, so turn to the ball first. Where the ball goes depends on where you stand and on the moment of the swing. A swing while you run to the net is fast.
- **H** halts the game until the next key. **T and H** together end the match.

Win in the quarter finals, and you go on to the semi finals and the finals. Each round is faster. EXHIBITION is a match between two computers, and one starts by itself when nobody touches the menu for a while.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/MatchPoint.nex
make release    build/release/MatchPoint.nex
```

`make -j3 release` is faster. The build does not need the original. The tools for the pictures and the tests do: put `MATCHPOI.TAP` in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): where everything is in the original, and its rules.
- [gfx/README.md](gfx/README.md): the pictures and their masks.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
