#!/usr/bin/env python3
"""Source rules for Crossdink's views and the host renderer.

Prints one `source-rules: <code>: <path>:<line>` line per finding and exits 1
when there is any. The checks read text, not a syntax tree: they are strict
where the two disagree, so a construct a rule cannot classify is reported.
"""
import argparse
import re
import sys
from pathlib import Path

SOURCE_SUFFIXES = (".h", ".hpp", ".c", ".cpp")

VIEW_ROOTS = ("src/dink/ui/", "src/dink/screens/")
TOKEN_ONLY_ROOTS = ("src/dink/screens/", "src/dink/ui/components/")
SCREEN_ROOT = "src/dink/screens/"
RENDER_ROOTS = VIEW_ROOTS + ("tools/dink/simulator/", "test/dink/")
SCANNED_ROOTS = ("src/dink/", "tools/dink/simulator/", "test/dink/")

SDK_INCLUDE_ROOTS = (
    "freeink-sdk/libs/ui/FreeInkUI/include",
    "freeink-sdk/libs/font/FreeInkFont/include",
)
C_STANDARD_HEADERS = frozenset(
    name + ".h"
    for name in (
        "assert", "ctype", "errno", "inttypes", "limits", "stdarg", "stdbool", "stddef", "stdint", "stdio",
        "stdlib", "string",
    )
)
CLOCK_HEADERS = frozenset(("chrono", "ctime", "time.h", "sys/time.h"))

# The look round's own files: they go once the owner's pick is in the tokens.
LOOK_LEFTOVERS = ("src/dink/ui/Looks.h", "test/dink/catalogue/LookBoard.cpp")
# The bundled faces: one file for the interface, one for reading text.
FONT_ROOT = "src/dink/assets/fonts"
FONT_FILES = frozenset(("Bitter-wght.ttf", "Literata-Regular.ttf"))

MAX_RAW_VALUE = 2
PRIMITIVES = ("fill", "stroke", "line", "triangle", "text", "bitmap", "image", "readingText", "cover")

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"\n]+)[>"]', re.MULTILINE)
GRAY16_DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+FREEINK_UI_GRAY16\b", re.MULTILINE)
PREPROCESSOR_LINE = re.compile(r"^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", re.MULTILINE)
DEFINE_LINE = re.compile(r"[ \t]*#[ \t]*define\b")
INTEGER = re.compile(r"(?<![\w.'])(0[xX][0-9a-fA-F']+|0[bB][01']+|\d[\d']*)")
FLOAT_TYPE = re.compile(r"\b(?:float|double)\b")
TOOLKIT_COLOUR = re.compile(r"\bColor\b")
CLOCK_CALL = re.compile(r"(?<![\w.>])(?:millis|time)\s*\(")
PRIMITIVE_CALL = re.compile(r"(?:\.|->)\s*(?:" + "|".join(PRIMITIVES) + r")\s*\(")

CONSTANT_INITIALISED = re.compile(r"\b(?:constexpr|constinit)\b")
NOT_AN_OBJECT = re.compile(r"\b(?:namespace|operator|using|typedef|static_assert|extern|friend|template)\b")
TYPE_KEYWORD = re.compile(r"\b(?:class|struct|union|enum)\b")
LITERAL_ARGUMENT = re.compile(r"""\s*["'{\d]""")
SCALAR_WORDS = frozenset(
    (
        "static", "inline", "const", "volatile", "unsigned", "signed", "int", "char", "short", "long", "bool",
        "float", "double", "wchar_t", "char8_t", "char16_t", "char32_t", "size_t", "ptrdiff_t", "intptr_t",
        "uintptr_t", "int8_t", "int16_t", "int32_t", "int64_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t",
    )
)


def blank(text):
    return "".join(ch if ch == "\n" else " " for ch in text)


def strip(text, literals):
    """Blank the comments, and with `literals` the contents of string and character literals, keeping every newline."""
    out = []
    i = 0
    n = len(text)
    while i < n:
        ch = text[i]
        if text.startswith("//", i):
            end = text.find("\n", i)
            end = n if end == -1 else end
            out.append(" " * (end - i))
            i = end
        elif text.startswith("/*", i):
            end = text.find("*/", i + 2)
            end = n if end == -1 else end + 2
            out.append(blank(text[i:end]))
            i = end
        elif ch == '"':
            raw = re.search(r'R$', text[max(0, i - 1):i])
            if raw:
                delimiter = re.match(r'"([^()\\\s]{0,16})\(', text[i:])
                close = text.find(")" + delimiter.group(1) + '"', i) if delimiter else -1
                end = n if close == -1 else close + len(delimiter.group(1)) + 2
            else:
                end = i + 1
                while end < n and text[end] not in '"\n':
                    end += 2 if text[end] == "\\" else 1
                end = min(end + 1, n)
            out.append('"' + blank(text[i + 1:end - 1]) + '"' if literals else text[i:end])
            i = end
        elif ch == "'" and not (i > 0 and text[i - 1].isalnum()):
            end = i + 1
            while end < n and text[end] not in "'\n":
                end += 2 if text[end] == "\\" else 1
            end = min(end + 1, n)
            out.append("'" + blank(text[i + 1:end - 1]) + "'" if literals else text[i:end])
            i = end
        else:
            out.append(ch)
            i += 1
    return "".join(out)


def line_of(text, offset):
    return text.count("\n", 0, offset) + 1


def top_level(text, wanted):
    """The offset of the first character of `wanted` outside every bracket, or -1."""
    depth = 0
    for offset, ch in enumerate(text):
        if ch in wanted and depth == 0:
            if ch != "=" or (text[offset + 1:offset + 2] != "=" and text[offset - 1:offset] not in "=!<>"):
                return offset
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
    return -1


def opened_scope(head):
    if re.search(r"\bnamespace\b", head) or (re.search(r"\bextern\b", head) and '"' in head):
        return "namespace"
    if not head.strip() or re.match(r"\s*template\b", head) or re.search(r"\boperator\b", head):
        return "block"
    if top_level(head, "=") != -1:
        return "initialiser"
    if TYPE_KEYWORD.search(head) or "(" in head:
        return "block"
    return "initialiser"


def namespace_scope_statements(code):
    """Yield (line, text) for each statement that ends in `;` at namespace scope."""
    scopes = []
    pending = []
    start = None
    after_block = False
    line = 1
    for ch in code:
        if ch == "\n":
            line += 1
        scope = scopes[-1] if scopes else "namespace"
        if scope != "namespace":
            if ch == "{":
                scopes.append(scope)
            elif ch == "}":
                scopes.pop()
                after_block = scope == "block" and (not scopes or scopes[-1] == "namespace")
            if scope == "initialiser":
                pending.append(ch)
            continue
        if after_block:
            if ch.isspace():
                continue
            after_block = False
            # A constructor's initialiser list and body follow its first block.
            if ch not in ",{":
                pending, start = [], None
                if ch == ";":
                    continue
        if ch == "{":
            kind = opened_scope("".join(pending))
            scopes.append(kind)
            if kind == "namespace":
                pending, start = [], None
            elif kind == "initialiser":
                pending.append(ch)
        elif ch == "}":
            if scopes:
                scopes.pop()
            pending, start = [], None
        elif ch == ";":
            if start is not None:
                yield start, "".join(pending)
            pending, start = [], None
        else:
            if start is None and not ch.isspace():
                start = line
            pending.append(ch)


def is_scalar(declarator):
    words = re.findall(r"[A-Za-z_][\w:]*|[*&]", re.sub(r"\[[^\]]*\]", "", declarator))
    if len(words) < 2 or "&" in words:
        return False
    return all(word == "*" or word.removeprefix("std::") in SCALAR_WORDS for word in words[:-1])


def needs_dynamic_init(statement):
    """Whether a namespace-scope statement defines an object the compiler may initialise at run time."""
    text = statement.strip()
    if CONSTANT_INITIALISED.search(text) or NOT_AN_OBJECT.search(text):
        return False
    assign = top_level(text, "=")
    brace = top_level(text, "{")
    paren = top_level(text, "(")
    cuts = [offset for offset in (assign, brace, paren) if offset != -1]
    if not cuts:
        return not TYPE_KEYWORD.match(text) and not is_scalar(text)
    cut = min(cuts)
    initialiser = text[cut:]
    if cut == paren:
        close = top_level(text[paren + 1:], ")")
        arguments = text[paren + 1:paren + 1 + close] if close != -1 else text[paren + 1:]
        # `T name(args);` declares a function unless an argument is a literal.
        if assign != -1 or not any(LITERAL_ARGUMENT.match(piece) for piece in arguments.split(",")):
            return False
        initialiser = arguments
    return not is_scalar(text[:cut]) or "(" in initialiser


def resolves(root, path, quoted, name):
    candidates = [root / base / name for base in SDK_INCLUDE_ROOTS]
    if quoted:
        own = (root / "src" / "dink").resolve()
        for base in (path.parent, root / "src"):
            candidate = (base / name).resolve()
            if candidate.is_file() and own in candidate.parents:
                return True
    return any(candidate.is_file() for candidate in candidates)


def check_file(root, path, relative):
    raw = path.read_text(encoding="utf-8")
    with_literals = strip(raw, literals=False)
    code = strip(raw, literals=True)
    name = path.name
    findings = set()

    def report(rule, text, offset):
        findings.add((line_of(text, offset), rule))

    if relative.startswith(VIEW_ROOTS):
        for match in INCLUDE.finditer(with_literals):
            quoted = match.group(1) == '"'
            header = match.group(2).strip()
            if header in CLOCK_HEADERS:
                report("clock", with_literals, match.start())
            elif not quoted and ("." not in header or header in C_STANDARD_HEADERS):
                continue
            elif not resolves(root, path, quoted, header):
                report("include", with_literals, match.start())
        for match in GRAY16_DEFINE.finditer(with_literals):
            report("gray16-define", with_literals, match.start())
        for match in CLOCK_CALL.finditer(code):
            report("clock", code, match.start())
        statements = PREPROCESSOR_LINE.sub(lambda m: blank(m.group(0)), code)
        for line, statement in namespace_scope_statements(statements):
            if needs_dynamic_init(statement):
                findings.add((line, "dynamic-init"))

    if relative.startswith(TOKEN_ONLY_ROOTS):
        values = PREPROCESSOR_LINE.sub(lambda m: m.group(0) if DEFINE_LINE.match(m.group(0)) else blank(m.group(0)), code)
        for match in INTEGER.finditer(values):
            if int(match.group(1).replace("'", ""), 0 if match.group(1)[:2].lower() in ("0x", "0b") else 10) > MAX_RAW_VALUE:
                report("raw-value", values, match.start())
        for match in TOOLKIT_COLOUR.finditer(code):
            report("toolkit-colour", code, match.start())

    if relative.startswith(RENDER_ROOTS) and name != "Window.cpp" and not name.endswith("Test.cpp"):
        for match in FLOAT_TYPE.finditer(code):
            report("float", code, match.start())

    if relative.startswith(SCREEN_ROOT):
        for match in PRIMITIVE_CALL.finditer(code):
            report("primitive", code, match.start())

    return sorted(findings)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", required=True, help="the repository root")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    # A root that holds none of the scanned folders is a wrong root, not a clean tree.
    if not any((root / scanned).is_dir() for scanned in SCANNED_ROOTS):
        print("source-rules: no-sources: .:1")
        return 1

    failed = False
    for scanned in SCANNED_ROOTS:
        base = root / scanned
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix not in SOURCE_SUFFIXES or not path.is_file():
                continue
            relative = path.relative_to(root).as_posix()
            try:
                found = check_file(root, path, relative)
            except UnicodeDecodeError:
                found = [(1, "encoding")]
            for line, rule in found:
                print(f"source-rules: {rule}: {relative}:{line}")
                failed = True
    for relative in LOOK_LEFTOVERS:
        if (root / relative).is_file():
            print(f"source-rules: look-leftover: {relative}:1")
            failed = True
    fonts = root / FONT_ROOT
    if fonts.is_dir() and any(path.name not in FONT_FILES for path in fonts.glob("*.ttf")):
        print(f"source-rules: font-weights: {FONT_ROOT}:1")
        failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
