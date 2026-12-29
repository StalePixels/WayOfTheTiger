#!/usr/bin/env python3
"""The game on the Next beside the rules on this computer.

usage: next.py [-60] [NAME ...]

Runs the NEX in the pinesy harness with plans of test/rules/rules.py. The rules on this
computer get the same keys, changes of memory and values of the R register. They must have the
same state and the same pictures in each pass. Then it shows the time of a pass beside the
time that the original needs for the same pictures.

WOTT_HARNESS is the folder of pinesy-harness, WOTT_BUILD is release (default) or debug, and
WOTT_ROM is needed for rules.py, which must have run before."""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [os.path.join(ROOT, 'test', 'rules'), os.path.join(ROOT, 'tools', 'map')]
import rules  # noqa: E402
import orig  # noqa: E402
import shapes  # noqa: E402

NAMES = ['mash1-3', 'mash1-2', 'long2-1', 'mash3-2', 'mash3-7', 'mash2-0']
SIZES = {'uint8_t': 1, 'int8_t': 1, 'uint16_t': 2, 'int16_t': 2}


def fields():
    """The place of each field of game_t: the compiler of the Next leaves no holes."""
    with open(os.path.join(ROOT, 'src', 'rules', 'rules.h')) as f:
        body = re.sub(r'/\*.*?\*/', '', f.read(), flags=re.S).split('typedef struct {')[1].split('}')[0]
    at, out = 0, []
    for kind, names in re.findall(r'(\w+) ([^;]+);', body):
        for n in names.split(','):
            name, count = re.match(r'\s*(\w+)(?:\[(\d+)\])?', n).groups()
            out.append('%s %d %d;' % (name, at, SIZES[kind]))
            at += SIZES[kind] * int(count or 1)
    return ''.join(out)


def look(name, event, keys='', pokes='', passes=300, flags='', seconds=90, shots='', state='', lines=(), probe='next.lua'):
    log = os.path.join(rules.OUT, 'next-%s.log' % name)
    for f in (log, log + '.r'):
        if os.path.exists(f):
            os.remove(f)
    env = dict(os.environ, WOTT_LOG=log, WOTT_FIELDS=fields(), WOTT_EVENT=str(event), WOTT_KEYS=keys, WOTT_POKES=pokes, WOTT_PASSES=str(passes),
               WOTT_FLAGS=flags, WOTT_SHOTS=shots, WOTT_NEXT=HERE, WOTT_STATE=state)
    where = subprocess.run([os.path.join(HERE, 'look.sh'), 'next-' + name, str(seconds), os.path.join(HERE, probe), *lines], env=env,
                           stdout=subprocess.PIPE, text=True).stdout.strip()
    return log, where


def run(name, sixty):
    event, keys, pokes, passes, flags = rules.plans()[name]
    passes = min(passes, 260)
    # the changes that come before the first pass are not possible here
    log, where = look(name, event, keys, pokes, passes, flags + ('6' if sixty else ''))
    lines = open(log).read().splitlines() if os.path.exists(log) else []
    ours = [l for l in lines if l[0] in 'DP']
    if not ours:
        return '%s: the event did not start. %s' % (name, where)
    host = subprocess.run([os.path.join(rules.OUT, 'host'), os.path.join(rules.OUT, 'images'), str(event), keys, pokes, str(passes), flags, log + '.r'],
                          capture_output=True, text=True).stdout.splitlines()
    clean = lambda l: re.sub(r' (time|tiles|res)=\w+', '', l) if l[0] == 'P' else ' '.join(l.split()[3:])
    a, b = [clean(l) for l in ours], [clean(l) for l in host if l[0] in 'DP']
    for n, (x, y) in enumerate(zip(a, b)):
        if x != y:
            at = max([int(l.split()[1]) for l in ours[:n] if l[0] == 'P'] or [0])
            text = [' %s, rules %s' % (i, j) for i, j in zip(x.split(), y.split()) if i != j]
            return '%s: DIFFERENT after pass %d:%s' % (name, at, ';'.join(text[:8]))
    times = [int(re.search(r'time=(\d+)', l).group(1)) for l in lines if l[0] == 'P']
    most = max(int(re.search(r'tiles=(\d+)', l).group(1)) for l in lines if l[0] == 'Q')
    return '%s: equal, %d passes, %.0f T-states a pass, at most %d tiles' % (name, len(times), (times[-1] - times[0]) / max(1, len(times) - 1), most)


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if a != '-60']
    with ThreadPoolExecutor(2) as pool:         # each run is an emulator
        results = list(pool.map(lambda n: run(n, '-60' in sys.argv), args or NAMES))
    print('\n'.join(results))
    sys.exit(any(': equal' not in r for r in results))
