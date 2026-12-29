"""Pictures of the original that are maps of 8x8 cells: where they are, and how to read one.

A set has the columns and rows of a picture, the address of its maps, the address of its
tiles, and the address of a table with one byte for each picture: the high byte that the
tiles start later. A map goes down each column. Cell 0 is empty, cell n is tile n - 1."""
from orig import MEM

# event: name -> (columns, rows, maps, tiles, table or 0)
SETS = {
    1: {'player': (5, 6, 0xD790, 0x6000, 0xA832), 'type2': (5, 6, 0xD51A, 0x7910, 0), 'type3': (5, 6, 0xD42A, 0x7EC8, 0),
        'type4': (5, 6, 0xD13C, 0x8068, 0), 'type5': (5, 6, 0xCDF4, 0x87D0, 0), 'type6': (5, 6, 0xCD04, 0x8ED0, 0),
        'type7': (5, 6, 0xCB06, 0x9058, 0), 'type8': (5, 6, 0xCA8E, 0x96E8, 0), 'type9': (5, 6, 0xCA16, 0xC856, 0),
        'thing': (5, 6, 0xF800, 0xF000, 0), 'live': (5, 6, 0xBEEE, 0xC056, 0)},
    2: {'player': (6, 7, 0x9400, 0x8000, 0xA9A2), 'type2': (6, 7, 0xBC40, 0x6000, 0xB315), 'type3': (6, 7, 0xC27C, 0x7330, 0xB43E),
        'thing': (6, 7, 0xF6F2, 0xF000, 0), 'splash': (6, 7, 0x9B0E, 0xCDC8, 0)},
    3: {'player': (6, 7, 0x9400, 0x8000, 0xACDD), 'type2': (6, 7, 0xBC40, 0x6000, 0xB55B), 'type3': (6, 7, 0xC1AA, 0x7000, 0xB5E4),
        'thing': (6, 7, 0xF854, 0xF000, 0), 'front': (6, 7, 0xF800, 0xF000, 0), 'bird': (6, 7, 0xCAC0, 0xC6C0, 0)},
}


def cells(event, name, n):
    """[(column, row, address of the tile)] of picture n."""
    cols, rows, maps, tiles, table = SETS[event][name]
    if table:
        tiles += MEM[table + n] << 8
    at = maps + n * cols * rows
    return [(c, r, (tiles + (MEM[(at + c * rows + r) & 65535] - 1) * 8) & 65535)
            for c in range(cols) for r in range(rows) if MEM[(at + c * rows + r) & 65535]]


def rows_of(event, name, n):
    """The picture as rows of 0 and 1."""
    cols, rows = SETS[event][name][:2]
    out = [[0] * (cols * 8) for _ in range(rows * 8)]
    for c, r, at in cells(event, name, n):
        for y in range(8):
            for x in range(8):
                out[r * 8 + y][c * 8 + x] = MEM[at + y & 65535] >> 7 - x & 1
    return out
