#!/usr/bin/env python3
"""List and validate tools/dink/baseline.txt, the failures upstream itself has.

An entry is `<windows|linux> <kind> <name>`. Every entry needs a row in the
Baseline notes of docs/upstream-hooks.md, and every row an entry.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

DEFAULT = Path(__file__).resolve().parent / "baseline.txt"
PLATFORMS = ("windows", "linux")
KINDS = ("build-target", "test", "cppcheck-file", "format-file")
PATH_KINDS = ("cppcheck-file", "format-file")
INVENTORY_OPTION = {"build-target": "targets", "test": "tests"}

Entry = tuple[str, str, str]


def read_lines(path) -> list[str]:
    return Path(path).read_text(encoding="utf-8").splitlines()


def parse(path) -> tuple[list[Entry], list[str]]:
    entries, malformed = [], []
    for line in read_lines(path):
        text = line.strip()
        if not text or text.startswith("#"):
            continue
        fields = text.split()
        if len(fields) == 3 and fields[0] in PLATFORMS and fields[1] in KINDS:
            entries.append((fields[0], fields[1], fields[2]))
        else:
            malformed.append(text)
    return entries, malformed


def sections(text: str) -> dict[str, list[str]]:
    found: dict[str, list[str]] = {}
    current = None
    for line in text.splitlines():
        if line.startswith("## "):
            current = line[3:].strip()
            found[current] = []
        elif current is not None:
            found[current].append(line)
    return found


def parse_record(path) -> tuple[list[str], list[Entry]]:
    parts = sections(Path(path).read_text(encoding="utf-8"))
    roots = []
    for line in parts.get("Additive roots", []):
        match = re.match(r"\s*[-*]\s+`([^`]+)`", line)
        if match:
            roots.append(match.group(1))
    notes = []
    for line in parts.get("Baseline notes", []):
        line = line.strip()
        if not line.startswith("|"):
            continue
        cells = [cell.strip().strip("`") for cell in line.strip("|").split("|")]
        if len(cells) < 3 or cells[0] == "Platform" or not cells[0].strip("-: "):
            continue
        notes.append((cells[0], cells[1], cells[2]))
    return roots, notes


def component_matches(pattern: str, component: str) -> bool:
    expression = "[^/]*".join(re.escape(piece) for piece in pattern.split("*"))
    return re.fullmatch(expression, component) is not None


def under_a_root(path: str, roots: list[str]) -> bool:
    parts = path.split("/")
    for root in roots:
        wanted = root.rstrip("/").split("/")
        depth_fits = len(parts) > len(wanted) if root.endswith("/") else len(parts) == len(wanted)
        if depth_fits and all(component_matches(w, p) for w, p in zip(wanted, parts)):
            return True
    return False


def tracked(path: str) -> bool:
    result = subprocess.run(["git", "ls-files", "--", path], capture_output=True, text=True, encoding="utf-8")
    return result.returncode == 0 and path in result.stdout.splitlines()


def command_list(options) -> int:
    entries, _ = parse(options.baseline)
    for platform, kind, name in entries:
        if platform == options.platform and kind == options.kind:
            print(name)
    return 0


def command_validate(options) -> int:
    entries, malformed = parse(options.baseline)
    roots, notes = parse_record(options.record)
    inventories = {
        kind: set(read_lines(getattr(options, option)))
        for kind, option in INVENTORY_OPTION.items()
        if getattr(options, option)
    }

    problems = [f"malformed: {line}" for line in malformed]
    for entry in entries:
        platform, kind, name = entry
        text = " ".join(entry)
        if kind in PATH_KINDS and under_a_root(name, roots):
            problems.append(f"additive-root: {text}")
            continue
        if entry not in notes:
            problems.append(f"no-note: {text}")
        if platform != options.platform:
            continue
        if kind in PATH_KINDS:
            known = tracked(name)
        else:
            known = kind not in inventories or name in inventories[kind]
        if not known:
            problems.append(f"unknown-name: {text}")
    problems += [f"no-entry: {' '.join(note)}" for note in notes if note not in entries]

    for problem in problems:
        print(f"baseline: {problem}")
    return 1 if problems else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)

    lister = commands.add_parser("list")
    lister.add_argument("--platform", required=True, choices=PLATFORMS)
    lister.add_argument("--kind", required=True, choices=KINDS)
    lister.set_defaults(run=command_list)

    validator = commands.add_parser("validate")
    validator.add_argument("--record", required=True, metavar="FILE")
    validator.add_argument("--platform", required=True, choices=PLATFORMS)
    validator.add_argument("--targets", metavar="FILE")
    validator.add_argument("--tests", metavar="FILE")
    validator.set_defaults(run=command_validate)

    for command in (lister, validator):
        command.add_argument("--baseline", default=DEFAULT, metavar="FILE")

    options = parser.parse_args()
    return options.run(options)


if __name__ == "__main__":
    sys.exit(main())
