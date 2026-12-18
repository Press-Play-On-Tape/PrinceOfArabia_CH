#!/usr/bin/env python3
"""Makes docs/cart.png, the game's picture in CHGame's visual menu (128 x 128):
the title screen (scripts/host_test/shots/Title_1.ppm, made by the host
test): the logo above the palace, without the menu's row.

    sh scripts/host_test/run.sh && python3 scripts/make_cart.py

The menu allows 11 colours besides its own four (#FFF4D6, #808080, #000000,
#D62020: the SDK's spec/card.md), so the game's black, cream, stone and red
become those; if there are still more than 11, the least used become the
nearest of the rest. Run it again after changing the art, or paint
docs/cart.png by hand instead (and stop running this).
"""
import sys
from collections import Counter
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
from palette import PAL  # noqa: E402

SHOTS = ROOT / "scripts" / "host_test" / "shots"
MENU_Y = 120            # the title's menu row: TitleMenuY 64 - 24 + 80 (CHPlatform.h, fxdata.txt)


def as_shown(c):
    """A palette colour as the shots have it (RGB565, widened as main.cpp does)."""
    r, g, b = c
    r5, g6, b5 = r >> 3, g >> 2, b >> 3
    return (r5 * 255 // 31, g6 * 255 // 63, b5 * 255 // 31)


BLACK, CREAM, STONE, RED = 0, 8, 4, 11
TO_MENU = {as_shown(PAL[BLACK]): (0, 0, 0), as_shown(PAL[CREAM]): (255, 244, 214),
           as_shown(PAL[STONE]): (128, 128, 128), as_shown(PAL[RED]): (214, 32, 32)}
MENU = set(TO_MENU.values())


def nearest(p, colours):
    return min(colours, key=lambda c: sum((a - b) ** 2 for a, b in zip(p, c)))


def main():
    title = Image.open(SHOTS / "Title_1.ppm").convert("RGB")
    cart = Image.new("RGB", (128, 128), (0, 0, 0))
    cart.paste(title.crop((0, 0, 128, MENU_Y)), (0, 0))                 # not the menu's words

    cart.putdata([TO_MENU.get(p, p) for p in cart.getdata()])

    # Too many colours: the least used become the nearest of the rest, until 11 are left.
    while True:
        counts = Counter(p for p in cart.getdata() if p not in MENU)
        if len(counts) <= 11:
            break
        rare = min(counts, key=counts.get)
        into = nearest(rare, [c for c in set(cart.getdata()) if c != rare])
        print(f"  merged {rare} ({counts[rare]} px) into {into}")
        cart.putdata([into if p == rare else p for p in cart.getdata()])

    (ROOT / "docs").mkdir(exist_ok=True)
    cart.save(ROOT / "docs" / "cart.png")
    print(f"docs/cart.png: {len(set(cart.getdata()) - MENU)} colours of its own")


if __name__ == "__main__":
    main()
