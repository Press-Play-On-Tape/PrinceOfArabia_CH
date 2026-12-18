#!/usr/bin/env python3
"""Builds Prince of Arabia's SD card file for CHGame from fxdata/ and art/.

    python3 scripts/make_data.py            (from anywhere)

On the Arduboy, the game's levels, movement tables, cut scenes, tunes and
pictures were on the FX flash chip, built from fxdata/fxdata.txt by
Mr.Blinky's fxdata-build.py. Here the same script is read the same way
(this is a port of that tool's parser), with three changes:

- Pictures (image_t) come from art/ (art/<path> for "../images/<path>"), in
  16 colours, in the format below instead of the Arduboy's one bit.
- Tunes (fxdata/sounds.txt) are turned from ArduboyTones' frequency and
  duration pairs into CHGame melodies: MIDI notes and lengths.
- Everything is in sdcard/POA.DAT, after a 512-byte header block.

It writes:

- sdcard/POA.DAT, the file that goes in the root of the SD card;
- fxdata/fxdata.h, where everything is in it (FX addresses are offsets
  in the file), with the pictures' sizes, as fxdata-build.py wrote it;
- src/platform/Palette.h, the colours (scripts/palette.py) for the game;
- art/sheet.png, every picture's frames at 2x, to look at.

Colours: a PNG may be indexed in the game's palette (what
scripts/convert_arduboy_art.py writes) or RGB(A): RGB(A) colours go to the
nearest palette colour; see-through pixels, or magenta, are clear. Pictures in
art/splash use the splash's own colours (SPLASH_PAL).

The file (src/platform/FXData.cpp reads it):

- Block 0: "POA1", a signature of the rest (u32, the game refuses a file
  from another build), the data's size (u32).
- From byte 512: the FX data, multi-byte numbers big-endian as on the FX chip.
- A picture: u16 frames, u8 width, u8 height (little-endian), then the file
  offset (u32 LE) of each frame's record. A record: x and y of its first
  non-clear pixel in the frame, its width and height (u8 each), format
  (0 empty, 2 or 4 bits a pixel), two bytes of colours (2 bits a pixel: the
  four colours, a nibble each, low first), the bytes in a row; then its rows.
  A pixel's bits are low first. Colour 15 is clear.
- A tune: u8 notes, u8 milliseconds per length unit, u8 1 if it repeats,
  u8 0, then (MIDI note, length) pairs; note 0 is a rest.
"""

import math
import os
import re
import sys
import zlib
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import PAL, SPLASH_PAL, CLEAR, NAMES  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
FXDATA = ROOT / "fxdata" / "fxdata.txt"
ART = ROOT / "art"
DAT = ROOT / "sdcard" / "POA.DAT"
HEADER = ROOT / "fxdata" / "fxdata.h"
PALETTE_H = ROOT / "src" / "platform" / "Palette.h"
TUNES_H = ROOT / "src" / "platform" / "Tunes.h"
TABLES_H = ROOT / "src" / "platform" / "Tables.h"

# The tables the game reads every frame (the prince's and guards' stances),
# from the first label up to the second: kept in flash too, so they are not
# read from the card each frame (src/platform/FXData.cpp).
FLASH_TABLES = ("StanceToImageXRefFX", "Title_Main_Game_PoP_Frame_NC")   # the tables, up to the first title frame list
SHEET = ART / "sheet.png"

DATA_START = 512

CONSTANTS = {
    "dbmNormal": 0x00, "dbmOverwrite": 0x00, "dbmWhite": 0x01, "dbmReverse": 0x08, "dbmBlack": 0x0D, "dbmInvert": 0x02,
    "dbmMasked": 0x10, "dbmMasked_dbmWhite": 0x11, "dbmMasked_dbmReverse": 0x18, "dbmMasked_dbmBlack": 0x1D,
    "dbmMasked_dbmInvert": 0x12,
    "dbmNormal_end": 0x40, "dbmOverwrite_end": 0x40, "dbmWhite_end": 0x41, "dbmReverse_end": 0x48,
    "dbmBlack_end": 0x4D, "dbmInvert_end": 0x42,
    "dbmMasked_end": 0x50, "dbmMasked_dbmWhite_end": 0x51, "dbmMasked_dbmReverse_end": 0x58,
    "dbmMasked_dbmBlack_end": 0x5D, "dbmMasked_dbmInvert_end": 0x52,
    "dbmNormal_last": 0x80, "dbmOverwrite_last": 0x80, "dbmWhite_last": 0x81, "dbmReverse_last": 0x88,
    "dbmBlack_last": 0x8D, "dbmInvert_last": 0x82,
    "dbmMasked_last": 0x90, "dbmMasked_dbmWhite_last": 0x91, "dbmMasked_dbmReverse_last": 0x98,
    "dbmMasked_dbmBlack_last": 0x9D, "dbmMasked_dbmInvert_last": 0x92,
}


# -----------------------------------------------------------------------------
#  Pictures

def frame_size(name, w, h):
    """FILENAME_[WxH]_[S].png: the frame size and the spacing around frames."""
    parts = Path(name).stem.split("_")
    for i in range(len(parts) - 1, 0, -1):
        m = re.fullmatch(r"(\d+)x(\d+)", parts[i])
        if m:
            spacing = int(parts[i + 1]) if i < len(parts) - 1 and parts[i + 1].isnumeric() else 0
            return int(m.group(1)), int(m.group(2)), spacing
    return 0, 0, 0


def load_png(path):
    pal = SPLASH_PAL if path.parent.name == "splash" else PAL
    im = Image.open(path)
    if im.mode == "P":
        p = im.getpalette() or []
        if len(p) >= 45 and [tuple(p[i * 3:i * 3 + 3]) for i in range(15)] == pal[:15]:
            return [[im.getpixel((x, y)) & 15 for x in range(im.width)] for y in range(im.height)], im.width, im.height
    im = im.convert("RGBA")
    cache = {}

    def colour(p):
        if p not in cache:
            # The nearest of all 16, so a near-magenta (an editor's colour management
            # can turn #FF00FF into #FB00FF) is still clear.
            cache[p] = CLEAR if p[3] < 128 else min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(p[:3], pal[i])))
        return cache[p]
    return [[colour(im.getpixel((x, y))) for x in range(im.width)] for y in range(im.height)], im.width, im.height


sheet_frames = []                       # (name, frame pixels) for art/sheet.png


def frame_record(px):
    """A frame's record: trimmed to its non-clear pixels, 2 or 4 bits a pixel."""
    h = len(px)
    w = len(px[0]) if h else 0
    ys = [y for y in range(h) if any(c != CLEAR for c in px[y])]
    if not ys:
        return bytes([0, 0, 0, 0, 0, 0, 0, 0])
    xs = [x for x in range(w) if any(px[y][x] != CLEAR for y in range(h))]
    x0, x1, y0, y1 = xs[0], xs[-1] + 1, ys[0], ys[-1] + 1
    fw, fh = x1 - x0, y1 - y0
    colours = sorted({px[y][x] for y in range(y0, y1) for x in range(x0, x1)})
    out = bytearray()
    if len(colours) <= 4:
        cols = colours + [CLEAR] * (4 - len(colours))
        index = {c: i for i, c in enumerate(cols)}
        row_bytes = (fw + 3) // 4
        out += bytes([x0, y0, fw, fh, 2, cols[0] | cols[1] << 4, cols[2] | cols[3] << 4, row_bytes])
        for y in range(y0, y1):
            row = bytearray(row_bytes)
            for i in range(fw):
                row[i >> 2] |= index[px[y][x0 + i]] << ((i & 3) * 2)
            out += row
    else:
        row_bytes = (fw + 1) // 2
        out += bytes([x0, y0, fw, fh, 4, 0, 0, row_bytes])
        for y in range(y0, y1):
            row = bytearray(row_bytes)
            for i in range(fw):
                row[i >> 1] |= px[y][x0 + i] << ((i & 1) * 4)
            out += row
    return bytes(out)


def image_data(filename, base, label):
    """A picture's bytes at file offset `base`, and its header lines."""
    rel = filename[len("../images/"):] if filename.startswith("../images/") else filename
    path = ART / rel
    if not path.exists():
        sys.exit(f"make_data.py: {path.relative_to(ROOT)} is missing (fxdata names {filename})")
    px, iw, ih = load_png(path)
    fw, fh, sp = frame_size(rel, iw, ih)
    if fw == 0:
        fw, fh = iw - 2 * sp, ih - 2 * sp
    hframes = (iw - sp) // (fw + sp)
    vframes = (ih - sp) // (fh + sp)
    frames = []
    fy = sp
    for v in range(vframes):
        fx = sp
        for h in range(hframes):
            f = [row[fx:fx + fw] for row in px[fy:fy + fh]]
            frames.append(f)
            sheet_frames.append((label, f))
            fx += fw + sp
        fy += fh + sp
    if fw > 255 or fh > 255 or len(frames) > 65535:
        sys.exit(f"make_data.py: {rel}: frames of {fw} x {fh} are too big")
    head = bytearray([len(frames) & 0xFF, len(frames) >> 8, fw, fh])
    body = bytearray()
    at = base + len(head) + 4 * len(frames)
    for f in frames:
        rec = frame_record(f)
        head += (at + len(body)).to_bytes(4, "little")
        body += rec
    lines = []
    if label.upper() == label:
        lines += [f"constexpr uint16_t {label}_WIDTH  = {fw};", f"constexpr uint16_t {label}HEIGHT  = {fh};"]
        if len(frames) > 1:
            lines.append(f"constexpr uint8_t  {label}_FRAMES = {len(frames)};")
    elif "_" in label:
        lines += [f"constexpr uint16_t {label}_width  = {fw};", f"constexpr uint16_t {label}_height = {fh};"]
        if len(frames) > 1:
            lines.append(f"constexpr uint8_t  {label}_frames = {len(frames)};")
    else:
        lines += [f"constexpr uint16_t {label}Width  = {fw};", f"constexpr uint16_t {label}Height = {fh};"]
        if len(frames) > 255:
            lines.append(f"constexpr uint16_t  {label}Frames = {len(frames)};")
        elif len(frames) > 1:
            lines.append(f"constexpr uint8_t  {label}Frames = {len(frames)};")
    return bytes(head + body), lines


# -----------------------------------------------------------------------------
#  Tunes: ArduboyTones' (Hz, ms) pairs, ended by TONES_END (0x8000) or
#  TONES_REPEAT (0x8001), to CHGame melodies.

TONES_END, TONES_REPEAT = 0x8000, 0x8001
max_tune = 0
tune_records = []                       # (name, record) in sounds.txt's order


def midi(hz):
    hz &= 0x7FFF                        # TONE_HIGH_VOLUME
    return 0 if hz == 0 else max(1, min(127, round(69 + 12 * math.log2(hz / 440))))


def convert_tunes(text):
    """fxdata/sounds.txt's uint16_t tone arrays, as uint8_t melody records."""
    global max_tune

    def one(m):
        global max_tune
        name, body = m.group(1), re.sub(r"//[^\n]*", "", m.group(2))
        values = [int(v, 0) for v in re.findall(r"-?\w+", body)]
        pairs, repeat = [], 0
        i = 0
        while i < len(values):
            if values[i] in (TONES_END, TONES_REPEAT):
                repeat = int(values[i] == TONES_REPEAT)
                break
            pairs.append((values[i], values[i + 1]))
            i += 2
        unit = max(1, math.ceil(max(d for _, d in pairs) / 255))
        notes = []
        for hz, ms in pairs:
            n, length = midi(hz), max(1, round(ms / unit))
            if notes and n == 0 and notes[-2] == 0 and notes[-1] + length <= 255:
                notes[-1] += length
            else:
                notes += [n, length]
        if len(notes) // 2 > 255:
            sys.exit(f"make_data.py: the tune {name} has more than 255 notes")
        record = [len(notes) // 2, unit, repeat, 0] + notes
        max_tune = max(max_tune, len(record))
        tune_records.append((name, record))
        return f"uint8_t {name}[] = {{ {', '.join(str(v) for v in record)} }};"

    return re.sub(r"const\s+uint16_t\s+(\w+)\[\]\s*=\s*\{([^}]*)\};", one, text)


# -----------------------------------------------------------------------------
#  The fxdata script, as fxdata-build.py 1.13 reads it.

SYMBOLS = {}


def build():
    data = bytearray()
    symbols = SYMBOLS
    header = []
    label = ""
    indent = ""
    blkcom = False
    namespace = False
    include = False
    t = 0
    path = str(FXDATA.parent) + os.sep

    last = [""]

    def add_label(name):
        last[0] = name
        symbols[name] = DATA_START + len(data)
        header.append(f"{indent}constexpr uint24_t {name} = 0x{DATA_START + len(data):06X};")

    def push(value, size):
        for k in range(size - 1, -1, -1):
            data.append((value >> (8 * k)) & 0xFF)

    def read_include(name):
        text = Path(path + name).read_text()
        if Path(name).name == "sounds.txt":
            text = convert_tunes(text)
        return text.splitlines(keepends=True)

    lines = FXDATA.read_text().splitlines(keepends=True)
    n = 0
    while n < len(lines):
        parts = [p for p in re.split("([ ,]|[\\\"'].*[\\\"'])", lines[n]) if p.strip() and p != ","]
        i = 0
        while i < len(parts):
            part = parts[i]
            if part[:1] == "\t":
                part = part[1:]
            if part[:1] == "{":
                part = part[1:]
            if part[-1:] == "\n":
                part = part[:-1]
            if part[-1:] == ";":
                part = part[:-1]
            if part[-1:] == "}":
                part = part[:-1]
            if part[-1:] == ";":
                part = part[:-1]
            if part[-1:] == ".":
                part = part[:-1]
            if part[-1:] == ",":
                part = part[:-1]
            if part[-2:] == "[]":
                part = part[:-2]
            if blkcom:
                p = part.find("*/", 2)
                if p >= 0:
                    part = part[p + 2:]
                    blkcom = False
            else:
                if part[:2] == "//":
                    break
                elif part[:2] == "/*":
                    p = part.find("*/", 2)
                    if p >= 0:
                        part = part[p + 2:]
                    else:
                        blkcom = True
                elif part in ("=", "const", "PROGMEM", "datasection", "savesection"):
                    pass
                elif part == "align":
                    t = 0
                elif part in ("int8_t", "uint8_t"):
                    t = 1
                elif part in ("int16_t", "uint16_t"):
                    t = 2
                elif part in ("int24_t", "uint24_t"):
                    t = 3
                elif part in ("int32_t", "uint32_t"):
                    t = 4
                elif part == "image_t":
                    t = 5
                elif part == "raw_t":
                    t = 6
                elif part in ("String", "string"):
                    t = 7
                elif part == "include":
                    include = True
                elif part == "namespace":
                    namespace = True
                elif namespace:
                    namespace = False
                    header.append(f"{indent}namespace {part}\n{indent}{{")
                    indent += "  "
                elif part == "namespace_end":
                    indent = indent[:-2]
                    header.append(f"{indent}}}\n")
                    namespace = False
                elif part[:1] in ("'", '"'):
                    q = part[:1]
                    part = part[1:part.rfind(q)]
                    if include:
                        lines[n + 1:n + 1] = read_include(part)
                        include = False
                    elif t == 1:
                        data += part.encode("utf-8").decode("unicode_escape").encode("utf-8")
                    elif t == 5:
                        b, extra = image_data(part, DATA_START + len(data), last[0])
                        data += b
                        header.extend(indent + l for l in extra)
                        header.append("")
                    elif t == 6:
                        data += Path(path + part).read_bytes()
                    elif t == 7:
                        data += part.encode("utf-8").decode("unicode_escape").encode("utf-8") + b"\x00"
                    else:
                        sys.exit(f"make_data.py: line {n}: a string where a number is wanted")
                elif part[:1].isnumeric() or (part[:1] == "-" and part[1:2].isnumeric()):
                    v = int(part, 0)
                    if t == 0:
                        a = len(data) % v
                        if a:
                            data += b"\xFF" * (v - a)
                    elif t <= 4:
                        push(v, t)
                elif part[:1].isalpha():
                    j = 0
                    while j < len(part):
                        if part[j] == "=":
                            add_label(label)
                            label = ""
                            rest = part[j + 1:]
                            parts.insert(i + 1, rest)
                            break
                        elif part[j].isalnum() or part[j] == "_":
                            label += part[j]
                        else:
                            sys.exit(f"make_data.py: line {n}: bad label {label}")
                        j += 1
                    if label and i < len(parts) - 1 and parts[i + 1][:1] == "=":
                        add_label(label)
                        label = ""
                    if label and label in CONSTANTS:
                        push(CONSTANTS[label], t)
                        label = ""
                    if label and label in symbols:
                        push(symbols[label], t)
                        label = ""
                    if label:
                        sys.exit(f"make_data.py: line {n}: undefined symbol {label}")
                elif part:
                    sys.exit(f"make_data.py: cannot read {part!r} in {parts}")
            i += 1
        n += 1
    return data, header


def rgb565(c):
    r, g, b = c
    return (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)


def write_palette():
    def table(name, cols, note):
        vals = ", ".join(f"0x{rgb565(c):04X}" for c in cols)
        return f"    // {note}\n    static const uint16_t {name}[16] = {{ {vals} }};\n"
    inverted = [(255 - r, 255 - g, 255 - b) for r, g, b in PAL]
    names = "\n".join(f"        constexpr uint8_t {n} = {i};" for i, n in enumerate(NAMES))
    PALETTE_H.write_text(
        "#pragma once\n\n"
        "// GENERATED by scripts/make_data.py from scripts/palette.py: do not edit.\n\n"
        "#include <stdint.h>\n\n"
        "namespace Palettes {\n\n"
        + table("Game", PAL, "The game's colours (RGB565). 15 is clear: never drawn.")
        + table("Inverted", inverted, "The same, inverted: the Arduboy's invert() flash.")
        + table("Splash", SPLASH_PAL, "The splash screen's own colours (Regicide for CHGame's).")
        + "\n    namespace Colour {\n" + names + "\n    }\n\n}\n")


def write_sheet():
    scale, pad, width = 2, 2, 512
    x = y = 0
    row_h = 0
    places = []
    for name, f in sheet_frames:
        h = len(f)
        w = len(f[0]) if h else 0
        if x + w * scale > width:
            x, y, row_h = 0, y + row_h + pad, 0
        places.append((x, y, f))
        x += w * scale + pad
        row_h = max(row_h, h * scale)
    im = Image.new("RGB", (width, y + row_h), (60, 60, 60))
    for x0, y0, f in places:
        for fy, row in enumerate(f):
            for fx, c in enumerate(row):
                if c != CLEAR:
                    for k in range(scale * scale):
                        im.putpixel((x0 + fx * scale + k % scale, y0 + fy * scale + k // scale), PAL[c])
    im.save(SHEET)


def write_tunes(data, symbols):
    """src/platform/Tunes.h: the tunes' records (the DAT's bytes, from the
    first to the end of the last), so they play from flash, not from a copy
    in RAM (src/platform/ArduboyTonesFX.cpp)."""
    places = sorted((symbols[name], len(record)) for name, record in tune_records)
    first = places[0][0]
    end = max(a + n for a, n in places)
    body = data[first - DATA_START:end - DATA_START]
    rows = ",\n".join("        " + ", ".join(str(b) for b in body[i:i + 24]) for i in range(0, len(body), 24))
    TUNES_H.write_text(
        "#pragma once\n\n"
        "// GENERATED by scripts/make_data.py from fxdata/sounds.txt: do not edit.\n"
        "// The tunes' melody records, as they are in sdcard/POA.DAT from Tunes::First.\n\n"
        "#include <stdint.h>\n\n"
        "namespace Tunes {\n\n"
        f"    constexpr uint32_t First = 0x{first:06X};\n"
        f"    constexpr uint16_t Size = {len(body)};\n\n"
        "    static const uint8_t Bytes[Size] = {\n" + rows + "\n    };\n\n}\n")


def write_tables(data, symbols):
    first, end = symbols[FLASH_TABLES[0]], symbols[FLASH_TABLES[1]]
    body = data[first - DATA_START:end - DATA_START]
    rows = ",\n".join("        " + ", ".join(str(b) for b in body[i:i + 24]) for i in range(0, len(body), 24))
    TABLES_H.write_text(
        "#pragma once\n\n"
        "// GENERATED by scripts/make_data.py from fxdata/fxdata.txt: do not edit.\n"
        f"// sdcard/POA.DAT's bytes from {FLASH_TABLES[0]} up to {FLASH_TABLES[1]}: the tables\n"
        "// the game reads every frame, kept in flash (src/platform/FXData.cpp).\n\n"
        "#include <stdint.h>\n\n"
        "namespace Tables {\n\n"
        f"    constexpr uint32_t First = 0x{first:06X};\n"
        f"    constexpr uint16_t Size = {len(body)};\n\n"
        "    static const uint8_t Bytes[Size] = {\n" + rows + "\n    };\n\n}\n")


def main():
    data, header = build()
    signature = zlib.crc32(data) & 0xFFFFFFFF
    block0 = bytearray(DATA_START)
    block0[0:4] = b"POA1"
    block0[4:8] = signature.to_bytes(4, "little")
    block0[8:12] = len(data).to_bytes(4, "little")
    DAT.parent.mkdir(parents=True, exist_ok=True)
    DAT.write_bytes(bytes(block0) + bytes(data))

    with open(HEADER, "w") as f:
        f.write("#pragma once\n\n")
        f.write("/**** FX data header GENERATED by scripts/make_data.py from fxdata/fxdata.txt and art/: do not edit ****/\n\n")
        f.write("// Addresses are offsets in sdcard/POA.DAT (uint24_t: src/platform/ArduboyFX.h).\n\n")
        f.write("constexpr uint16_t FX_DATA_PAGE  = 0x0000;\n")
        f.write("constexpr uint16_t FX_SAVE_PAGE  = 0x0000;\n")
        f.write(f"constexpr uint24_t FX_DATA_BYTES = {len(data)};\n")
        f.write(f"constexpr uint32_t FX_DATA_SIGNATURE = 0x{signature:08X};\n")
        f.write(f"constexpr uint16_t FX_TUNE_BYTES = {max_tune};      // the longest tune's record\n\n")
        for line in header:
            f.write(line + "\n")

    PALETTE_H.parent.mkdir(parents=True, exist_ok=True)
    write_palette()
    write_tunes(data, SYMBOLS)
    write_tables(data, SYMBOLS)
    write_sheet()
    print(f"sdcard/POA.DAT: {len(data) + DATA_START} bytes ({len(sheet_frames)} picture frames), signature {signature:08X}")


if __name__ == "__main__":
    main()
