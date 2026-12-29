#!/usr/bin/env python3
"""Writes data/game.bin: what the program needs beside the original, for each event, and
src/game/sizes.h with the number of tiles.

The order for an event:
    scene     32768  256x128, one byte for each pixel, XOR 0xFF where the original has ink
    tiles     TILES_n * 128  16x16 pixels, 4 bits each, XOR 0xF where the original has ink
    pictures  8192   32 bytes for each picture, then the tables of the sets, at 8064
    colours   832    160 of Layer 2 from index 64, and 256 of the sprites: RRRGGGBB, 0000000B
Then the 64 common colours, 128 bytes.

A picture: the first tile (2 bytes), tiles, palette offset, cells with ink (the pace of a pass
needs them), 3 bytes free, then x and y of each tile. A table of the sets has the number of
the first picture for each set of rules.h, and the number that this first one has in the
original, 12 pairs. Then 12 bytes: how many pictures each set has."""
import json
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path[:0] = [os.path.join(HERE, 'art'), os.path.join(HERE, 'map')]
import orig
import scenes
import shapes
from common import COMMON, SCENE, SCENE_COLOURS

SETS = {'player': 0, 'type2': 1, 'type3': 2, 'type4': 3, 'type5': 4, 'type6': 5, 'type7': 6, 'type8': 7, 'type9': 8,
        'thing': 9, 'live': 10, 'splash': 10, 'bird': 10, 'front': 11}
CLEAR = 3


def nine_bits(c):
    r, g, b = c
    return bytes([r << 5 | g << 2 | b >> 1, b & 1])


def cut(picture):
    """The fewest tiles of 16x16 that have all of a picture: [(x, y)]."""
    solid = picture != CLEAR
    if not solid.any():
        return []
    best = None
    y0, x0 = np.nonzero(solid.any(1))[0][0], np.nonzero(solid.any(0))[0][0]
    big = np.pad(solid, ((0, 32), (0, 32)))
    for top in range(max(0, y0 - 15), y0 + 1):
        for left in range(max(0, x0 - 15), x0 + 1):
            tiles = [(x, y) for y in range(top, solid.shape[0], 16) for x in range(left, solid.shape[1], 16) if big[y:y + 16, x:x + 16].any()]
            if best is None or len(tiles) < len(best):
                best = tiles
    return best


def pack(event):
    orig.use(event)
    with open(os.path.join(ROOT, 'art', 'figures-%d.json' % event)) as f:
        notes = json.load(f)
    sheet = np.array(Image.open(os.path.join(ROOT, 'art', 'figures-%d.png' % event)))
    w, h = notes['width'], notes['height']
    tiles, table, numbers, first_of = [], bytearray(), {}, {}
    for i, (name, n, colours) in enumerate(notes['pictures']):
        y, x = i // 16 * h, i % 16 * w
        art = np.pad(sheet[y:y + h, x:x + w] & 15, ((0, 32), (0, 32)), constant_values=CLEAR)
        ink = np.pad(np.array(shapes.rows_of(event, name, n), np.uint8), ((0, 32), (0, 32)))
        places = cut(art[:h, :w])
        first = len(tiles)
        for tx, ty in places:
            t = art[ty:ty + 16, tx:tx + 16] ^ ink[ty:ty + 16, tx:tx + 16] * 15
            tiles.append((t[:, ::2] << 4 | t[:, 1::2]).astype(np.uint8).tobytes())
        s = SETS[name]
        # a set can have a hole in its numbers: the pictures in it are empty
        if s not in first_of:
            first_of[s] = (len(table) // 32, n)
        while len(table) // 32 < first_of[s][0] + n - first_of[s][1]:
            table += bytes(32)
        assert len(places) <= 12, (name, n, len(places))
        table += bytes([first & 255, first >> 8, len(places), colours, len(shapes.cells(event, name, n)), 0, 0, 0])
        table += bytes(v for p in places for v in p) + bytes(24 - 2 * len(places))
        numbers[name, n] = len(table) // 32 - 1
    assert len(table) <= 8064, len(table)
    table += bytes(8064 - len(table))
    for s in range(12):
        table += bytes(first_of.get(s, (0, 0)))
    table += bytes(max([n + 1 - first_of[s][1] for name, n in numbers if SETS[name] == s] or [0]) for s in range(12))
    table += bytes(8192 - len(table))
    scene_png = Image.open(os.path.join(ROOT, 'art', 'scene-%d.png' % event))
    scene = np.array(scene_png)
    masked = scene ^ scenes.plain(event) * np.uint8(255)
    levels = (np.array(scene_png.getpalette()).reshape(-1, 3).astype(int) * 7 + 127) // 255
    colours = b''.join(nine_bits([int(v) for v in levels[SCENE + n]]) for n in range(SCENE_COLOURS))
    sprites = [tuple(c) for l in notes['colours'] for c in l]
    assert len(sprites) <= 256
    colours += b''.join(nine_bits(c) for c in sprites + [(0, 0, 0)] * (256 - len(sprites)))
    print('event %d: %d pictures, %d tiles, looks %s' % (event, len(numbers), len(tiles), ' '.join(notes['looks'])))
    return masked.tobytes() + b''.join(tiles) + bytes(table) + colours, len(tiles)


def main():
    out, sizes = b'', []
    for event in (1, 2, 3):
        data, tiles = pack(event)
        out += data
        sizes.append(tiles)
    out += b''.join(nine_bits(c) for c in COMMON)
    with open(os.path.join(ROOT, 'data', 'game.bin'), 'wb') as f:
        f.write(out)
    with open(os.path.join(ROOT, 'src', 'game', 'sizes.h'), 'w') as f:
        f.write('/* Written by tools/pack_game.py: the tiles of each event in data/game.bin. */\n')
        f.writelines('#define TILES_%d %d\n' % (n + 1, t) for n, t in enumerate(sizes))
    print('%d bytes' % len(out))


if __name__ == '__main__':
    main()
