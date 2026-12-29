"""The original tapes: memory as the running game has it, and the place of each byte."""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
NAMES = ['Way Of The Tiger - Tape %s.tzx' % n for n in ('1 - Side 1', '1 - Side 2', '2 - Side 1', '2 - Side 2')]

# (file, offset of the data, length, address)
MASTER = [(1, 447, 6912, 0x4000), (1, 7366, 512, 0xFE00), (1, 7885, 728, 0x6000),
          (1, 8620, 1024, 0x5BF4), (1, 9651, 251, 0xBB3E)]
EVENTS = [[(2, 252, 23358, 0x6000), (2, 23631, 17344, 0xBC40)],
          [(3, 251, 23358, 0x6000), (3, 23630, 17344, 0xBC40)],
          [(4, 260, 23358, 0x6000), (4, 23639, 17344, 0xBC40)]]

FILES = [open(os.path.join(ROOT, 'original', n), 'rb').read() for n in NAMES]
MEM = bytearray(65536)          # memory
SRC = [None] * 65536            # (file, offset) of each byte of it


def put(pieces):
    for file, offset, length, address in pieces:
        MEM[address:address + length] = FILES[file - 1][offset:offset + length]
        SRC[address:address + length] = [(file, offset + n) for n in range(length)]


def use(event):
    """event 0: the master program alone. 1 to 3: with that event loaded."""
    MEM[:] = bytes(65536)
    SRC[:] = [None] * 65536
    put(MASTER)
    if event:
        put(EVENTS[event - 1])
    os.makedirs(OUT, exist_ok=True)
