# The Way of the Tiger Enhancer

A mod for the ZX Spectrum Next of the 1986 Spectrum game The Way of the Tiger. It has 256-colour pictures, hardware sprites that move on every frame, and a desert floor that scrolls in depth. The rules, the enemies and the pace are those of the original. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The loading screen with the gold frame and the tiger"> <img src="docs/screenshots/desert.png" width="256" height="192" alt="A kick between the columns in the desert"> <img src="docs/screenshots/temple.png" width="256" height="192" alt="A sword fight in the court of the temple, and an owl flies by">

## Get the game

The game is on SPUN, the Next's package manager: [The Way of the Tiger Enhancer](https://spun.nextbestnetwork.com/catalogue/swv35m). On a Next with SPUN:

```
.spun get swv35m
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/swv35m/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/the_way_of_the_tiger](https://www.stalepixels.com/dev/spooge/the_way_of_the_tiger/).

## Start it

Open `WayOfTheTiger.nex` in the NextZXOS Browser. The first run downloads the four sides of the original tapes through the Next's WiFi and saves them beside the NEX. Later runs need no network. You can also put the files there yourself:

| File | Bytes | CRC32 |
|---|---|---|
| `Way Of The Tiger - Tape 1 - Side 1.tzx` | 9903 | `8355E567` |
| `Way Of The Tiger - Tape 1 - Side 2.tzx` | 40976 | `CBF2935B` |
| `Way Of The Tiger - Tape 2 - Side 1.tzx` | 40975 | `E2B47BEF` |
| `Way Of The Tiger - Tape 2 - Side 2.tzx` | 40984 | `28D08C13` |

The program checks them at each start, and never writes over a file that is on the card.

## Play

The menu starts with the joystick chosen. Press 5 for the keyboard or 6 for a Kempston joystick. Then press 1 for the whole game, or 2, 3 or 4 to practise one event. CAPS SHIFT with SPACE leaves an event.

| | Keys |
|---|---|
| up left, up, up right | Q, W, E |
| left, right | A, D |
| down left, down, down right | Z, X, C |
| button | any key from SPACE to B |

Every direction is a move of its own, and another one with the button: walks, jumps, flips, kicks, punches, blocks and turns. They follow the way that the ninja looks, so ahead is always ahead.

1. **Unarmed combat.** Eight enemies in the desert. Some wait behind the scenery, and some come out of the sand.
2. **Pole fighting.** Four enemies on a trunk over the river. Do not fall.
3. **Sword fighting.** Four enemies in the court of the temple.

Each fighter has endurance and inner force. The red dials are the enemy's and the green ones are yours. A blow takes endurance, and each quarter of it takes a light of inner force. Without inner force the fight is over. A dead enemy gives you some back.

## Build

You need git, GNU make, Python 3.9 or later, and Docker with `z88dk/z88dk:latest`.

```
git submodule update --init
make            build/debug/WayOfTheTiger.nex
make release    build/release/WayOfTheTiger.nex
```

The build does not need the original files. The tools and tests read them in `original/`, which git ignores. [AGENTS.md](AGENTS.md) explains how the game works, [docs/map.md](docs/map.md) describes the original, and [test/README.md](test/README.md) has the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
