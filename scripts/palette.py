"""Prince of Arabia's colours on CHGame, shared by the art scripts.

The game draws in 16 colours. Index 15 is never drawn: it is the see-through
colour, shown as magenta (255, 0, 255) in the PNGs. Keep this list in step
with Palettes::Game in src/platform/Palette.h (scripts/make_data.py writes
that file from it).
"""

PAL = [
    (0, 0, 0),          #  0 black
    (255, 255, 255),    #  1 white
    (22, 26, 50),       #  2 night: the dungeon's dark
    (58, 70, 108),      #  3 deep stone
    (112, 128, 164),    #  4 stone
    (176, 190, 214),    #  5 light stone
    (112, 70, 38),      #  6 brown
    (214, 170, 108),    #  7 sand
    (252, 232, 172),    #  8 cream
    (246, 136, 24),     #  9 orange
    (252, 218, 64),     # 10 yellow
    (204, 36, 48),      # 11 red
    (44, 170, 76),      # 12 green
    (72, 150, 248),     # 13 blue
    (152, 76, 184),     # 14 purple
    (255, 0, 255),      # 15 clear (never drawn)
]

NAMES = ["Black", "White", "Night", "DeepStone", "Stone", "LightStone", "Brown", "Sand", "Cream",
         "Orange", "Yellow", "Red", "Green", "Blue", "Purple", "Clear"]

CLEAR = 15

# The Press Play On Tape splash's own colours (Regicide for CHGame's: Scrambler's,
# from Dark Trails). Only the pictures in art/splash use them.
SPLASH_PAL = [(0, 0, 0), (255, 255, 255), (0, 0, 255), (37, 155, 255), (251, 0, 61), (253, 146, 9),
              (255, 255, 10), (15, 119, 64)] + [(0, 0, 0)] * 7 + [(255, 0, 255)]


def rgb444(c):
    r, g, b = c
    return ((r * 15 + 127) // 255) << 8 | ((g * 15 + 127) // 255) << 4 | ((b * 15 + 127) // 255)
