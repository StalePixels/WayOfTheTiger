#!/usr/bin/env python3
"""Compares src/rules with the original's code: the same keys give the same state and the same
pictures in every pass.

usage: rules.py [NAME ...]    WOTT_ROM in the shell is the ROM of the 48K Spectrum, a file."""
import concurrent.futures
import os
import random
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
KEYS = {'q': (2, 0), 'w': (2, 1), 'e': (2, 2), 'a': (1, 0), 'd': (1, 2), 'z': (0, 1), 'x': (0, 2), 'c': (0, 3), 'f': (7, 1)}


def mash(seed, passes, hold=(2, 14)):
    """Random keys: a direction, often with the button, each for some passes."""
    r, at, out = random.Random(seed), 3, []
    while at < passes:
        n = r.randint(*hold)
        for k in [r.choice('qweadzxc  ')] + ['f'] * (r.random() < .6):
            if k != ' ':
                out.append('%d %d %d %d;' % (at, at + n, *KEYS[k]))
        at += n + r.randint(0, 3)
    return ''.join(out)


def plans():
    """name: (event, keys, pokes, passes, flags)."""
    out = {}
    for event in (1, 2, 3):
        out['demo%d' % event] = (event, '', '', 1500, 'd')
        out['idle%d' % event] = (event, '', '', 900, '')
        for n in range(12):
            strong = ''.join('%d %d 64;' % (p, a) for p in range(20, 2500, 40) for a in (0x5B00, 0x5B01)) if n & 1 else ''
            weak = ''.join('%d 1 1;' % p for p in range(60, 2500, 90)) if n & 2 else ''
            seed = '1 2 %d;' % (n * 41 + 7)
            out['mash%d-%d' % (event, n)] = (event, mash(event * 100 + n, 2500, (2, 14) if n < 8 else (12, 40)), seed + strong + weak, 2500, 'w' if n & 1 else '')
        r, at, keys = random.Random(event), 3, ''       # the joystick: any of its values
        while at < 1500:
            n = r.randint(2, 14)
            keys += '%d %d 8 %d;' % (at, at + n, r.choice([0, 1, 2, 4, 5, 6, 8, 9, 10]) | 16 * (r.random() < .5))
            at += n + r.randint(0, 3)
        out['stick%d' % event] = (event, keys, '', 1500, 'wj')
    for n in range(12):
        keep = ''.join('%d 3 0;%d 23297 64;' % (p, p) for p in range(1, 1800))      # he never falls off the bridge
        weak = ''.join('%d 1 1;' % p for p in range(60, 1800, 90)) if n & 1 else ''
        out['long2-%d' % n] = (2, mash(900 + n, 1800, (2, 14) if n < 8 else (12, 40)), '1 2 %d;' % (n * 19 + 3) + keep + weak, 1800, 'w')
    return out


def run(name, plan, rom):
    event, keys, pokes, passes, flags = plan
    r = os.path.join(OUT, name + '.r')
    a = subprocess.run([os.path.join(OUT, 'original'), rom, os.path.join(OUT, 'images'), str(event), keys, pokes, str(passes), flags + 'f', r],
                       capture_output=True, text=True, timeout=300).stdout
    b = subprocess.run([os.path.join(OUT, 'host'), os.path.join(OUT, 'images'), str(event), keys, pokes, str(passes), flags, r],
                       capture_output=True, text=True, timeout=60).stdout
    for x, t in (('original', a), ('ours', b)):
        with open(os.path.join(OUT, '%s-%s.log' % (name, x)), 'w') as f:
            f.write(t)
    clean = lambda t: [re.sub(r' (time|res|pan)=\w+', '', l).replace('END a=4', 'END a=3') for l in t.splitlines() if l[0] in 'PDE']
    a, b = clean(a), clean(b)
    kills = max([int(m) for m in re.findall(r'kills=(\d+)', '\n'.join(a))] or [0])
    at = 0
    for n, (x, y) in enumerate(zip(a, b)):
        if x != y:
            text = ['%s: DIFFERENT after pass %d of %s' % (name, at, passes)]
            if x[0] == y[0] == 'P':
                text += ['  %s, ours %s' % (i, j) for i, j in zip(x.split(), y.split()) if i != j]
            else:
                text += ['  original: ' + x, '  ours:     ' + y]
            return 0, '\n'.join(text)
        if x[0] == 'P':
            at = int(x.split()[1])
    same = len(a) == len(b)
    return same, '%s: %s, %d passes, %d enemies, %s' % (name, 'same' if same else 'ONE ENDS EARLIER', at, kills, a[-1] if a[-1][0] == 'E' else 'goes on')


if __name__ == '__main__':
    rom = os.environ.get('WOTT_ROM') or sys.exit('WOTT_ROM is not set: the ROM of the 48K Spectrum, a file')
    os.makedirs(OUT, exist_ok=True)
    subprocess.run([sys.executable, '-B', os.path.join(HERE, 'images.py')], check=True)
    src = os.path.join(ROOT, 'src')
    rules = [os.path.join(src, 'rules', f) for f in sorted(os.listdir(os.path.join(src, 'rules'))) if f.endswith('.c') and f != 'entry.c']
    subprocess.run(['cc', '-O2', '-Wall', '-o', os.path.join(OUT, 'original'), os.path.join(HERE, 'original.c')], check=True)
    subprocess.run(['cc', '-O2', '-Wall', '-Wextra', '-DHOST', '-I' + src, '-I' + HERE, '-o', os.path.join(OUT, 'host'), os.path.join(HERE, 'host.c')] + rules, check=True)
    todo = {k: v for k, v in plans().items() if not sys.argv[1:] or any(k.startswith(a) for a in sys.argv[1:])}
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for ok, text in pool.map(lambda k: run(k, todo[k], rom), todo):
            print(text)
            bad += not ok
    print('%d of %d are the same' % (len(todo) - bad, len(todo)))
    sys.exit(bad != 0)
