#!/usr/bin/env python3
"""Paints everything that moves: art/figures-EVENT.png and art/figures-EVENT.json.

The original's pictures have ink and paper only. What the ink does says what a thing is
made of: a pattern of single dots is cloth or fur, black areas are leather, wood or hair,
and white areas are skin, bone or steel. The painter finds the outline, sorts each pixel
into one of these materials, and gives each one its own ramp, with the light from above.

usage: figures.py [EVENT ...]"""
import json
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]
import orig
import shapes

CLEAR = 3                       # the index with no colour, in each group of 16
COLUMNS = 16                    # pictures in a row of the sheet

# A colour is 0 to 7 for red, green and blue. A look has 15 of them:
# 0 outline, 1 2 cloth dark, 4 5 6 cloth light, 7 8 dark areas, 9 their light,
# 10 11 12 13 light areas from dark to light, 14 steel or sparks, 15 white
CLOTH = [1, 2, 4, 5, 6]
DARK = [7, 8, 9]
LIGHT = [10, 11, 12, 13]
SPARK, SHINE = 14, 15


def look(outline, cloth, dark, light, spark, shine=(7, 7, 7)):
    c = [outline, cloth[0], cloth[1], (7, 0, 7), *cloth[2:], *dark, *light, spark, shine]
    assert len(c) == 16, len(c)
    return c


SKIN = [(4, 2, 1), (5, 3, 2), (6, 4, 3), (7, 5, 4)]
LEATHER = [(1, 0, 0), (2, 1, 0), (4, 2, 1)]
STEEL = (5, 6, 7)
LOOKS = {
    'ninja': look((0, 0, 1), [(0, 0, 2), (0, 1, 3), (1, 2, 4), (1, 3, 5), (3, 4, 6)], LEATHER, SKIN, STEEL),
    'red': look((1, 0, 0), [(2, 0, 0), (3, 0, 0), (4, 1, 0), (5, 1, 1), (6, 2, 1)], LEATHER, SKIN, STEEL),
    'hound': look((1, 0, 0), [(2, 1, 0), (3, 1, 0), (4, 2, 0), (5, 3, 1), (6, 4, 2)], [(1, 0, 0), (2, 0, 0), (4, 1, 0)],
                  [(4, 3, 2), (5, 4, 2), (6, 5, 3), (7, 6, 5)], (7, 5, 1)),
    'gnoll': look((0, 1, 0), [(0, 2, 0), (1, 3, 0), (2, 4, 1), (3, 5, 1), (4, 6, 2)], [(1, 0, 1), (2, 0, 2), (4, 1, 3)],
                  [(2, 4, 1), (3, 5, 2), (5, 6, 3), (6, 7, 5)], (7, 3, 0), (7, 6, 1)),
    'robe': look((1, 0, 1), [(1, 0, 2), (2, 0, 3), (3, 1, 4), (4, 2, 5), (5, 3, 6)], [(0, 0, 0), (1, 0, 1), (2, 0, 2)],
                 [(3, 2, 4), (4, 3, 5), (5, 5, 6), (7, 6, 7)], (2, 7, 7)),
    'ogre': look((1, 0, 0), [(3, 1, 1), (4, 2, 1), (5, 3, 1), (6, 4, 2), (7, 5, 3)], [(1, 0, 0), (2, 1, 0), (3, 1, 0)],
                 [(5, 3, 2), (6, 4, 2), (7, 5, 3), (7, 6, 5)], (7, 7, 3)),
    'cloud': look((3, 3, 4), [(4, 4, 5), (4, 5, 6), (5, 6, 6), (6, 6, 7), (7, 7, 7)], [(3, 3, 5), (4, 4, 6), (5, 5, 7)],
                  [(5, 6, 7), (6, 6, 7), (6, 7, 7), (7, 7, 7)], (7, 7, 7)),
    'marble': look((1, 1, 2), [(2, 2, 3), (3, 3, 4), (4, 4, 5), (5, 5, 6), (6, 6, 6)], [(1, 1, 2), (2, 2, 3), (3, 3, 4)],
                   [(4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)], (5, 3, 1)),
    'rock': look((2, 0, 0), [(3, 1, 0), (4, 2, 1), (5, 2, 1), (6, 3, 1), (6, 4, 2)], [(2, 0, 0), (3, 1, 0), (4, 2, 1)],
                 [(5, 3, 1), (6, 4, 2), (7, 5, 3), (7, 6, 4)], (3, 4, 1)),
    'temple': look((1, 0, 0), [(3, 0, 0), (4, 1, 0), (5, 1, 0), (6, 2, 0), (7, 3, 1)], [(1, 0, 0), (2, 0, 0), (0, 3, 2)],
                   [(5, 4, 1), (6, 5, 2), (7, 6, 3), (7, 7, 5)], (5, 3, 1)),
    'plant': look((0, 1, 0), [(0, 2, 0), (1, 3, 0), (1, 4, 0), (2, 5, 1), (4, 6, 1)], [(2, 1, 0), (3, 1, 0), (4, 2, 0)],
                  [(3, 4, 0), (5, 1, 1), (7, 3, 2), (7, 6, 2)], (5, 4, 1)),
    'water': look((1, 2, 3), [(2, 3, 5), (2, 4, 6), (3, 5, 7), (4, 6, 7), (6, 7, 7)], [(2, 2, 3), (3, 3, 4), (4, 4, 5)],
                  [(4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)], (5, 7, 7)),
    'bones': look((1, 1, 0), [(3, 2, 2), (4, 3, 2), (5, 5, 3), (6, 6, 5), (7, 7, 6)], [(2, 0, 0), (4, 0, 0), (6, 1, 1)],
                  [(4, 4, 3), (5, 5, 4), (6, 6, 5), (7, 7, 6)], (4, 2, 0)),
    'dwarf': look((1, 0, 0), [(2, 1, 0), (4, 2, 0), (5, 3, 0), (6, 4, 0), (7, 5, 1)], [(1, 1, 1), (2, 2, 2), (4, 4, 4)],
                  SKIN, (6, 6, 7)),
    'ripple': look((1, 4, 6), [(1, 4, 6), (2, 5, 6), (3, 5, 7), (4, 6, 7), (6, 7, 7)], [(4, 6, 7), (5, 7, 7), (6, 7, 7)],
                   [(4, 6, 7), (5, 7, 7), (6, 7, 7), (7, 7, 7)], (7, 7, 7)),
    'duck': look((2, 1, 0), [(4, 3, 1), (5, 4, 2), (6, 5, 3), (7, 6, 4), (7, 7, 6)], [(1, 2, 1), (1, 3, 1), (2, 4, 2)],
                 [(5, 5, 4), (6, 6, 5), (7, 7, 6), (7, 7, 7)], (5, 7, 7)),
    'log': look((1, 0, 0), [(2, 1, 0), (3, 1, 0), (4, 2, 1), (5, 3, 1), (6, 4, 2)], [(1, 0, 0), (2, 1, 0), (3, 2, 1)],
                [(4, 3, 1), (5, 4, 2), (6, 5, 3), (7, 6, 4)], (5, 7, 7)),
    'armour': look((1, 0, 0), [(3, 1, 0), (4, 2, 0), (5, 3, 0), (6, 5, 1), (7, 6, 3)], [(2, 0, 0), (4, 0, 0), (5, 1, 1)],
                   [(5, 4, 2), (6, 5, 3), (7, 6, 4), (7, 7, 6)], STEEL),
    'samurai': look((0, 0, 0), [(0, 2, 2), (1, 3, 2), (1, 4, 3), (2, 5, 4), (4, 6, 5)], [(1, 0, 0), (3, 0, 0), (5, 1, 0)],
                    SKIN, STEEL),
    'people': look((1, 0, 0), [(2, 1, 1), (3, 2, 1), (4, 3, 2), (5, 4, 2), (6, 5, 3)], [(2, 1, 0), (3, 1, 0), (5, 2, 0)],
                   [(4, 3, 1), (5, 4, 2), (6, 5, 3), (7, 6, 4)], (7, 7, 7)),
    'wall': look((1, 1, 1), [(2, 2, 2), (3, 3, 2), (4, 3, 3), (5, 4, 3), (6, 5, 4)], [(1, 1, 1), (2, 2, 2), (3, 2, 2)],
                 [(4, 3, 3), (5, 4, 3), (6, 5, 4), (7, 6, 5)], (3, 5, 1)),
    'owl': look((1, 0, 0), [(2, 1, 0), (3, 2, 1), (4, 3, 1), (5, 4, 2), (6, 5, 4)], [(1, 0, 0), (2, 1, 0), (3, 1, 0)],
                [(5, 4, 3), (6, 5, 4), (7, 6, 5), (7, 7, 6)], (7, 6, 0)),
}

STONE = {'wide': True}          # bright areas are flat stone, not skin with a round form
NINJA = {'eyes': True}          # his eyes show in a slit that is open at the front
BLADE = {'thin': 'steel'}       # long thin parts are a blade
POLE = {'thin': 'wood'}
# event: [(set, first, last + 1, look, how)]. The order is the order of the pictures' numbers.
CAST = {
    1: [('player', 0, 50, 'ninja', NINJA), ('player', 64, 72, 'ninja', NINJA),
        ('type2', 0, 18, 'hound', {}), ('type3', 0, 8, 'hound', {}), ('type4', 0, 19, 'gnoll', {}), ('type4', 19, 20, 'gnoll', {'fire': 28}), ('type4', 20, 21, 'gnoll', {'fire': 17}),
        ('type4', 21, 22, 'gnoll', {'fire': 9}), ('type4', 22, 23, 'gnoll', {'fire': 0}), ('type4', 23, 24, 'gnoll', {}), ('type5', 0, 28, 'robe', {'sparks': 24}),
        ('type6', 0, 8, 'robe', {}), ('type7', 0, 20, 'ogre', {}), ('type8', 0, 4, 'cloud', {}), ('type9', 0, 4, 'robe', {}),
        ('thing', 0, 1, 'marble', STONE), ('thing', 1, 2, 'temple', STONE), ('thing', 2, 3, 'marble', STONE), ('thing', 3, 4, 'plant', {}),
        ('thing', 4, 5, 'marble', STONE), ('thing', 5, 6, 'temple', STONE), ('thing', 6, 8, 'rock', STONE), ('thing', 8, 9, 'marble', STONE),
        ('thing', 9, 10, 'rock', STONE), ('thing', 10, 11, 'temple', STONE), ('thing', 11, 13, 'rock', STONE), ('thing', 13, 15, 'marble', STONE),
        ('live', 0, 4, 'water', {}), ('live', 4, 12, 'plant', {})],
    2: [('player', 0, 43, 'ninja', {**NINJA, **POLE}), ('type2', 0, 38, 'bones', {'thin': 'spear'}), ('type3', 0, 31, 'dwarf', {}),
        ('thing', 0, 8, 'ripple', {}), ('thing', 8, 16, 'duck', {}), ('thing', 16, 30, 'log', {}), ('thing', 34, 42, 'ripple', {}),
        ('splash', 0, 4, 'ripple', {})],
    3: [('player', 0, 49, 'ninja', {**NINJA, **BLADE}), ('type2', 0, 33, 'armour', BLADE), ('type3', 0, 26, 'samurai', BLADE),
        ('type3', 26, 31, 'samurai', {'loose': True}),
        ('thing', 0, 2, 'cloud', {'loose': True}), ('thing', 2, 18, 'people', {}), ('front', 0, 2, 'wall', {**STONE, 'closed': True}), ('bird', 0, 21, 'owl', {})],
}


def near(a, value=0):
    """a and its 8 neighbours, as 9 arrays."""
    p = np.pad(a, 1, constant_values=value)
    h, w = a.shape
    return np.array([p[1 + y:1 + y + h, 1 + x:1 + x + w] for y in (-1, 0, 1) for x in (-1, 0, 1)])


def outside(ink):
    """What the paper around the figure reaches, not through corners."""
    h, w = ink.shape
    out = np.zeros((h + 2, w + 2), bool)
    wall = np.pad(ink, 1, constant_values=False)
    out[0, :] = out[-1, :] = out[:, 0] = out[:, -1] = True
    while True:
        n = out.copy()
        n[1:] |= out[:-1]
        n[:-1] |= out[1:]
        n[:, 1:] |= out[:, :-1]
        n[:, :-1] |= out[:, 1:]
        n &= ~wall
        if (n == out).all():
            return out[1:-1, 1:-1]
        out = n


def parts(a):
    """Areas that hang together, corners too: an array of numbers from 1, and their count."""
    label, n = np.zeros(a.shape, int), 0
    for start in zip(*np.nonzero(a)):
        if label[start]:
            continue
        n += 1
        todo = [start]
        label[start] = n
        while todo:
            y, x = todo.pop()
            for i in range(max(0, y - 1), min(a.shape[0], y + 2)):
                for j in range(max(0, x - 1), min(a.shape[1], x + 2)):
                    if a[i, j] and not label[i, j]:
                        label[i, j] = n
                        todo.append((i, j))
    return label, n


def smooth(a, inside, times):
    a = a.astype(float)
    for _ in range(times):
        w = near(inside.astype(float))
        a = np.where(inside, (near(a * inside) * 1.0).sum(0) / np.maximum(w.sum(0), 1), 0)
    return a


def light_of(body):
    """-1 to 1 for each pixel: how much it faces the light, as if the form were round."""
    depth, ring = np.zeros(body.shape), body.copy()
    while ring.any():
        depth += ring
        ring = ring & near(ring).all(0)
    depth = smooth(np.sqrt(depth), body, 2)
    p = np.pad(depth, 1)
    gx, gy = (p[1:-1, 2:] - p[1:-1, :-2]) / 2, (p[2:, 1:-1] - p[:-2, 1:-1]) / 2
    v = (gx * .5 + gy * .85) / np.sqrt(gx * gx + gy * gy + .06)
    return smooth(v, body, 1)


def straight(y, x):
    """How far the points are from one line: less than a pixel and a bit."""
    return np.sqrt(max(np.linalg.eigvalsh(np.cov(np.array([y, x], float)))[0], 0)) < 1.15


def thin_parts(inside):
    """Long parts that a square of 5 by 5 does not fit in: a blade, a pole."""
    small = near(near(~inside, True).any(0), True).any(0)
    body = near(near(~small).any(0)).any(0)
    out = np.zeros(inside.shape, bool)
    label, n = parts(inside & ~body)
    for k in range(1, n + 1):
        y, x = np.nonzero(label == k)
        if len(y) >= 12 and np.hypot(np.ptp(y), np.ptp(x)) >= 9 and straight(y, x):
            out |= label == k
    return out


def paint(ink, how):
    """The index of each pixel."""
    out = np.full(ink.shape, CLEAR, np.uint8)
    wall = ink
    if how.get('closed'):       # the dots are a surface too
        wall = near(~near(ink).any(0), False).any(0)
        wall = ~wall | ink
    inside = ~outside(wall)
    face = np.zeros(ink.shape, bool)
    if how.get('eyes') and inside.any():
        top = np.nonzero(inside.any(1))[0][0]
        for y, x in zip(*np.nonzero(~inside[top:top + 12])):
            y += top
            above, below = ink[max(0, y - 2):y, x].any(), ink[y + 1:y + 4, x].any()
            face[y, x] = above and below and (ink[y, x + 1:x + 6].any() or ink[y, max(0, x - 5):x].any())
        inside = inside | face
    if not inside.any():
        return out
    p = np.pad(ink, 1, mode='edge')
    differ = sum((p[1 + y:1 + y + ink.shape[0], 1 + x:1 + x + ink.shape[1]] != ink).astype(int) for y, x in ((0, 1), (1, 0), (0, -1), (-1, 0)))
    dots = inside & (differ >= 3)
    cloth = inside & (near(dots).sum(0) >= 3)
    rest = inside & ~cloth
    # an area counts when a square of 2 by 2 fits in it
    def core(a):
        p = np.pad(a, 1)
        s = p[:-1, :-1] & p[1:, :-1] & p[:-1, 1:] & p[1:, 1:]
        return (s[:-1, :-1] | s[1:, :-1] | s[:-1, 1:] | s[1:, 1:]) & a
    dark, bright = core(rest & ink), core(rest & ~ink)
    label, n = parts(rest & ~ink)
    steel = np.zeros(ink.shape, bool)
    for k in range(1, n + 1):
        y, x = np.nonzero(label == k)
        long = max(np.ptp(y), np.ptp(x)) + 1
        if long >= 9 and len(y) <= long * 2.6 and not how.get('wide') and straight(y, x):
            steel |= label == k
    lit = light_of(inside)
    if how.get('wide'):
        lit = lit * .8
    line = rest & ink & ~dark                       # single lines of ink

    def ramp(where, colours, middle, gain):
        v = np.clip(np.round(middle + lit * gain), 0, len(colours) - 1).astype(int)
        out[where] = np.array(colours)[v][where]

    # the density of the ink makes cloth lighter or darker
    dense = near((ink & inside).astype(float)).sum(0) / np.maximum(near(inside.astype(float)).sum(0), 1)
    v = np.clip(np.round(2 + lit * 2.1 + (.5 - dense) * 2.4), 0, 4).astype(int)
    out[inside] = np.array(CLOTH)[v][inside]
    ramp(dark, DARK, .7, 1.4)
    ramp(rest & ~ink, [CLOTH[2], CLOTH[3], CLOTH[4]], 1.2, 1)
    ramp(bright, LIGHT, 1.7, 1.7)
    out[steel] = SPARK
    out[steel & (lit > .25)] = SHINE
    edge = inside & near(~inside, True).any(0)
    out[line & edge] = 0
    out[line & ~edge] = CLOTH[0]
    out[line & ~edge & (near(bright).any(0)) & ~near(cloth).any(0)] = LIGHT[0]
    thin = how.get('thin') and thin_parts(inside)
    if how.get('thin') == 'spear':
        out[thin & ink] = SPARK
        out[thin & ink & (lit > .1)] = DARK[2]
    elif how.get('thin') == 'wood':
        out[thin] = np.where(lit[thin] > 0, DARK[2], DARK[1])
        out[thin & (lit > .55)] = LIGHT[0]
    elif how.get('thin'):
        out[thin] = np.where(ink[thin], CLOTH[0], np.where(lit[thin] > 0, SHINE, SPARK))
    out[face] = LIGHT[2]
    if 'fire' in how:
        flames = inside & (np.arange(ink.shape[0])[:, None] >= how['fire'])
        out[flames] = np.where(ink[flames], SPARK, SHINE)
    # what does not hang on the figure: sparks, drops, dust
    label, n = parts(inside)
    size = [(label == k).sum() for k in range(1, n + 1)]
    for k in range(1, n + 1):
        if size[k - 1] <= how.get('sparks', 14) and size[k - 1] < max(size) / 4:
            out[label == k] = SPARK
    if how.get('loose') or max(size) <= 14:
        out[inside] = np.where(lit[inside] > 0, SHINE, SPARK)
    return out


def main(events):
    os.makedirs(os.path.join(ROOT, 'art'), exist_ok=True)
    for event in events:
        orig.use(event)
        cols, rows = shapes.SETS[event]['player'][:2]
        w, h, all_, notes = cols * 8, rows * 8, [], []
        looks = []
        for name, first, last, colours, how in CAST[event]:
            if colours not in looks:
                looks.append(colours)
            for n in range(first, last):
                all_.append(paint(np.array(shapes.rows_of(event, name, n), bool), how))
                notes.append([name, n, looks.index(colours)])
        if 'red' not in looks:
            looks.append('red')
        sheet = np.full((-(-len(all_) // COLUMNS) * h, COLUMNS * w), CLEAR, np.uint8)
        for i, p in enumerate(all_):
            y, x = i // COLUMNS * h, i % COLUMNS * w
            sheet[y:y + h, x:x + w] = p + 16 * notes[i][2]
        palette = [c * 255 // 7 for l in looks for rgb in LOOKS[l] for c in rgb]
        im = Image.fromarray(sheet)
        im.putpalette(palette + [0] * (768 - len(palette)))
        im.save(os.path.join(ROOT, 'art', 'figures-%d.png' % event))
        with open(os.path.join(ROOT, 'art', 'figures-%d.json' % event), 'w') as f:
            json.dump({'width': w, 'height': h, 'looks': looks, 'colours': [LOOKS[l] for l in looks], 'pictures': notes}, f)
        print('event %d: %d pictures, %d looks' % (event, len(all_), len(looks)))


if __name__ == '__main__':
    main([int(a) for a in sys.argv[1:]] or [1, 2, 3])
