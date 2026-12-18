#!/bin/sh
# Plays Prince of Arabia on this computer (not the board): an autopilot from
# the splash, through the title, into the game and through every level,
# saving a frame of each new screen to scripts/host_test/shots/*.ppm (and
# .png, 2x, if python3 has Pillow). It reads sdcard/POA.DAT as the card.
#
#     sh scripts/host_test/run.sh [frames]        (from anywhere)
#
# inc/ and host.cpp stand in for CHGame, CHGfx and CHSd, enough to see the
# layout. (UBSan only: AddressSanitizer does not run on every Mac.)
set -e
cd "$(dirname "$0")"
ROOT=../..
rm -rf shots build/card_empty build/card_folder; mkdir -p shots build/card_empty build/card_folder/SDCARD
ln -s "$(cd ../../sdcard && pwd)/POA.DAT" build/card_folder/SDCARD/POA.DAT
{
  for t in "$ROOT/PrinceOfArabia_CH.ino" $(ls "$ROOT"/*.ino | grep -v '/PrinceOfArabia_CH.ino$' | sort); do
    echo "#line 1 \"$t\""; cat "$t"; echo
  done
} > build/sketch.cpp
clang++ -std=c++17 -O1 -g -fsanitize=undefined -fno-sanitize-recover=undefined -Wno-everything -DHOST_TEST -DPOA_START_SKIPS_LEVEL $HOSTFLAGS -fpermissive \
    -Iinc -Ibuild -I$ROOT main.cpp host.cpp $(find $ROOT/src -name '*.cpp') -o build/poa_host
./build/poa_host "${1:-40000}"
python3 -c "
import glob
from PIL import Image
for p in glob.glob('shots/*.ppm'): Image.open(p).resize((256, 256), Image.NEAREST).save(p[:-4] + '.png')
" 2>/dev/null || true
