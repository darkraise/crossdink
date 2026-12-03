#!/usr/bin/env python3
"""List and validate tools/dink/baseline.txt, the failures upstream itself has.

An entry is `<windows|linux> <kind> <name>`. Every entry needs a row in the
Baseline notes of docs/upstream-hooks.md, and every row an entry.
"""

import argparse
import subprocess
import sys
from pathlib import Path

from roots import additive_roots, sections, under_a_root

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


def parse_record(path) -> tuple[list[str], list[Entry]]:
    parts = sections(Path(path).read_text(encoding="utf-8"))
    roots = additive_roots(parts)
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


def pairs(path, *, name_first: bool) -> dict[str, str]:
    """Read `<name> <value>` lines; the field that may hold spaces comes last or first."""
    found = {}
    for line in read_lines(path) if path else []:
        if " " not in line.strip():
            continue
        name, value = line.strip().split(" ", 1) if name_first else line.strip().rsplit(" ", 1)
        found[name] = value
    return found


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

    # build/test mirrors test/, so an executable's build path names its source directory.
    target_paths = pairs(options.target_paths, name_first=True)
    test_owners = pairs(options.test_owners, name_first=False)

    def source_path(platform: str, kind: str, name: str) -> str | None:
        if kind in PATH_KINDS:
            return name
        if platform != options.platform:
            return None
        target = name if kind == "build-target" else test_owners.get(name)
        return "test/" + target_paths[target] if target in target_paths else None

    problems = [f"malformed: {line}" for line in malformed]
    for entry in entries:
        platform, kind, name = entry
        text = " ".join(entry)
        source = source_path(platform, kind, name)
        if source is not None and under_a_root(source, roots):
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
    validator.add_argument("--target-paths", metavar="FILE")
    validator.add_argument("--test-owners", metavar="FILE")
    validator.set_defaults(run=command_validate)

    for command in (lister, validator):
        command.add_argument("--baseline", default=DEFAULT, metavar="FILE")

    options = parser.parse_args()
    return options.run(options)


if __name__ == "__main__":
    sys.exit(main())
