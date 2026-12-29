#!/usr/bin/env python3
"""The whole program: menu, texts and events, from the start to the last text.

usage: whole.py [win lose leave demo]

win kills each enemy at once, so the three events end and the last text comes. The variables
are those of next.py. The screens of the texts are in the folder of the run."""
import os
import subprocess
import sys

import next as run
import rules

WANT = {'win': ['plays 1', 'result 255', 'plays 2', 'result 255', 'plays 3', 'result 255'], 'lose': ['plays 1', 'result 0'],
        'leave': ['plays 1', 'result 1'], 'demo': ['plays 1', 'result 1', 'plays 1 demo', 'result 3']}
SECONDS = {'win': 240, 'lose': 50, 'leave': 45, 'demo': 170}

bad = 0
for way in sys.argv[1:] or list(WANT):
    log = os.path.join(rules.OUT, 'whole-%s.log' % way)
    if os.path.exists(log):
        os.remove(log)
    env = dict(os.environ, WOTT_LOG=log, WOTT_FIELDS=run.fields(), WOTT_WAY=way)
    where = subprocess.run([os.path.join(run.HERE, 'look.sh'), 'whole-' + way, str(SECONDS[way]), os.path.join(run.HERE, 'whole.lua')], env=env,
                           stdout=subprocess.PIPE, text=True).stdout.strip()
    got = [l.split(' ', 1)[1].split(' kills')[0] for l in open(log) if 'kills=' in l][1:] if os.path.exists(log) else []
    ok = got[:len(WANT[way])] == WANT[way]
    bad += not ok
    print('%s: %s: %s. %s' % (way, 'right' if ok else 'WRONG', ', '.join(got), where))
sys.exit(bad)
