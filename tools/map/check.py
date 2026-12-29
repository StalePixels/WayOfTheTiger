#!/usr/bin/env python3
"""Decodes everything in map.json, writes it to build/map/, and lists the bytes of the tapes
that are in no item. It stops at an item that is outside its file, at a pointer that leads
to no item, and at a list that does not end in its item."""
import json
import os
import sys

from PIL import Image

import items as maker
import orig
import shapes

HERE = os.path.dirname(os.path.abspath(__file__))


def fail(i, why):
    sys.exit('%s: %s' % (i['id'], why))


def main():
    with open(os.path.join(HERE, 'map.json')) as f:
        items = json.load(f)
    used = [bytearray(len(d)) for d in orig.FILES]
    for i in items:
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(used[p['file'] - 1]):
                fail(i, 'outside its file')
            for n in range(p['offset'], p['offset'] + p['length']):
                used[p['file'] - 1][n] = 1
    count, pictures = {}, 0
    for event in range(4):
        orig.use(event)
        M = orig.MEM
        group = 'event%d/' % event if event else 'master/'
        mine = [i for i in items if i['id'].startswith(group)]
        starts = {int(i['address'], 16) for i in mine}
        inside = lambda a: any(int(i['address'], 16) <= a < int(i['address'], 16) + i['length'] for i in mine)
        for i in mine:
            count[i['kind']] = count.get(i['kind'], 0) + 1
            at, n = int(i['address'], 16), i['length']
            if i['kind'] in ('pointers', 'lists') and i['id'] not in ('event3/bird-looks',):
                for a in range(at, at + n, 2):
                    if maker.word(a) and not inside(maker.word(a)):
                        fail(i, 'the pointer at %04X leads to %04X, which is no item' % (a, maker.word(a)))
            if i['kind'] == 'frame-list' and (M[at + n - 1] < 0xFE or maker.frames_end(at) != at + n):
                fail(i, 'the list does not end')
            if i['kind'] == 'hit-list' and maker.hits_end(at) != at + n:
                fail(i, 'the list does not end')
            if i['kind'] == 'text':
                with open(os.path.join(orig.OUT, i['id'].replace('/', '-') + '.txt'), 'w') as f:
                    f.write(''.join(chr(c & 127) + '\n' * (c >> 7) if 32 <= c & 127 < 127 else '<%d>' % c for c in M[at:at + n]))
        for name, n in maker.PICTURES.get(event, {}).items():
            w, h = (8 * v for v in shapes.SETS[event][name][:2])
            sheet = Image.new('L', (16 * w, -(-n // 16) * h), 96)
            for k in range(n):
                for _, _, a in shapes.cells(event, name, k):
                    if not inside(a):
                        sys.exit('event%d/%s %d: a cell at %04X is in no item' % (event, name, k, a))
                im = Image.new('L', (w, h))
                im.putdata([0 if v else 255 for r in shapes.rows_of(event, name, k) for v in r])
                sheet.paste(im, (k % 16 * w, k // 16 * h))
            sheet.save(os.path.join(orig.OUT, 'event%d-%s.png' % (event, name)))
            pictures += n
        del starts
    print(len(items), 'items, no error.', pictures, 'pictures.', ', '.join('%d %s' % (v, k) for k, v in sorted(count.items())))
    where = {}
    for event in range(4):
        orig.use(event)
        where.update({s: (event, a) for a, s in enumerate(orig.SRC) if s and s not in where})
    for f, u in enumerate(used):
        n = 0
        while n < len(u):
            e = n
            while e < len(u) and not u[e]:
                e += 1
            if e > n:
                event, a = where[f + 1, n]
                same = set(orig.FILES[f][n:e])
                print('  file %d, %5d to %5d (%d bytes), event %d, %04X to %04X%s' % (f + 1, n, e - 1, e - n, event, a, a + e - n - 1, ', all %02X' % same.pop() if len(same) == 1 else ''))
            n = e + 1


if __name__ == '__main__':
    main()
