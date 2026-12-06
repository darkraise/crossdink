#!/usr/bin/env python3
"""Print the FreeInkFont options one PlatformIO environment builds with.

One NAME=VALUE line per -DFREEINK_FONT_* flag, sorted by name. With --compare
FILE, where FILE is the output of `pio project config --json-output`, exit 1
and name each option whose value PlatformIO reports differently.
"""

import argparse
import configparser
import json
import re
import sys

FLAG = re.compile(r"-D\s*(FREEINK_FONT_\w+)(?:=(\S+))?")
REFERENCE = re.compile(r"\$\{([^}.]+)\.([^}]+)\}")


def fail(message: str) -> None:
    print(f"font-options: {message}", file=sys.stderr)
    sys.exit(2)


def read_ini(path: str) -> configparser.ConfigParser:
    parser = configparser.ConfigParser(interpolation=None, inline_comment_prefixes=(";",), strict=False)
    parser.optionxform = str
    try:
        with open(path, encoding="utf-8") as handle:
            parser.read_file(handle)
    except (OSError, configparser.Error) as error:
        fail(f"cannot read {path}: {error}")
    return parser


def option(parser: configparser.ConfigParser, section: str, name: str, seen=()) -> str:
    """The option as PlatformIO resolves it: the section's own value, else the
    right-most section of its `extends` list that has one."""
    if section in seen or not parser.has_section(section):
        return ""
    if parser.has_option(section, name):
        return expand(parser, parser.get(section, name), seen + (section,))
    parents = [parent.strip() for parent in parser.get(section, "extends", fallback="").split(",") if parent.strip()]
    for parent in reversed(parents):
        if has_option(parser, parent, name, seen + (section,)):
            return option(parser, parent, name, seen + (section,))
    return ""


def has_option(parser: configparser.ConfigParser, section: str, name: str, seen=()) -> bool:
    if section in seen or not parser.has_section(section):
        return False
    if parser.has_option(section, name):
        return True
    parents = [parent.strip() for parent in parser.get(section, "extends", fallback="").split(",") if parent.strip()]
    return any(has_option(parser, parent, name, seen + (section,)) for parent in parents)


def expand(parser: configparser.ConfigParser, value: str, seen=()) -> str:
    def replace(match: re.Match) -> str:
        section, name = match.group(1), match.group(2)
        # ${sysenv.X} and ${platformio.X} name no build flag.
        return option(parser, section, name, seen) if parser.has_section(section) and section not in seen else ""

    return REFERENCE.sub(replace, value)


def font_flags(text: str) -> dict:
    """A later flag overrides an earlier one, as the compiler reads them."""
    return {name: value if value is not None else "1" for name, value in FLAG.findall(text)}


def reported(path: str, env: str) -> dict:
    try:
        with open(path, encoding="utf-8") as handle:
            text = handle.read()
        sections = dict((name, dict(items)) for name, items in json.loads(text[text.find("["):]))
    except (OSError, ValueError, TypeError) as error:
        fail(f"cannot read {path}: {error}")
    if f"env:{env}" not in sections:
        fail(f"{path} has no environment {env}")
    flags = sections[f"env:{env}"].get("build_flags", [])
    return font_flags(flags if isinstance(flags, str) else " ".join(flags))


def main() -> int:
    arguments = argparse.ArgumentParser(description=__doc__)
    arguments.add_argument("--ini", required=True)
    arguments.add_argument("--env", required=True)
    arguments.add_argument("--compare", metavar="FILE")
    options = arguments.parse_args()

    parser = read_ini(options.ini)
    section = f"env:{options.env}"
    if not parser.has_section(section):
        fail(f"{options.ini} has no environment {options.env}")
    flags = font_flags(option(parser, section, "build_flags"))

    if options.compare:
        other = reported(options.compare, options.env)
        mismatches = sorted(name for name in set(flags) | set(other) if flags.get(name) != other.get(name))
        for name in mismatches:
            print(f"font-options: mismatch: {name}")
        if mismatches:
            return 1
    for name in sorted(flags):
        print(f"{name}={flags[name]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
