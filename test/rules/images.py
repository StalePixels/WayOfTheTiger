"""Writes the memory of the master program and of each event to build/test/images."""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'map'))
import orig

folder = os.path.join(orig.ROOT, 'build', 'test', 'images')
os.makedirs(folder, exist_ok=True)
for event in range(4):
    orig.use(event)
    with open(os.path.join(folder, 'event%d.bin' % event if event else 'master.bin'), 'wb') as f:
        f.write(orig.MEM)
