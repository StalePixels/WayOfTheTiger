#!/usr/bin/env python3
"""The frame rate and the pace.

usage: work.py [-60] [NAME ...]

For each plan: in how many frames of the display the picture changed, the longest time
without a change that no sound explains, and for event 1 the time of all passes beside the
original's own time. The variables are those of next.py."""
import os
import re
import subprocess
import sys

import next as run
import rules

FRAME = 3500000 / 50


def main():
    sixty = '-60' in sys.argv
    for name in [a for a in sys.argv[1:] if a != '-60'] or ['mash1-3', 'long2-1', 'mash3-2']:
        event, keys, pokes, passes, flags = rules.plans()[name]
        passes = min(passes, 260)
        log, where = run.look('work-' + name, event, keys, pokes, passes, flags + ('6' if sixty else ''), probe='work.lua')
        ends = [int(l.split('time=')[1]) for l in open(log) if l[0] == 'Q']
        quiet, before = {}, ''
        for l in open(log):
            if l[0] == 'P':
                s = dict(i.split('=') for i in l.split()[2:])
                quiet[int(l.split()[1])] = s['hits'] == '0000' and s['tone'] == 'ff' and s['gentle'] == '00' and s['clash'] == '00' and s['state'] == before
                before = s['state']
        work = [l.split()[1:] for l in open(log + '.work')]
        work = [(float(t) * 3500000, int(s), int(v)) for t, s, v in work]
        inside = [(t, s, v) for t, s, v in work if ends[0] < t < ends[-1]]
        # only frames of passes with no sound: the game stands still for a sound
        calm, gaps, gap, p = [], [], 0, 0
        for t, s, v in inside:
            while p + 1 < len(ends) and ends[p + 1] < t:
                p += 1
            if quiet.get(p + 1) and quiet.get(p + 2):
                calm.append(s)
                gap = 0 if s else gap + 1
                gaps.append(gap)
            else:
                gap = 0
        lines = [v for _, s, v in inside if s and v]
        text = '%s: the picture changes in %.1f%% of %d quiet frames, at most %d without' % (name, 100 * sum(calm) / max(1, len(calm)), len(calm), max(gaps or [0]))
        if lines:
            # line 48 of the scene is on the display about 8.7 ms after the interrupt at 50 Hz
            text += '; the moving lines are copied within %.1f ms' % (max(lines) / 1000)
        if event == 1:
            out = subprocess.run([os.path.join(rules.OUT, 'original'), os.environ['WOTT_ROM'], os.path.join(rules.OUT, 'images'), '1', keys, pokes, str(passes), flags,
                                  os.path.join(rules.OUT, 'work.r')], capture_output=True, text=True).stdout
            t = [int(re.search(r'time=(\d+)', l).group(1)) for l in out.splitlines() if l[0] == 'P']
            text += '; %.1f%% of the original\'s time' % (100 * (ends[-1] - ends[0]) / (t[-1] - t[0]))
        print(text)


if __name__ == '__main__':
    main()
