"""The colours of Layer 2, for the painters, tools/pack_game.py and the program.

Indexes 0 to 63 are the frame, the panel and the texts, in every scene. Each event gives
its own colours to 64 to 223. 227 is clear."""

BLACK = 0
GOLD = 1                        # 8 steps, from dark to light
TIGER = 9                       # 7 steps
PINK = 16                       # the letters: 8 steps from the top to the bottom
RED = 24                        # a dial: 6 steps
GREEN = 30
FOE_ON, FOE_OFF, HERO_ON, HERO_OFF = 36, 37, 38, 39
TEXT = 40                       # 8 lines of a letter, from the top
PICK = 48                       # the same on a chosen line, dark on PICK_BACK
PICK_BACK = 56
SCENE = 64
SCENE_COLOURS = 160

COMMON = [(0, 0, 0),
          (1, 1, 0), (2, 1, 0), (3, 2, 0), (4, 3, 0), (5, 4, 1), (6, 5, 1), (7, 6, 2), (7, 7, 5),
          (1, 0, 0), (2, 1, 0), (4, 2, 0), (5, 3, 0), (6, 4, 1), (7, 5, 2), (7, 6, 4),
          (7, 3, 6), (7, 2, 5), (6, 1, 5), (5, 1, 5), (3, 5, 2), (2, 6, 1), (1, 5, 1), (0, 4, 1),
          (1, 0, 0), (2, 0, 0), (4, 0, 0), (5, 1, 0), (6, 2, 1), (7, 4, 3),
          (0, 1, 0), (0, 2, 0), (0, 3, 1), (1, 4, 1), (2, 6, 2), (5, 7, 4),
          (7, 6, 1), (2, 1, 0), (7, 7, 7), (1, 1, 2),
          (7, 7, 7), (7, 7, 7), (7, 7, 5), (7, 7, 3), (7, 6, 2), (7, 5, 1), (7, 5, 0), (6, 4, 0),
          (1, 0, 0), (1, 0, 0), (1, 0, 0), (2, 0, 0), (2, 0, 0), (2, 1, 0), (2, 1, 0), (3, 1, 0), (7, 6, 2)]
COMMON += [(0, 0, 0)] * (64 - len(COMMON))


def rgb(c):
    return tuple(v * 255 // 7 for v in c)
