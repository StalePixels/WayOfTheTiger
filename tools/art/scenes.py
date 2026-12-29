#!/usr/bin/env python3
"""Paints the backgrounds of the three events, and the loading screen.

    art/scene-EVENT.png     256x128, the original's lines 0 to 127 with colours of its own
    art/loading/screen.png  the loading screen with the frame and the panel

The painter takes the original's ink as light and shadow: the share of ink around a pixel
is its brightness, so patterns of dots become flat tones."""
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]
import orig
from common import *
from figures import near, outside


def screen(at, lines):
    """Lines of the original's memory in the order of a Spectrum's screen."""
    out = np.zeros((lines, 256), bool)
    for y in range(lines):
        a = at + ((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2)
        out[y] = np.unpackbits(np.frombuffer(bytes(orig.MEM[a:a + 32]), np.uint8)).astype(bool)
    return out


def plain(event):
    """The ink of a background: what the program makes from the original too. 128 lines."""
    orig.use(event)
    out = np.zeros((128, 256), bool)
    if event == 1:
        out[8:48] = screen(0xE800, 64)[8:48]
    elif event == 2:
        out[8:] = screen(0xD000, 128)[8:]
    else:
        rows = np.unpackbits(np.frombuffer(bytes(orig.MEM[0xDA00:0xE000]), np.uint8)).reshape(48, 256).astype(bool)
        out[32:64], out[64:80] = rows[16:], rows[:16]
    if event != 3:
        out[:, :8] = out[:, 248:] = False
    return out


class Paper:
    """A picture and its palette, which grows with the ramps."""
    def __init__(self, event):
        self.ink = plain(event)
        self.at = np.zeros((128, 256), np.uint8)
        self.colours = []
        b = 1 - self.ink.astype(float)
        soft = near(b, 1).mean(0)
        wide = near(soft, 1).mean(0)
        same = sum((np.roll(self.ink, s, a) != self.ink).astype(int) for s, a in ((1, 0), (-1, 0), (1, 1), (-1, 1)))
        dots = near((same >= 3).astype(float)).mean(0) > .3
        self.dots = dots
        self.light = np.where(dots, wide, .45 * b + .55 * soft)     # 0 dark to 1 light

    def ramp(self, colours):
        self.colours += colours
        return np.arange(SCENE + len(self.colours) - len(colours), SCENE + len(self.colours), dtype=np.uint8)

    def fill(self, where, colours, light=None):
        r = self.ramp(colours)
        v = np.clip(self.light if light is None else light, 0, .999)
        self.at[where] = r[(v * len(r)).astype(int)][where]

    def save(self, event):
        assert len(self.colours) <= SCENE_COLOURS, len(self.colours)
        all_ = COMMON + self.colours + [(0, 0, 0)] * (256 - len(COMMON) - len(self.colours))
        all_[227] = (7, 0, 7)
        im = Image.fromarray(self.at)
        im.putpalette([v for c in all_ for v in rgb(c)])
        im.save(os.path.join(ROOT, 'art', 'scene-%d.png' % event))


Y = np.arange(128)[:, None] * np.ones((1, 256), int)
X = np.arange(256)[None, :] * np.ones((128, 1), int)


def sky_of(ink, top, bottom):
    """The paper that hangs together with the top lines."""
    a = ink.copy()
    a[bottom:] = True
    a[:top] = True
    a[:, :8] = a[:, 248:] = True
    a = np.pad(a, 1, constant_values=True)
    out = np.zeros_like(a)
    out[top + 1, :] = ~a[top + 1, :]
    while True:
        n = out.copy()
        n[1:] |= out[:-1]
        n[:-1] |= out[1:]
        n[:, 1:] |= out[:, :-1]
        n[:, :-1] |= out[:, 1:]
        n &= ~a
        if (n == out).all():
            return out[1:-1, 1:-1]
        out = n


def floor(paper, first, tones, seed):
    """Sand and stones, larger towards the front. It repeats after 256 pixels."""
    r = np.random.RandomState(seed)
    ramp = paper.ramp(tones)
    v = np.zeros((80, 256))
    for y in range(80):
        depth = max(0, y + 48 - first) / (128 - first)
        v[y] = 1.6 + 1.3 * depth
        for _ in range(int(7 - 3 * depth)):             # long low waves of sand
            x, n = r.randint(256), int(r.randint(8, 22) * (.6 + 2.4 * depth))
            v[y, (x + np.arange(n)) % 256] += r.choice([-.55, .5])
    for _ in range(46):                                 # stones with a shadow
        y = first - 48 + int((79 - first + 48) * r.rand() ** .8) & ~1      # its shadow moves with it
        depth = (y + 48 - first) / (128 - first)
        x, n = r.randint(256), 1 + int(3 * depth + r.rand())
        v[y, (x + np.arange(n)) % 256] = 4.4
        if y < 79:
            v[y + 1, (x + np.arange(n + 1)) % 256] = 0
    v[:max(0, first - 48)] = 0
    out = ramp[np.clip(np.round(v), 0, len(tones) - 1).astype(int)]
    paper.at[first:] = out[first - 48:]


def desert():
    p = Paper(1)
    sky = sky_of(p.ink, 8, 48)
    band = (Y >= 8) & (Y < 48)
    p.fill(sky, [(1, 3, 6), (2, 4, 7), (3, 5, 7), (4, 6, 7), (5, 6, 7), (6, 7, 7), (7, 7, 6)], (Y - 8) / 34)
    land = band & ~sky
    # the far range is a pattern of dots right under the sky
    far = land & p.dots & (near(near(near(sky).any(0) & p.dots).any(0) & p.dots).any(0))
    for _ in range(14):
        far = land & p.dots & near(far).any(0)
    far &= Y < 40
    p.fill(far, [(3, 3, 5), (3, 4, 6), (4, 5, 6), (5, 5, 7)], (Y - 16) / 24)
    p.fill(land & ~far & (Y < 40), [(1, 0, 2), (2, 1, 3), (3, 1, 3), (4, 2, 3), (5, 3, 3), (6, 4, 3), (7, 5, 4)])
    p.fill(land & (Y >= 40), [(2, 0, 1), (3, 1, 1), (4, 2, 1), (5, 3, 1), (6, 4, 2), (7, 5, 2)])
    floor(p, 48, [(5, 3, 1), (6, 4, 1), (6, 5, 2), (7, 5, 2), (7, 6, 3)], 7)
    p.at[:8] = p.at[8]
    p.save(1)


def bridge():
    p = Paper(2)
    colours = np.frombuffer(bytes(orig.MEM[0xE800:0xEA00]), np.uint8).reshape(16, 32).repeat(8, 0).repeat(8, 1)
    green = (colours == 0x20) | (colours == 0x60)
    white = (colours == 0x78) | (colours == 0x38)
    everything = Y >= 8
    # the water, with long quiet glints, darker towards the front
    r = np.random.RandomState(3)
    v = (Y - 16) / 112 * .7
    for y in range(20, 128):
        for _ in range(3):
            x, n = r.randint(256), r.randint(5, 10 + y // 5)
            v[y, (x + np.arange(n)) % 256] -= .1
    p.fill(everything, [(4, 7, 7), (3, 6, 7), (3, 6, 6), (2, 5, 6), (1, 5, 6), (1, 4, 5), (0, 4, 5), (0, 3, 5)], v)
    sky = (Y < 17) & (X >= 150) & ~p.ink
    sky &= sky_of(p.ink, 8, 17)
    p.fill(sky, [(6, 7, 7), (7, 7, 6), (7, 7, 5)], (Y - 8) / 9)
    ink = near(p.ink).sum(0) >= 1
    # the far mountains and what the water shows of them
    p.fill((Y < 17) & white & ink & ~sky, [(1, 1, 3), (2, 2, 4), (3, 3, 5), (4, 5, 6), (6, 6, 7), (7, 7, 7)])
    p.fill((Y < 17) & (X >= 166) & p.ink, [(2, 2, 4)])
    p.fill((Y >= 17) & (Y < 70) & ~green & (p.ink | (p.dots & (p.light < .7))), [(0, 2, 3), (0, 2, 4), (0, 3, 4), (1, 4, 5)])
    leaves = [(0, 1, 0), (0, 2, 0), (1, 3, 0), (1, 4, 0), (2, 5, 1), (4, 6, 2)]
    p.fill((Y < 60) & green & ink, leaves)
    tree = (Y >= 30) & (Y < 41) & (X >= 208) & p.ink
    p.fill(tree, [(0, 2, 1), (1, 3, 1)], (41 - Y) / 11)
    # the near banks: grass, then rock
    near_bank = (Y >= 70) & ((X < 44) | (X >= 196))
    grass = near_bank & green
    paper_out = sky_of(p.ink, 60, 128)                  # the open water between the banks
    p.fill(grass & ~paper_out, [(0, 1, 0), (0, 2, 0), (1, 3, 0), (2, 4, 0), (3, 5, 1), (4, 6, 1), (5, 7, 2)])
    paper_out |= (colours == 0x28) & ~p.ink            # and below the bridge
    p.fill(near_bank & ~green & ~paper_out, [(1, 1, 1), (2, 2, 2), (3, 2, 2), (4, 3, 3), (5, 5, 4), (6, 6, 5)])
    # the bridge is a trunk with a flat top
    trunk = (Y >= 88) & (Y < 96) & (X >= 40) & (X < 200)
    grain = np.array([.95, .8, .75, .55, .4, .3, .15, 0] * 16)[:, None] + np.where(np.random.RandomState(5).rand(128, 256) < .16, .16, 0)
    p.fill(trunk, [(1, 0, 0), (2, 1, 0), (3, 1, 0), (4, 2, 0), (5, 3, 1), (6, 4, 2), (7, 5, 3)], np.clip(grain, 0, .99))
    shadow = (Y >= 116) & (Y < 125) & (X >= 30) & (X < 208) & p.ink
    p.fill(shadow, [(0, 1, 3), (0, 2, 4)], (Y - 114) / 12)
    p.at[:8] = p.at[8]
    p.save(2)


def temple():
    p = Paper(3)
    band = (Y >= 32) & (Y < 80)
    a = p.ink.copy()
    a[:32] = False
    a = np.hstack([a[:, 128:], a, a[:, :128]])          # the band goes round
    out = np.zeros_like(a)
    out[0] = True
    while True:
        n = out.copy()
        n[1:] |= out[:-1]
        n[:-1] |= out[1:]
        n[:, 1:] |= out[:, :-1]
        n[:, :-1] |= out[:, 1:]
        n &= ~a & (np.arange(128)[:, None] < 62)
        if (n == out).all():
            break
        out = n
    sky = out[:, 128:384]
    p.fill(sky | (Y < 32), [(1, 3, 6), (2, 4, 7), (3, 5, 7), (4, 6, 7), (5, 7, 7), (6, 7, 7), (7, 7, 7)], (Y - 8) / 50)
    floor(p, 64, [(4, 3, 2), (5, 4, 2), (6, 5, 3), (7, 5, 3), (7, 6, 4)], 11)
    land = band & ~sky & (Y < 56)
    p.fill(land, [(1, 1, 3), (1, 2, 3), (2, 2, 4), (3, 3, 5), (4, 4, 6), (6, 6, 7), (7, 7, 7)])
    foot = band & ~sky & (Y >= 56) & (Y < 70)
    # the plain starts where no ink is any more
    under = np.cumsum(p.ink[::-1], 0)[::-1] > 0
    p.fill(foot & under, [(1, 2, 0), (1, 3, 1), (2, 4, 1), (3, 4, 1), (4, 5, 2), (6, 6, 3)])
    left = np.interp(np.arange(128), [56, 70], [116, 72])[:, None]
    right = np.interp(np.arange(128), [56, 70], [162, 206])[:, None]
    steps = (Y >= 56) & (Y < 70) & (X >= left) & (X <= right)
    p.fill(steps, [(3, 2, 2), (4, 3, 2), (5, 4, 3), (6, 5, 4), (7, 6, 5), (7, 7, 6)])
    palace = band & ~sky & (Y < 56) & (X >= 107) & (X < 170)
    roof = palace & (((Y < 39) | ((Y >= 43) & (Y < 47))))
    p.fill(palace, [(1, 0, 0), (2, 0, 0), (4, 0, 0), (5, 1, 0), (6, 2, 1), (7, 5, 2)])
    p.fill(roof, [(2, 1, 0), (4, 2, 0), (5, 3, 0), (6, 4, 0), (7, 5, 1), (7, 7, 3)])
    p.save(3)


def loading():
    """The frame and the panel have the common colours. The words inside have those of a scene."""
    data = orig.FILES[0][447:447 + 6912]
    ink, ground = np.zeros((192, 256), bool), np.zeros((192, 256), int)
    for y in range(192):
        a = (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2
        ink[y] = np.unpackbits(np.frombuffer(data[a:a + 32], np.uint8)).astype(bool)
        ground[y] = np.frombuffer(data[6144 + (y >> 3) * 32:6176 + (y >> 3) * 32], np.uint8).repeat(8)
    y, x = np.mgrid[0:192, 0:256]
    colour = ground & 7
    out = np.zeros((192, 256), np.uint8)
    p = np.pad(ink, 1)
    up, down = ~p[:-2, 1:-1], ~p[2:, 1:-1]
    # gold: a bright upper edge and a dark lower one
    step = 4 + 2 * up.astype(int) - 2 * down.astype(int) + np.where((x + y) % 37 < 3, 1, 0)
    gold = ink & (colour == 6)
    out[gold] = (GOLD + np.clip(step, 0, 7))[gold]
    out[ink & (colour == 7) & (y >= 160)] = HERO_ON
    out[gold & (y >= 160) & ((x < 88) | (x > 152))] = FOE_ON
    # the tiger: stripes stay black, the fur is lighter at the top and to the left
    head = (y >= 144) & (x >= 92) & (x < 148)
    lit = near(ink.astype(float)).mean(0)
    v = np.clip(np.round(3.6 - (y - 166) / 14 - (x - 120) / 22 + (lit - .4) * 3), 1, 6).astype(int)
    out[head & ink] = (TIGER + v)[head & ink]
    # letters: each line has its colour
    letters = ink & (y >= 144) & (y < 160) & ((colour == 3) | (colour == 4))
    out[letters] = (PINK + np.clip((y - 144) // 2, 0, 7))[letters]
    for ramp, c in ((RED, 2), (GREEN, 4)):
        for cx in ((24, 176) if c == 2 else (72, 224)):
            r = np.hypot(x - cx + .5, y - 175.5)
            disc = r < 8.6
            tone = np.clip(np.round(2.6 - (y - 175) / 5 - (x - cx) / 8), 1, 4)
            tone = np.where(ink, np.clip(tone + 1, 0, 5), np.clip(tone - 2, 0, 5))
            out[disc] = (ramp + tone).astype(np.uint8)[disc]
    # the words inside the frame
    inside = (y >= 16) & (y < 124) & (x >= 10) & (x < 246) & ink
    words = [(2, 6, 7), (3, 7, 7), (6, 7, 7), (7, 7, 7), (7, 7, 4), (7, 6, 1), (7, 5, 0), (6, 3, 0)]
    out[inside] = (SCENE + np.clip((y % 16) // 2, 0, 7))[inside]
    out[inside & (y >= 60)] = (SCENE + 2 + (y % 8) // 2)[inside & (y >= 60)]
    colours = COMMON + words + [(0, 0, 0)] * (256 - 72)
    colours[227] = (7, 0, 7)
    im = Image.fromarray(out)
    im.putpalette([v for c in colours for v in rgb(c)])
    os.makedirs(os.path.join(ROOT, 'art', 'loading'), exist_ok=True)
    im.save(os.path.join(ROOT, 'art', 'loading', 'screen.png'))


if __name__ == '__main__':
    for name in sys.argv[1:] or ['desert', 'bridge', 'temple', 'loading']:
        globals()[name]()
