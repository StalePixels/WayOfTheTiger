#!/usr/bin/env python3
"""Fits the time of a pass of the original to what it draws. It needs numpy, and the build of
rules.py. The numbers are in src/game/pace.c."""
import os
import re
import subprocess
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..', '..', 'tools', 'map')]
import orig
import rules
import shapes

NAMES = {1: ['player'] + ['type%d' % n for n in range(2, 10)] + ['thing', 'live'], 2: ['player', 'type2', 'type3'] + [''] * 6 + ['thing', 'splash'],
         3: ['player', 'type2', 'type3'] + [''] * 6 + ['thing', 'bird', 'front']}


def cost(event, words):
    """Cells drawn in place, cells drawn shifted, their shifts, empty cells, pictures."""
    s, f, x, y = int(words[1]), int(words[2], 16), int(words[3]), int(words[4])
    name = NAMES[event][s]
    cols, rows = shapes.SETS[event][name][:2]
    seen = lambda c: 0 <= x + 8 * c < 248
    full = [(cols - 1 - c if f & 128 else c, r) for c, r, _ in shapes.cells(event, name, f & 127)]
    n = sum(1 for c, r in full if seen(c) and y + 8 * r < 128)
    empty = sum(1 for c in range(cols) if seen(c) for r in range(rows) if y + 8 * r < 128) - n
    return [n * (x & 7 == 0), n * (x & 7 != 0), n * (8 - (x & 7)) * (x & 7 != 0), empty, 1]


def main():
    rom = os.environ.get('WOTT_ROM') or sys.exit('WOTT_ROM is not set: the ROM of the 48K Spectrum, a file')
    for event in (1, 2, 3):
        orig.use(event)
        rows, times = [], []
        for plan in ('demo%d', 'mash%d-1', 'mash%d-3'):
            name = plan % event
            _, keys, pokes, passes, flags = rules.plans()[name]
            passes = min(passes, 500)
            log = subprocess.run([os.path.join(rules.OUT, 'original'), rom, os.path.join(rules.OUT, 'images'), str(event), keys, pokes,
                                  str(passes), flags, os.path.join(rules.OUT, 'time.r')], capture_output=True, text=True, timeout=120).stdout
            total, last, quiet = np.zeros(5), None, False
            for line in log.splitlines():
                w = line.split()
                if w[0] == 'D':
                    total += cost(event, w)
                elif w[0] == 'P':
                    s = dict(i.split('=') for i in w[2:])
                    now = int(s['time'])
                    # the noises of the pass before are in this time
                    if last and quiet and s['gentle'] == '00' and s['state'] == before['state'] and s['dmg'] == '0' and s['fdmg'] == '0':
                        rows.append(np.append(total, [int(before['pan']), 1.]))
                        times.append(now - last)
                    quiet = s['tone'] == 'ff' and s['hits'] == '0000' and s['clash'] == '00' and s['move'] not in ('8f', '97')
                    last, total, before = now, np.zeros(5), s
        a, t = np.array(rows), np.array(times, float)
        k, *_ = np.linalg.lstsq(a, t, rcond=None)
        with np.errstate(all='ignore'):
            e = a @ k - t
        print('event %d: %d passes, %.0f to %.0f T-states, mean %.0f' % (event, len(t), t.min(), t.max(), t.mean()))
        print('  cell %.0f, shifted %.0f and %.0f for a shift, empty %.0f, picture %.0f, background %.0f, pass %.0f' % tuple(k))
        print('  error: %.0f rms, %.0f worst' % (np.sqrt((e * e).mean()), abs(e).max()))


if __name__ == '__main__':
    main()
