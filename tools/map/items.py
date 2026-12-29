#!/usr/bin/env python3
"""Writes tools/map/map.json: every known thing on the four tapes. It follows the tables of
the original, so a list ends where the original ends it.

An item has an id, group/name, a kind, its pieces in the files, and its address."""
import json
import os

import dis
import orig
import shapes

HERE = os.path.dirname(os.path.abspath(__file__))
M = orig.MEM


def word(a):
    return M[a & 65535] | M[a + 1 & 65535] << 8


# What each event has at a fixed address: name, address, length, kind.
FIXED = {
    0: [('screen', 0x4000, 6912, 'screen'), ('mirrored-bytes', 0xFE00, 256, 'table'), ('ink-to-mask', 0xFF00, 256, 'table'),
        ('font', 0x6000, 728, 'font'), ('one-byte', 0x5DBF, 1, 'unused'), ('names', 0x5DC0, 41, 'text'), ('texts', 0x5DE9, 258, 'text'),
        ('texts-of-the-load', 0xBC2B, 14, 'text'), ('name-pointers', 0x5F7C, 8, 'table')],
    1: [('tune', 0x9FE1, 140, 'tune'), ('mirrored-bytes', 0xFE00, 256, 'table'), ('ink-to-mask', 0xFF00, 256, 'table'),
        ('return', 0x9D74, 2, 'state'), ('copy-lines', 0x9D76, 141, 'code'), ('light-masks', 0x9F52, 8, 'table'), ('lights', 0x9F5A, 32, 'table'),
        ('player-place', 0xA0A7, 5, 'state'), ('plotter', 0xA159, 107, 'code'), ('plotter-steps', 0xA1C4, 110, 'table'), ('planes', 0xA4F8, 8, 'state'),
        ('foe-sets', 0xA500, 36, 'table'), ('foe-frames', 0xA524, 2, 'state'), ('moves', 0xA667, 64, 'pointers'), ('move-frames', 0xA6A7, 64, 'lists'),
        ('heights', 0xA7DD, 21, 'table'), ('tile-pages', 0xA832, 72, 'table'), ('hits-of', 0xA940, 56, 'hits'), ('hit-set', 0xA978, 1, 'state'),
        ('demo', 0xAA88, 106, 'table'), ('state', 0xB0AC, 54, 'state'), ('spawns', 0xB0E2, 48, 'table'), ('foe-lists', 0xB112, 14, 'pointers'),
        ('foe-states', 0xB120, 12, 'pointers'), ('foe-moves', 0xB329, 64, 'pointers'), ('few-moves', 0xB3D1, 4, 'table'), ('hit-frames', 0xB3D5, 32, 'table'),
        ('scene', 0xE800, 2048, 'bitmap'), ('things', 0xFAE0, 400, 'table')],
    2: [('tune', 0x9FD7, 124, 'tune'), ('mirrored-bytes', 0xFE00, 256, 'table'), ('ink-to-mask', 0xFF00, 256, 'table'),
        ('return', 0x9D41, 2, 'state'), ('copy-lines', 0x9D43, 143, 'code'), ('drawn', 0x9E7D, 2, 'state'), ('light-masks', 0x9F48, 8, 'table'),
        ('lights', 0x9F50, 32, 'table'), ('place', 0xA08D, 6, 'state'), ('plotter', 0xA1EA, 108, 'code'), ('plotter-steps', 0xA256, 128, 'table'),
        ('plotter-end', 0xA2DB, 23, 'code'), ('river', 0xA5BB, 24, 'state'), ('river-pictures', 0xA5D7, 16, 'table'), ('river-moves', 0xA5E7, 16, 'pointers'),
        ('foe-sets', 0xA5F7, 32, 'table'), ('zeros', 0xA617, 8, 'table'), ('moves', 0xA756, 64, 'pointers'), ('move-frames', 0xA796, 64, 'lists'),
        ('drop', 0xA965, 9, 'table'), ('jump', 0xA96E, 12, 'table'), ('tile-pages', 0xA9A2, 61, 'table'), ('hits-of', 0xAA85, 24, 'hits'),
        ('hit-set', 0xAA9D, 1, 'state'), ('demo', 0xAA9E, 68, 'table'), ('state', 0xAF5D, 53, 'state'), ('spawns', 0xAF92, 20, 'table'),
        ('foe-lists', 0xAFA6, 6, 'pointers'), ('foe-states', 0xAFAC, 6, 'pointers'), ('foe-moves', 0xB163, 64, 'pointers'), ('few-moves', 0xB1A3, 4, 'table'),
        ('hit-frames', 0xB1EF, 32, 'table'), ('scene', 0xD000, 4096, 'bitmap'), ('colours', 0xE800, 512, 'table'),
        ('pages-2', 0xB315, 38, 'table'), ('pages-3', 0xB43E, 42, 'table')],
    3: [('tune', 0xA17B, 148, 'tune'), ('mirrored-bytes', 0xFE00, 256, 'table'), ('ink-to-mask', 0xFF00, 256, 'table'),
        ('return', 0x9D69, 2, 'state'), ('copy-lines', 0x9D6B, 321, 'code'), ('drawn', 0x9F47, 2, 'state'), ('light-masks', 0xA0EC, 8, 'table'),
        ('lights', 0xA0F4, 32, 'table'), ('place', 0xA249, 7, 'state'), ('plotter', 0xA353, 108, 'code'), ('plotter-steps', 0xA3BF, 128, 'table'),
        ('plotter-end', 0xA444, 23, 'code'), ('bird-looks', 0xA7FB, 94, 'lists'), ('waves', 0xA8E2, 12, 'table'), ('court', 0xA8EE, 24, 'state'),
        ('walls', 0xA90E, 12, 'table'), ('court-pictures', 0xA91A, 16, 'table'), ('court-moves', 0xA92A, 16, 'pointers'), ('foe-sets', 0xA93A, 24, 'table'),
        ('pans', 0xA952, 54, 'table'), ('pan', 0xA988, 8, 'state'), ('moves', 0xAA6D, 64, 'pointers'), ('move-frames', 0xAAAD, 64, 'lists'),
        ('jump', 0xACC3, 12, 'table'), ('tile-pages', 0xACDD, 50, 'table'), ('hits-of', 0xADB5, 24, 'hits'), ('hit-set', 0xADCD, 1, 'state'),
        ('demo', 0xADCE, 98, 'table'), ('state', 0xB1DE, 51, 'state'), ('spawns', 0xB211, 20, 'table'), ('foe-lists', 0xB225, 6, 'pointers'),
        ('foe-moves', 0xB3CA, 64, 'pointers'), ('few-moves', 0xB40A, 4, 'table'), ('hit-frames', 0xB456, 32, 'table'), ('scene', 0xDA00, 1536, 'bitmap'),
        ('pages-2', 0xB55B, 33, 'table'), ('pages-3', 0xB5E4, 36, 'table')],
}
# More ways into the code than the first one: jump tables with how many entries are used.
ENTRIES = {0: [0x5BF4, 0xBB3E, 0x5F43, 0x5F65], 1: [0x9C40, 0xA87A, 0x9E3A], 2: [0x9C40, 0xA3D1, 0xA9DF, 0x9E33], 3: [0x9C40, 0xA5D0, 0xAD0F, 0x9EF0]}
TABLES = {0: [], 1: [(0xA667, 32), (0xB120, 5), (0xB329, 32)], 2: [(0xA756, 32), (0xAFAC, 3), (0xB163, 32), (0xA5E7, 8)],
          3: [(0xAA6D, 32), (0xB3CA, 32), (0xA92A, 8)]}
# The hit lists that code names, and the tables of each enemy: 0x6C or 0x48 bytes, then 32.
HITS = {1: [0xB298, 0xB2C1, 0xB2FF], 2: [0xB13B, 0xB14B, 0xB156], 3: [0xB3A4, 0xB3B4, 0xB3BF]}
FOES = {1: (0xB112, 7, 0x6C), 2: (0xAFA6, 3, 0x48), 3: (0xB225, 3, 0x48)}
PICTURES = {1: {'player': 72, 'type2': 18, 'type3': 8, 'type4': 24, 'type5': 28, 'type6': 8, 'type7': 20, 'type8': 4, 'type9': 4, 'thing': 15, 'live': 12},
            2: {'player': 43, 'type2': 38, 'type3': 31, 'thing': 42, 'splash': 4},
            3: {'player': 49, 'type2': 33, 'type3': 31, 'thing': 18, 'front': 2, 'bird': 21}}


def frames_end(a):
    while M[a] < 0xFE:
        a += 1
    return a + 1


def hits_end(a):
    a += 1
    while M[a] != 0xFF:
        a += M[a + 1] + 2
    return a + 1


def things(event):
    """(name, address, length, kind) of all of an event."""
    out = list(FIXED[event])
    entries = list(ENTRIES[event])
    for at, n in TABLES[event]:
        entries += [w for w in (word(at + 2 * i) for i in range(n)) if w]
    code = dis.trace(entries)[0]
    start = end = None
    for pc in sorted(code):
        if pc != end:
            if start is not None:
                out.append(('code-%04x' % start, start, end - start, 'code'))
            start = pc
        end = pc + code[pc][0]
    out.append(('code-%04x' % start, start, end - start, 'code'))
    if not event:
        return out
    lists = {}
    for name, at, n, kind in FIXED[event]:
        if name == 'move-frames':
            lists.update({word(at + 2 * i): 0 for i in range(32) if word(at + 2 * i)})
        if kind == 'hits':
            for i in range(n // 2):
                w = word(at + 2 * i)
                if w > 0xA000:
                    out.append(('hits-%04x' % w, w, hits_end(w) - w, 'hit-list'))
    for w in HITS[event]:
        out.append(('hits-%04x' % w, w, hits_end(w) - w, 'hit-list'))
    at, n, head = FOES[event]
    for i in range(n):
        w = word(at + 2 * i)
        if w:
            out.append(('foe-%d' % (i + 1), w, head + 32, 'foe'))
            lists.update({word(w + 2 * k): 0 for k in range(32)})
    for a in lists:
        out.append(('frames-%04x' % a, a, frames_end(a) - a, 'frame-list'))
    for name, n in PICTURES[event].items():
        cols, rows, maps, tiles, table = shapes.SETS[event][name]
        out.append((name + '-maps', maps, n * cols * rows, 'maps'))
        used = [a for k in range(n) for _, _, a in shapes.cells(event, name, k)]
        out.append((name + '-tiles', min(used), max(used) + 8 - min(used), 'tiles'))
    # one place can have two names
    seen, unique = set(), []
    for t in out:
        if t[:1] + t[1:3] not in seen and (t[1], t[2]) not in {(u[1], u[2]) for u in unique}:
            unique.append(t)
        seen.add(t[:3])
    return unique


def pieces(address, length):
    """The places in the files, as [file, offset, length], of a range of memory."""
    out = []
    for a in range(address, address + length):
        s = orig.SRC[a & 65535]
        if s is None:
            continue
        if out and out[-1]['file'] == s[0] and out[-1]['offset'] + out[-1]['length'] == s[1]:
            out[-1]['length'] += 1
        else:
            out.append({'file': s[0], 'offset': s[1], 'length': 1})
    return out


def main():
    items, taken = [], set()
    for event in range(4):
        orig.use(event)
        group = 'event%d' % event if event else 'master'
        for name, at, n, kind in sorted(things(event), key=lambda t: t[1]):
            p = [q for q in pieces(at, n) if (q['file'] == event + 1 if event else q['file'] == 1)]
            if p:
                items.append({'id': group + '/' + name, 'kind': kind, 'pieces': p, 'address': '0x%04X' % at, 'length': n})
    # the container: all that is outside the data of the blocks
    data = {f: [] for f in (1, 2, 3, 4)}
    for f, o, n, _ in orig.MASTER + sum(orig.EVENTS, []):
        data[f].append((o, n))
    for f, spans in data.items():
        at = 0
        for o, n in sorted(spans) + [(len(orig.FILES[f - 1]), 0)]:
            if o > at:
                items.append({'id': 'tape%d/around-%d' % (f, at), 'kind': 'tape', 'pieces': [{'file': f, 'offset': at, 'length': o - at}]})
            at = o + n
    with open(os.path.join(HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')


if __name__ == '__main__':
    main()
