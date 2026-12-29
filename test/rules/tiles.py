#!/usr/bin/env python3
"""How many sprites and different tiles the pictures of a pass need, in all logs of rules.py.
The hardware has 128 sprites, 128 tiles, and some 100 sprites on a line."""
import glob
import os
import re
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
with open(os.path.join(ROOT, 'src', 'game', 'sizes.h')) as f:
    TILES = [int(n) for n in re.findall(r'TILES_\d (\d+)', f.read())]
with open(os.path.join(ROOT, 'data', 'game.bin'), 'rb') as f:
    DATA = f.read()

for event in (1, 2, 3):
    at = sum(32768 + t * 128 + 8192 + 832 for t in TILES[:event - 1]) + 32768 + TILES[event - 1] * 128
    pics, sets = DATA[at:at + 8064], DATA[at + 8064:at + 8088]
    wide = 40 if event == 1 else 48
    most, unique, line = (0,), (0,), (0,)
    for name in glob.glob(os.path.join(ROOT, 'build', 'test', '*%d*-ours.log' % event)):
        if not re.search(r'(demo|idle|mash|long)%d' % event, name):
            continue
        now, before, n = [], set(), 0
        for l in open(name):
            w = l.split()
            if w[0] == 'D':
                s, f, x, y = int(w[1]), int(w[2], 16), int(w[3]), int(w[4])
                p = 32 * (sets[2 * s] + (f & 127) - sets[2 * s + 1])
                first, count = struct.unpack_from('<HB', pics, p)
                for i in range(count):
                    tx, ty = pics[p + 8 + 2 * i], pics[p + 9 + 2 * i]
                    tx = x + (wide - 16 - tx if f & 128 else tx)
                    if -8 < tx < 248 and y + ty < 128:
                        now.append((first + i, y + ty))
            elif w[0] == 'P':
                n = int(w[1])
                tiles = {t for t, _ in now}
                rows = max(sum(1 for _, y in now if y <= r < y + 16) for r in range(8, 128, 4)) if now else 0
                most, unique, line = max(most, (len(now), name, n)), max(unique, (len(tiles | before), name, n)), max(line, (rows, name, n))
                now, before = [], tiles
    print('event %d: %d sprites, %d different tiles in two passes, %d sprites on a line' % (event, most[0], unique[0], line[0]),
          [(os.path.basename(m[1]), m[2]) for m in (most, unique, line)])
