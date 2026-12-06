#!/usr/bin/env python3
"""The approval record of the state boards, kept under docs/dink/boards/.

  boards.py --check [--rendered]
  boards.py --approved [--rendered]
  boards.py --approve BOARD... --words WORDS [--rendered]
  boards.py --update BOARD... [--rendered]
  boards.py --export-approved DIR

tools/dink/boards calls this after its render and passes --rendered; without
that flag the boards a command reads are rendered here first. The simulator is
the program DINK_SIM names, or build/dink/sim/dink-sim; one call of it may take
DINK_SIM_TIMEOUT seconds (900 unless set).

Exit 0 when the command did its work, 1 with one line per failure, 2 on bad
usage.
"""

import argparse
import dataclasses
import datetime
import hashlib
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
RECORD = ROOT / "docs/dink/boards"
# Given to the simulator as it stands, so it stays relative to the root.
FRESH = "build/dink/boards"

# The product spec's limits, as the BoardRules suite tests them from the tokens.
TOUCH_TARGET = 104
TARGET_GAP = 16
KEY_MIN_WIDTH = 64

INTRO = (
    "# Board approvals\n\n"
    "Written by `tools/dink/boards`; a row holds the owner's own words and is never edited by hand.\n\n"
)
HEADER = "| Board | State | Date | Words | Manifest | Commit |"
RULE = "|---|---|---|---|---|---|"
# A row's cells reach path joins and git arguments, so they are held to these forms.
BOARD_NAME = re.compile(r"[a-z0-9]+(-[a-z0-9]+)*")
COMMIT = re.compile(r"-|[0-9a-f]{40}")

GIT_TIMEOUT = 120


@dataclasses.dataclass
class Row:
    board: str
    state: str
    date: str
    words: str
    manifest: str
    commit: str

    def line(self) -> str:
        words = self.words.replace("|", "\\|")
        return f'| {self.board} | {self.state} | {self.date} | "{words}" | {self.manifest} | {self.commit} |'


def stop(message: str, code: int = 1):
    print(message, file=sys.stderr)
    sys.exit(code)


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def write_text(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def run(command: list[str], what: str, seconds: int, **options) -> subprocess.CompletedProcess:
    """The command's status and output; one that does not finish in time is ended and is one failure."""
    process = subprocess.Popen(
        command, stdout=subprocess.PIPE, stderr=subprocess.PIPE, start_new_session=os.name != "nt", **options
    )
    try:
        out, err = process.communicate(timeout=seconds)
    except subprocess.TimeoutExpired:
        # The whole tree, not bash alone. On Windows a child can still slip the tree and keep the pipes open,
        # so what it wrote is not waited for.
        if os.name == "nt":
            subprocess.run(["taskkill", "/F", "/T", "/PID", str(process.pid)], capture_output=True)
        else:
            os.killpg(process.pid, signal.SIGKILL)
            process.communicate()
        stop(f"boards: {what} did not finish in {seconds} s")
    return subprocess.CompletedProcess(command, process.returncode, out, err)


def sim(*arguments: str) -> subprocess.CompletedProcess:
    # Through bash, which finds the program with or without .exe and can run a script in its place.
    program = os.environ.get("DINK_SIM") or "build/dink/sim/dink-sim"
    return run(
        [shutil.which("bash") or "bash", "-c", '"$0" "$@"', program, *arguments],
        f"dink-sim {arguments[0]}", int(os.environ.get("DINK_SIM_TIMEOUT") or 900),
        cwd=ROOT, text=True, encoding="utf-8",
    )


def git(*arguments: str) -> subprocess.CompletedProcess:
    return run(["git", "-C", str(ROOT), *arguments], f"git {arguments[0]}", GIT_TIMEOUT)


def catalogue() -> dict[str, list[str]]:
    """The boards in the catalogue's order, each with its states."""
    result = sim("list")
    if result.returncode != 0:
        stop(f"boards: dink-sim list failed\n{result.stderr.strip()}")
    boards: dict[str, list[str]] = {}
    for line in result.stdout.splitlines():
        board, _, state = line.strip().partition("/")
        if state:
            boards.setdefault(board, []).append(state)
    return boards


def render(boards: list[str]) -> None:
    for board in boards:
        shutil.rmtree(ROOT / FRESH / board, ignore_errors=True)
        result = sim("render", "--out", FRESH, "--board", board)
        if result.returncode != 0:
            stop(f"boards: dink-sim render failed for {board}\n{result.stderr.strip()}")


def pngs(folder: Path) -> list[str]:
    if not folder.is_dir():
        return []
    return sorted(path.name for path in folder.iterdir() if path.suffix == ".png")


def read_rows() -> dict[str, Row]:
    path = RECORD / "approvals.md"
    rows: dict[str, Row] = {}
    if not path.is_file():
        return rows
    # Split at the newline alone: splitlines() would also cut a row at any other line break inside its words.
    for number, line in enumerate(path.read_text(encoding="utf-8").split("\n"), 1):
        line = line.rstrip("\r")
        if not line.startswith("|") or line in (HEADER, RULE):
            continue
        cells = [cell.strip() for cell in re.split(r"(?<!\\)\|", line)[1:-1]]
        if (len(cells) != 6 or cells[1] not in ("approved", "pending")
                or not BOARD_NAME.fullmatch(cells[0]) or not COMMIT.fullmatch(cells[5])):
            stop(f"boards: approvals.md line {number}: not a row of the record")
        words = cells[3].removeprefix('"').removesuffix('"').replace("\\|", "|")
        rows[cells[0]] = Row(cells[0], cells[1], cells[2], words, cells[4], cells[5])
    return rows


def write_rows(rows: dict[str, Row], order: list[str]) -> None:
    known = [rows[board] for board in order if board in rows]
    rest = [rows[board] for board in sorted(rows) if board not in order]
    lines = [HEADER, RULE] + [row.line() for row in known + rest]
    write_text(RECORD / "approvals.md", INTRO + "\n".join(lines) + "\n")


def install(board: str) -> str:
    """Replaces the board's committed images and manifest; returns the manifest's hash."""
    fresh = ROOT / FRESH / board
    folder = RECORD / board
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    manifest = ""
    for name in pngs(fresh):
        shutil.copyfile(fresh / name, folder / name)
        manifest += f"{sha256((folder / name).read_bytes())}  {name}\n"
    (folder / "manifest.sha256").write_bytes(manifest.encode())
    return sha256(manifest.encode())


def gap_between(a: list[int], b: list[int]) -> int:
    dx = max(0, a[0] - (b[0] + b[2]), b[0] - (a[0] + a[2]))
    dy = max(0, a[1] - (b[1] + b[3]), b[1] - (a[1] + a[3]))
    return max(dx, dy)


def record_failures(record: dict) -> int:
    """One per truncated label, one per target that is too small or too close to another, and one per
    target the frame dropped."""
    failures = len(record["truncatedLabels"]) + record["droppedTargets"]
    targets = record["targets"]
    for index, target in enumerate(targets):
        _, _, width, height = target["hit"]
        if target["key"]:
            failed = width < KEY_MIN_WIDTH or height < TOUCH_TARGET
        else:
            failed = width < TOUCH_TARGET or height < TOUCH_TARGET or any(
                gap_between(target["hit"], other["hit"]) < TARGET_GAP
                for at, other in enumerate(targets)
                if at != index and other["layer"] == target["layer"]
            )
        failures += failed
    return failures


def board_failures(board: str) -> int:
    # The themes lay a state out alike, so a state and language counts once.
    worst: dict[str, int] = {}
    for path in sorted((ROOT / FRESH / board).glob("*.json")):
        layout = re.sub(r"\.(light|night)\.", ".", path.name)
        failures = record_failures(json.loads(path.read_text(encoding="utf-8")))
        worst[layout] = max(worst.get(layout, 0), failures)
    return sum(worst.values())


def unrendered(boards: list[str]) -> list[str]:
    """A board with no image, and an image with no record beside it: neither can be held to the rules."""
    lines = []
    for board in boards:
        folder = ROOT / FRESH / board
        names = pngs(folder)
        if not names:
            lines.append(f"boards: {board}: no rendered images")
        lines += [f"boards: {board}: {name}: no record"
                  for name in names if not (folder / name).with_suffix(".json").is_file()]
    return lines


def approve(boards: list[str], words: str, order: list[str], rendered: bool) -> list[str]:
    if not rendered:
        render(boards)
    refusals = unrendered(boards)
    for board in boards:
        failures = board_failures(board)
        if failures:
            refusals.append(f"boards: {board}: {failures} truncation or ergonomics failures")
    if refusals:
        return refusals
    rows = read_rows()
    today = datetime.date.today().isoformat()
    for board in boards:
        rows[board] = Row(board, "approved", today, words, install(board), "-")
    write_rows(rows, order)
    return []


def update(boards: list[str], order: list[str], rendered: bool) -> list[str]:
    rows = read_rows()
    refusals = [f"boards: {board}: no-row" for board in boards if board not in rows]
    if refusals:
        return refusals
    if not rendered:
        render(boards)
    refusals = unrendered(boards)
    if refusals:
        return refusals
    head = git("rev-parse", "HEAD").stdout.decode().strip()
    for board in boards:
        row = rows[board]
        row.manifest = install(board)
        if row.state == "approved":
            row.state = "pending"
            row.commit = head
    write_rows(rows, order)
    return []


def difference(board: str, name: str) -> str | None:
    """What the pixels of a committed image and its fresh render differ by, if they do."""
    fresh = ROOT / FRESH / board / name
    if (RECORD / board / name).read_bytes() == fresh.read_bytes():
        return None
    pair = (f"docs/dink/boards/{board}/{name}", f"{FRESH}/{board}/{name}")
    result = sim("diff", *pair)
    if result.returncode == 0:
        return None
    found = re.search(r"diff: (\d+) pixels, box (\S+ \S+)", result.stdout)
    if result.returncode != 1 or found is None:
        return "unreadable"
    kept = ROOT / FRESH / "diff" / board
    kept.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(fresh, kept / name)
    sim("diff", *pair, "--out", f"{FRESH}/diff/{board}/{name.removesuffix('.png')}.diff.png")
    return f"{found[1]} pixels differ, box {found[2]}"


def check_board(board: str, row: Row) -> list[str]:
    folder = RECORD / board
    manifest = folder / "manifest.sha256"
    data = manifest.read_bytes() if manifest.is_file() else b""
    committed = pngs(folder)
    fresh = pngs(ROOT / FRESH / board)
    listed = {}
    for line in data.decode("utf-8").splitlines():
        digest, _, name = line.partition("  ")
        listed[name] = digest

    found = []
    if sha256(data) != row.manifest:
        found.append(("-", "row-hash"))
    for name in sorted(listed):
        if name not in committed:
            found.append((name, "manifest"))
        elif sha256((folder / name).read_bytes()) != listed[name]:
            found.append((name, "image-hash"))
    found += [(name, "manifest") for name in committed if name not in listed]
    found += [(name, "stale") for name in committed if name not in fresh]
    found += [(name, "missing") for name in fresh if name not in committed]
    for name in fresh:
        if name in committed:
            differs = difference(board, name)
            if differs is not None:
                found.append((name, differs))
    return [f"boards: {board}: {image}: {code}" for image, code in found]


def check(order: list[str], rendered: bool) -> list[str]:
    rows = read_rows()
    shutil.rmtree(ROOT / FRESH / "diff", ignore_errors=True)
    stale = {board for board in rows if board not in order}
    if RECORD.is_dir():
        stale |= {path.name for path in RECORD.iterdir() if path.is_dir() and path.name not in order}
    lines = [f"boards: {board}: -: stale" for board in sorted(stale)]
    with_row = [board for board in order if board in rows]
    if not rendered:
        render(with_row)
    for board in with_row:
        lines += check_board(board, rows[board])
    return lines


def approved(order: list[str], rendered: bool) -> list[str]:
    lines = check(order, rendered)
    rows = read_rows()
    for board in order:
        if board not in rows:
            lines.append(f"boards: {board}: no-row")
        elif rows[board].state != "approved":
            lines.append(f"boards: {board}: pending")
    return lines


def images_at(board: str, commit: str) -> dict[str, bytes] | None:
    """The board's images as the commit holds them, or None when git cannot read them."""
    listing = git("ls-tree", "--name-only", commit, f"docs/dink/boards/{board}/")
    if listing.returncode != 0:
        return None
    images: dict[str, bytes] = {}
    for path in listing.stdout.decode().splitlines():
        if path.endswith(".png"):
            shown = git("show", f"{commit}:{path}")
            if shown.returncode != 0:
                return None
            images[path.rsplit("/", 1)[1]] = shown.stdout
    return images


def export_approved(directory: str) -> None:
    """Writes each board's last approved images into DIR/<board>/."""
    out = (ROOT / directory).resolve()
    # DIR is emptied first, so it may only be a folder of the build tree.
    if (ROOT / "build/dink").resolve() not in out.parents:
        stop(f"boards: --export-approved writes below build/dink/ only, not to {directory}", 2)
    rows = read_rows()
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    unavailable = []
    for board, row in rows.items():
        images: dict[str, bytes] | None = {}
        why = ""
        if row.state == "approved":
            images = {name: (RECORD / board / name).read_bytes() for name in pngs(RECORD / board)}
        elif git("cat-file", "-e", f"{row.commit}^{{commit}}").returncode != 0:
            why = f"commit {row.commit[:7]} not found"
        else:
            images = images_at(board, row.commit)
            if images is None:
                why = f"git could not read commit {row.commit[:7]}"
        if why:
            images = {}
            unavailable.append(f"{board}: approved images unavailable ({why})")
            print(f"boards: {unavailable[-1]}")
        for name, data in images.items():
            (out / board).mkdir(exist_ok=True)
            (out / board / name).write_bytes(data)
    # The gallery reads this to say why a pending board is shown alone.
    if unavailable:
        write_text(out / "unavailable.txt", "\n".join(unavailable) + "\n")


def main() -> int:
    parser = argparse.ArgumentParser(prog="boards.py", description="The approval record of the state boards.")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--check", action="store_true", help="compare the committed images with a fresh render")
    mode.add_argument("--approved", action="store_true", help="--check, and every board has an approved row")
    mode.add_argument("--approve", nargs="+", metavar="BOARD", help="record the owner's approval; needs --words")
    mode.add_argument("--update", nargs="+", metavar="BOARD", help="replace the images and set the row to pending")
    mode.add_argument("--export-approved", metavar="DIR", help="write each board's last approved images")
    parser.add_argument("--words", help="the owner's own words, one line")
    parser.add_argument("--rendered", action="store_true", help="read build/dink/boards/ as it is")
    options = parser.parse_args()

    if (options.words is not None) != (options.approve is not None):
        parser.error("--approve needs --words, and --words goes with --approve only")
    if options.words is not None and (
        not options.words.strip() or len(options.words.splitlines()) != 1
        or any(unicodedata.category(character) == "Cc" for character in options.words)
    ):
        parser.error("--words must be one line of text with no control character")

    if options.export_approved is not None:
        export_approved(options.export_approved)
        return 0

    boards = catalogue()
    order = list(boards)
    named = options.approve or options.update or []
    for board in named:
        if board not in boards:
            stop(f"boards: unknown board '{board}'; valid: {', '.join(order)}", 2)
    named = [board for board in order if board in named]

    if options.approve:
        lines = approve(named, options.words, order, options.rendered)
    elif options.update:
        lines = update(named, order, options.rendered)
    elif options.check:
        lines = check(order, options.rendered)
    else:
        lines = approved(order, options.rendered)
    for line in lines:
        print(line)
    return 1 if lines else 0


if __name__ == "__main__":
    sys.exit(main())
