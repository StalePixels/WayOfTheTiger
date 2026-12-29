# Tests

The four original files must be in `original/`, and `art/` must have the pictures, from `tools/art/`. A test stops and names a variable that is missing.

| Variable | |
|---|---|
| `WOTT_ROM` | the 16K ROM of the 48K Spectrum, as a file |
| `WOTT_HARNESS` | the folder of pinesy-harness |
| `WOTT_BUILD` | `release` or `debug`: the NEX for the tests on the Next. `release` is the default |

- `rules/rules.py [NAME ...]` compiles `src/rules` and `rules/original.c` for this computer. `original.c` is a small 48K Spectrum that runs the original's code. Each plan has keys and changes of memory, and both must have the same state and the same pictures in every pass. Run it first: the others need its files.
- `rules/time.py` fits the time of a pass of the original to what it draws. It needs numpy.
- `rules/tiles.py` counts the sprites and tiles of the busiest passes in the logs of `rules.py`.
- `next/next.py [NAME ...]` runs the NEX with the same plans in an emulator, compares the state and the pictures, and shows the time of a pass.
- `next/work.py [-60] [NAME ...]` measures in how many frames the picture changes, and the pace beside the original's.
- `next/whole.py [win lose leave demo]` goes through the menu and all events to the last text.
- `sound/sounds.py` compares the changes of the speaker and the notes with the original's.
- `boot/boot.py` starts the NEX beside the originals and compares Layer 2 with the loading screen. `boot/boot.py missing` starts it without them and without a WiFi module. `boot/boot.py download` starts it at real speed, and it must download them. That needs the internet.
- `clean.py [NEX ...]` looks for bytes of the original in the files that git would take, and in the NEX.

No test uses the sound card.
