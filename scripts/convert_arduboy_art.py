#!/usr/bin/env python3
"""Makes the first colour PNGs in art/ from the Arduboy's black and white ones.

    python3 scripts/convert_arduboy_art.py [--force] [name ...]

Every picture fxdata/images.txt names (original/images/<path>) becomes
art/<path>, the same size and frame layout, indexed in the game's 16 colours
(scripts/palette.py; index 15, magenta, is see-through).

The Arduboy art is one bit: each picture's white and black become two colours
chosen for what it is (RULES below). Stone (tiles, doors, floors) also has its
dithered patches turned into a mid tone. These are only a start: repaint the
PNGs in art/ freely.

A PNG already in art/ is never overwritten unless it is named on the command
line (its path in art/, or just its file name) or --force is given.
"""

import re
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import PAL, CLEAR  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "original" / "images"
ART = ROOT / "art"
IMAGES_TXT = ROOT / "fxdata" / "images.txt"

BLACK, WHITE, NIGHT, DEEP, STONE, LIGHT, BROWN, SAND, CREAM, ORANGE, YELLOW, RED, GREEN, BLUE, PURPLE = range(15)

# (pattern on the path in original/images, white, black, rule). First match wins.
RULES = [
    (r"^tiles_dungeon_torch", LIGHT, NIGHT, "torch"),
    (r"^tiles_dungeon|^tiles/", LIGHT, NIGHT, "stone"),
    (r"^items/(CollapsedTile|CollapsingTiles|FloorButtons|DecorativeDoor|ExitDoors|Gates)", LIGHT, NIGHT, "stone"),
    (r"^items/Mirrors", LIGHT, NIGHT, "mirror"),
    (r"^items/Torches", YELLOW, ORANGE, None),
    (r"^items/Blades", WHITE, NIGHT, None),
    (r"^items/Spikes", WHITE, NIGHT, None),
    (r"^items/Potions_Small", RED, NIGHT, "potion"),
    (r"^items/Potions_Large", ORANGE, NIGHT, "potion"),
    (r"^items/Potions_Poison", GREEN, NIGHT, "potion"),
    (r"^items/Potions_Float", BLUE, NIGHT, "potion"),
    (r"^items/sword", WHITE, NIGHT, None),
    (r"^items/Skeleton", LIGHT, NIGHT, None),
    (r"^hud/Menu", CREAM, NIGHT, None),
    (r"^hud/Health", RED, BLACK, None),
    (r"^hud/Float", BLUE, BLACK, None),
    (r"^hud/Flash", YELLOW, ORANGE, None),
    (r"^hud/HUD_Background", STONE, BLACK, None),
    (r"^hud/", WHITE, BLACK, None),
    (r"^Prince_", WHITE, BLACK, None),
    (r"^Enemy_", SAND, BLACK, None),
    (r"^Skeleton_", LIGHT, BLACK, None),
    (r"^Mirror_", STONE, BLACK, None),
    (r"^Princess", CREAM, BLACK, None),
    (r"^Hearts", RED, BLACK, None),
    (r"^Jaffar", PURPLE, BLACK, None),
    (r"^Mouse", LIGHT, BLACK, None),
    (r"^HourGlasses", SAND, BLACK, None),
    (r"^title/Title_(PoP|PoA)", YELLOW, BLACK, None),
    (r"^title/Title_Cursor", YELLOW, BLACK, None),
    (r"^title/", CREAM, BLACK, None),
    (r"^falling/", CREAM, BLACK, None),
    (r"^invaders/(Enemies|Barrier)", GREEN, BLACK, None),
    (r"^invaders/Levels", CREAM, BLACK, None),
    (r"^invaders/", WHITE, BLACK, None),
    (r"", WHITE, BLACK, None),
]


def frame_size(name, w, h):
    """The frame size and spacing in a name such as Prince_Left_36x36_0.png (fxdata-build.py's rule)."""
    parts = Path(name).stem.split("_")
    for i in range(len(parts) - 1, 0, -1):
        m = re.fullmatch(r"(\d+)x(\d+)", parts[i])
        if m:
            spacing = int(parts[i + 1]) if i < len(parts) - 1 and parts[i + 1].isdigit() else 0
            return int(m.group(1)), int(m.group(2)), spacing
    return w, h, 0


def convert(rel):
    im = Image.open(SRC / rel).convert("RGBA")
    w, h = im.size
    px = im.load()
    white, black, rule = next((r[1], r[2], r[3]) for r in RULES if re.search(r[0], rel))
    fw, fh, sp = frame_size(rel, w, h)

    # Each pixel: None (see-through), True (white) or False (black), as
    # fxdata-build.py reads them: see-through if alpha <= 64, else white if green > 64.
    bits = [[None if px[x, y][3] <= 64 else px[x, y][1] > 64 for x in range(w)] for y in range(h)]

    def frame_origin(x, y):
        fx = sp + ((x - sp) // (fw + sp)) * (fw + sp) if fw + sp else 0
        fy = sp + ((y - sp) // (fh + sp)) * (fh + sp) if fh + sp else 0
        return fx, fy

    def in_frame(x, y, fx, fy):
        return fx <= x < fx + fw and fy <= y < fy + fh and 0 <= x < w and 0 <= y < h

    def dithered(x, y):
        """A pixel of a 50% checker: its known 4-neighbours all differ from it."""
        v = bits[y][x]
        fx, fy = frame_origin(x, y)
        known = differ = 0
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if in_frame(nx, ny, fx, fy) and bits[ny][nx] is not None:
                known += 1
                differ += bits[ny][nx] != v
        return known >= 3 and differ == known

    out = Image.new("P", (w, h), CLEAR)
    flat = []
    for c in PAL:
        flat += list(c)
    out.putpalette(flat)
    o = out.load()

    for y in range(h):
        for x in range(w):
            b = bits[y][x]
            if b is None:
                continue
            c = white if b else black
            fx, fy = frame_origin(x, y)
            ry = y - fy
            if rule in ("stone", "torch", "mirror") and dithered(x, y):
                c = BLUE if rule == "mirror" else STONE
            if rule == "torch" and b and ry < 13:
                c = YELLOW if ry < 10 else ORANGE
            elif rule == "torch" and b and ry < 18:
                c = SAND
            if rule == "potion" and b and ry < 6:
                c = LIGHT                       # the neck and stopper: glass
            o[x, y] = c
    return out


def wanted():
    """The pictures fxdata/images.txt names, as paths in original/images."""
    names = re.findall(r'"\.\./images/([^"]+)"', IMAGES_TXT.read_text())
    return [n for n in names if (SRC / n).exists()]


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    force = "--force" in sys.argv
    made = kept = 0
    for rel in wanted():
        dst = ART / rel
        named = rel in args or Path(rel).name in args
        if dst.exists() and not (force or named):
            kept += 1
            continue
        if args and not named and not force:
            continue
        dst.parent.mkdir(parents=True, exist_ok=True)
        convert(rel).save(dst, transparency=CLEAR)
        made += 1
    print(f"art/: {made} made, {kept} already there (kept)")


if __name__ == "__main__":
    main()
