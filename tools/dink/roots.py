"""Read docs/upstream-hooks.md's sections and match paths against additive roots.

Shared by hooks-audit and baseline.py, so both judge a root the same way.
"""

import re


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


def additive_roots(parts: dict[str, list[str]]) -> list[str]:
    roots = []
    for line in parts.get("Additive roots", []):
        match = re.match(r"\s*[-*]\s+`([^`]+)`", line)
        if match:
            roots.append(match.group(1))
    return roots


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
