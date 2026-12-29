#!/usr/bin/env python3
"""Compares the sounds with the original's, from the writes to the speaker and the AY. It
needs no sound card. The variables are those of test/next/next.py.

The original runs event 1 with the same keys. The number of changes of the speaker and the
time of all sounds must be the same within 5%: the noise is made of the first bytes of the
ROM, and the Next has other ones there. The notes at the start must have the same tones."""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(HERE, '..', 'next')]
import next as run
import rules

NAME, PASSES = 'mash1-1', 300


def sounds(changes, gap=9000):
    """[(changes, T-states)] of each sound."""
    out, first, last, n = [], None, None, 0
    for t in changes:
        if last is None or t - last > gap:
            if n:
                out.append((n, last - first, first))
            first, n = t, 0
        last, n = t, n + 1
    return out + [(n, last - first, first)]


def main():
    event, keys, pokes, _, flags = rules.plans()[NAME]
    text = subprocess.run([os.path.join(rules.OUT, 'original'), os.environ['WOTT_ROM'], os.path.join(rules.OUT, 'images'), str(event), keys, pokes, str(PASSES),
                           flags + 's', os.path.join(rules.OUT, 'sound.r')], capture_output=True, text=True).stdout.splitlines()
    start = next(i for i, l in enumerate(text) if l[0] == 'P')
    theirs = [int(l.split()[1]) for l in text[start:] if l[0] == 'O']
    log, where = run.look('sound', event, keys, pokes, PASSES, flags + 's')
    lines = open(log).read().splitlines()
    begin = next(i for i, l in enumerate(lines) if l[0] == 'P')
    ours, level = [], 0
    for l in lines[begin:]:
        if l[0] == 'O':
            v, t = re.match(r'O (\d+) time=(\d+)', l).groups()
            if (int(v) ^ level) & 16:
                ours.append(int(t))
                level = int(v)
    a, b = sounds(theirs), sounds(ours)
    print('%d sounds, the original has %d' % (len(b), len(a)))
    print('changes %d, the original has %d. Together %.3f s, the original has %.3f s' % (len(ours), len(theirs), sum(s[1] for s in b) / 3.5e6, sum(s[1] for s in a) / 3.5e6))
    bad = abs(len(ours) - len(theirs)) > len(theirs) * .05 or abs(sum(s[1] for s in b) / sum(s[1] for s in a) - 1) > .05
    # the notes: half waves of the original, and the AY's tones
    notes, before = [], [int(l.split()[1]) for l in text[:start] if l[0] == 'O']
    for i, (x, y) in enumerate(zip(before, before[1:])):
        if notes and abs(notes[-1][0] - (y - x)) < 40:
            notes[-1][1] += 1
        elif y - x < 20000:
            notes.append([y - x, 1])
    notes = [3.5e6 / (2 * h) for h, n in notes if n > 12]
    regs, tones = {}, []
    for l in lines[:begin]:
        m = re.match(r'A (\d+) (\d+) ', l)
        if m:
            r, v = map(int, m.groups())
            regs[r] = v
            if r == 8 and v:
                tones.append(1.75e6 / 16 / (regs[0] | regs[1] << 8))
    print('%d notes, the original has %d' % (len(tones), len(notes)))
    for n, (x, y) in enumerate(zip(tones, notes)):
        if abs(x / y - 1) > .03:
            print('  note %d: %.0f Hz, the original has %.0f Hz' % (n, x, y))
            bad = True
    bad |= len(tones) != len(notes)
    print('DIFFERENT' if bad else 'the same')
    return bad


if __name__ == '__main__':
    sys.exit(main())
