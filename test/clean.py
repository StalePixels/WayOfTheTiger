#!/usr/bin/env python3
"""Looks for bytes of the original in every file that git would take, and in the NEX.

usage: clean.py [NEX ...]

A run of 12 bytes with at least 6 different values that is in the original too is an error.
The name of the game may be there. So may the ROM's BEEPER routine, which the original has a
copy of: z88dk's library has it too."""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig

RUN = 12
known = {}
for f, o, n, _ in orig.MASTER + sum(orig.EVENTS, []):
    d = orig.FILES[f - 1][o:o + n]
    for i in range(len(d) - RUN):
        k = d[i:i + RUN]
        if len(set(k)) >= 6:
            known.setdefault(k, (f, o + i))
ALLOWED = (b'The Way of the Tige', orig.FILES[1][16743:16800])
names = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard'], cwd=ROOT, capture_output=True, text=True).stdout.splitlines()
bad = 0
for name in [os.path.join(ROOT, n) for n in names if not n.startswith('lib/')] + sys.argv[1:]:
    if not os.path.isfile(name):
        continue
    with open(name, 'rb') as f:
        d = f.read()
    hits, i = [], 0
    while i < len(d) - RUN:
        if d[i:i + RUN] in known:
            n = RUN
            f, o = known[d[i:i + RUN]]
            while i + n < len(d) and o + n < len(orig.FILES[f - 1]) and d[i + n] == orig.FILES[f - 1][o + n]:
                n += 1
            if not any(d[i:i + n] in a or a in d[i:i + n] for a in ALLOWED):
                hits.append((i, n, f, o))
            i += n
        else:
            i += 1
    for i, n, f, o in hits:
        print('%s: %d bytes at %d are those of file %d at %d: %r' % (os.path.relpath(name, ROOT), n, i, f, o, d[i:i + min(n, 24)]))
    bad += len(hits)
print('%d files, %s' % (len(names) + len(sys.argv) - 1, '%d places with bytes of the original' % bad if bad else 'nothing of the original'))
sys.exit(bad != 0)
