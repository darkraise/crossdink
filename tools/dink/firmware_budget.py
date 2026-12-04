#!/usr/bin/env python3
"""Compare a firmware image's size with the recorded baseline.

Exit 0 when the image grew by at most --limit bytes, 1 when it grew by more,
2 when a file cannot be read.
"""

import argparse
import os
import sys


def main() -> int:
    arguments = argparse.ArgumentParser(description=__doc__)
    arguments.add_argument("--baseline", required=True, help="a file whose single line is the baseline size in bytes")
    arguments.add_argument("--bin", required=True, help="the firmware image to measure")
    arguments.add_argument("--limit", required=True, type=int, help="the growth allowed, in bytes")
    options = arguments.parse_args()

    try:
        with open(options.baseline, encoding="utf-8") as handle:
            baseline = int(handle.read().strip())
        size = os.path.getsize(options.bin)
    except (OSError, ValueError) as error:
        print(f"budget: {error}", file=sys.stderr)
        return 2

    growth = size - baseline
    if growth > options.limit:
        print(f"budget: {growth:+d} bytes exceeds {options.limit}")
        return 1
    print(f"budget: {growth:+d} bytes of {options.limit} ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
