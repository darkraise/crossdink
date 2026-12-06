#!/usr/bin/env python3
"""Write the six fixture covers at the three cover sizes.

    python test/dink/dataset/make_covers.py --tokens src/dink/ui/DinkTokens.h \
        --out test/dink/fixtures/covers

Each file is `cover-<0..5>-<tile|hero|sleep>.g4`: width and height as 16-bit
little-endian, then one row after another, 4 bits per pixel, the left pixel in
the high nibble, each row starting on a byte. Level 0 is white, 15 the darkest.

Every cover is drawn again at each size from the same proportions, with integer
arithmetic only, so the files are the same on every machine. Run it by hand
after a cover-size token changes and commit what it writes.
"""

import argparse
import re
import sys
from pathlib import Path

SIZES = (
    ("tile", "kCoverTileWidth", "kCoverTileHeight"),
    ("hero", "kCoverHeroWidth", "kCoverHeroHeight"),
    ("sleep", "kCoverSleepWidth", "kCoverSleepHeight"),
)

# 5x7 capitals, one string per row.
GLYPHS = {
    "A": ("01110", "10001", "10001", "11111", "10001", "10001", "10001"),
    "B": ("11110", "10001", "10001", "11110", "10001", "10001", "11110"),
    "C": ("01111", "10000", "10000", "10000", "10000", "10000", "01111"),
    "D": ("11110", "10001", "10001", "10001", "10001", "10001", "11110"),
    "E": ("11111", "10000", "10000", "11110", "10000", "10000", "11111"),
    "F": ("11111", "10000", "10000", "11110", "10000", "10000", "10000"),
}
GLYPH_COLUMNS = 5
GLYPH_ROWS = 7

# paper, ink, accent, pattern
COVERS = (
    ("A", 2, 15, 9, "bands"),
    ("B", 13, 0, 6, "hatch"),
    ("C", 5, 15, 11, "plain"),
    ("D", 15, 1, 8, "bands"),
    ("E", 0, 14, 5, "hatch"),
    ("F", 8, 0, 15, "plain"),
)

DARKEST = 15


def read_tokens(path):
    text = Path(path).read_text(encoding="utf-8")
    values = {}
    for _, width_name, height_name in SIZES:
        for name in (width_name, height_name):
            match = re.search(r"\b%s\s*=\s*(\d+)\s*;" % re.escape(name), text)
            if match is None:
                raise SystemExit("make_covers: %s has no token %s" % (path, name))
            values[name] = int(match.group(1))
    return values


def fill(levels, width, height, left, top, right, bottom, level):
    for y in range(max(top, 0), min(bottom, height)):
        row = y * width
        for x in range(max(left, 0), min(right, width)):
            levels[row + x] = level


def draw_cover(index, width, height):
    letter, paper, ink, accent, pattern = COVERS[index]
    levels = [paper] * (width * height)

    if pattern == "bands":
        # Bands that step a few levels down the cover.
        step = 1 if paper < 8 else -1
        for y in range(height):
            level = paper + step * (y * 8 // height) // 2
            for x in range(width):
                levels[y * width + x] = level
    elif pattern == "hatch":
        pitch = max(width // 12, 2)
        shade = paper + 2 if paper < 8 else paper - 2
        for y in range(height // 2, height):
            for x in range(width):
                if ((x + y) // pitch) % 2 == 0:
                    levels[y * width + x] = shade

    # The spine, half way between paper and ink.
    fill(levels, width, height, 0, 0, width // 24, height, (paper + ink) // 2)

    # A frame, the way a plain typographic jacket has one.
    margin = width // 12
    stroke = max(width // 72, 1)
    fill(levels, width, height, margin, margin, width - margin, margin + stroke, ink)
    fill(levels, width, height, margin, height - margin - stroke, width - margin, height - margin, ink)
    fill(levels, width, height, margin, margin, margin + stroke, height - margin, ink)
    fill(levels, width, height, width - margin - stroke, margin, width - margin, height - margin, ink)

    # The monogram: half the cover wide, in the upper part.
    cell = width // (2 * GLYPH_COLUMNS)
    glyph_left = (width - cell * GLYPH_COLUMNS) // 2
    glyph_top = height // 6
    for row, bits in enumerate(GLYPHS[letter]):
        for column, bit in enumerate(bits):
            if bit == "1":
                fill(levels, width, height, glyph_left + column * cell, glyph_top + row * cell,
                     glyph_left + (column + 1) * cell, glyph_top + (row + 1) * cell, ink)

    # Three lines standing for the title and the author.
    bar = max(height // 48, 2)
    bar_top = height * 2 // 3
    for line, share in enumerate((60, 45, 30)):
        bar_width = width * share // 100
        left = (width - bar_width) // 2
        top = bar_top + line * bar * 3
        fill(levels, width, height, left, top, left + bar_width, top + bar, accent if line else ink)

    return [min(max(level, 0), DARKEST) for level in levels]


def encode(width, height, levels):
    data = bytearray()
    data += bytes((width & 0xFF, width >> 8, height & 0xFF, height >> 8))
    for y in range(height):
        row = levels[y * width:(y + 1) * width]
        if width % 2:
            row = row + [0]
        for x in range(0, len(row), 2):
            data.append((row[x] << 4) | row[x + 1])
    return bytes(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--tokens", required=True)
    parser.add_argument("--out", required=True)
    args = parser.parse_args()

    tokens = read_tokens(args.tokens)
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    for index in range(len(COVERS)):
        for name, width_name, height_name in SIZES:
            width = tokens[width_name]
            height = tokens[height_name]
            path = out / ("cover-%d-%s.g4" % (index, name))
            path.write_bytes(encode(width, height, draw_cover(index, width, height)))
            print("make_covers: %s %dx%d" % (path.as_posix(), width, height))
    return 0


if __name__ == "__main__":
    sys.exit(main())
