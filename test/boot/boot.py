#!/usr/bin/env python3
"""The start-up in the pinesy harness, with no sound.

usage: boot.py             beside the originals: Layer 2 must have the loading screen
       boot.py missing     without them and without a WiFi module: the program must stop and say so
       boot.py download    without them, at real speed: the program must download them
"""
import os
import subprocess
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
SIDES = ['1 - Side 1', '1 - Side 2', '2 - Side 1', '2 - Side 2']


def main():
    harness = os.environ.get('WOTT_HARNESS') or sys.exit('WOTT_HARNESS is missing: the folder of pinesy-harness')
    nex = os.path.join(ROOT, 'build', os.environ.get('WOTT_BUILD', 'release'), 'WayOfTheTiger.nex')
    os.makedirs(OUT, exist_ok=True)
    way = (sys.argv[1:] or ['card'])[0]
    lines = ['put %s /wott/wott.nex' % nex, 'autostart .cd "/wott"']
    if way == 'card':
        for n, s in enumerate(SIDES):
            plain = os.path.join(OUT, 'side%d.tzx' % (n + 1))   # the harness takes no name with a space
            with open(os.path.join(ROOT, 'original', 'Way Of The Tiger - Tape %s.tzx' % s), 'rb') as f, open(plain, 'wb') as g:
                g.write(f.read())
            lines += ['put %s /wott/side%d.tzx' % (plain, n + 1), 'autostart MOVE "side%d.tzx" TO "Way Of The Tiger - Tape %s.tzx"' % (n + 1, s)]
    lines += ['autostart .nexload wott.nex']
    if way == 'download':
        lines += ['live cdn.nextbestnetwork.com', 'seconds 62', 'timeout 150', 'snap 20 40 60', 'layer2 61 loading']
    else:
        # without the originals the program would download them: then there is no WiFi module
        lines += ['no-network', 'mame -nothrottle' + (' -rs232_esp null_modem' if way == 'missing' else ''), 'seconds 22', 'timeout 100', 'snap 20', 'layer2 19.5 loading']
    scenario = os.path.join(OUT, 'boot-%s.scn' % way)
    with open(scenario, 'w') as f:
        f.write('\n'.join(lines) + '\n')
    out = subprocess.run([sys.executable, os.path.join(harness, 'run.py'), scenario], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True).stdout
    where = [s.split(None, 2)[2] for s in out.split('\n') if s.startswith('run dir')]
    if not where:
        sys.exit(out)
    with open(os.path.join(where[0], 'dump-loading-ram.bin'), 'rb') as f:
        ram = f.read()[:49152]
    want = Image.open(os.path.join(ROOT, 'art', 'loading', 'screen.png')).tobytes()
    # the panel is there from the loading screen on. The words above it change after some seconds
    first = 0 if way == 'card' else 130 * 256
    wrong = sum(a != b for a, b in zip(ram[first:], want[first:]))
    ok = wrong > 3000 if way == 'missing' else not wrong
    print('%s: %s, %d pixels differ from the loading screen. %s' % (way, 'right' if ok else 'WRONG', wrong, where[0]))
    sys.exit(not ok)


if __name__ == '__main__':
    main()
