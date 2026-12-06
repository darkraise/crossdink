"""Acceptance tests for the E1 UI design system spec, written from the spec's
acceptance statements and driven through the public surface: the boards and sim
scripts, dink-sim, the source-rules lint and the files they write.

A statement's test is named test_a<n>_<words>. The tests that build the
simulator in a scratch copy of the tree take minutes.
"""

import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
SIM = "build/dink/sim/dink-sim.exe" if sys.platform == "win32" else "build/dink/sim/dink-sim"
BOARDS_OUT = REPO / "build/dink/boards"
QA = REPO / "build/dink/qa-scratch"
APPROVALS = "docs/dink/boards/approvals.md"
TOKENS = "src/dink/ui/DinkTokens.h"
LINT = "test/dink/lint/source_rules.py"
SCREENS = [
    "home", "library", "reading-page", "reader-chrome", "quick-panel", "book-sheet", "text-sheet", "settings",
    "first-run-setup", "sleep-screen", "no-sd-card", "low-battery", "crash-report", "firmware-update",
]
BOARDS = ["components"] + SCREENS
THEMES = ["light", "night"]
LANGS = ["en", "vi"]
SLOW = 3600


def bash(script, cwd=REPO, env=None, timeout=600, args=()):
    return subprocess.run(
        [stubs.bash(), "-c", script, "acceptance", *args],
        cwd=cwd, env=env, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=timeout,
    )


def sim(*args, timeout=300):
    return bash('source tools/dink/env.sh && exec "$@"', timeout=timeout, args=[str(REPO / SIM), *args])


def clean_env():
    return {k: v for k, v in os.environ.items() if k not in ("DINK_SIM", "DINK_ROOT", "DINK_NO_ENV")}


def boards_script(*arguments, cwd=REPO, env=None, timeout=SLOW):
    return subprocess.run(
        [stubs.bash(), "tools/dink/boards", *arguments],
        cwd=cwd, env=env if env is not None else clean_env(), capture_output=True, text=True, encoding="utf-8",
        errors="replace", timeout=timeout,
    )


def catalogue():
    listed = sim("list")
    assert listed.returncode == 0, listed.stderr
    return [line.strip() for line in listed.stdout.splitlines() if "/" in line]


def png_header(path):
    data = Path(path).read_bytes()
    assert data[:8] == bytes([0x89]) + b"PNG" + bytes([13, 10, 26, 10]), path
    width, height, depth, colour = struct.unpack(">IIBB", data[16:26])
    return width, height, depth, colour


def png_rows(path):
    """Each row of a 4-bit grayscale PNG as a string with one hex digit per pixel."""
    data = Path(path).read_bytes()
    position, idat, header = 8, b"", None
    while position < len(data):
        length = struct.unpack(">I", data[position:position + 4])[0]
        kind = data[position + 4:position + 8]
        body = data[position + 8:position + 8 + length]
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat += body
        position += 12 + length
    width, height, depth, colour = header[:4]
    assert (depth, colour) == (4, 0), path
    raw = zlib.decompress(idat)
    stride = (width * 4 + 7) // 8
    previous = bytearray(stride)
    rows = []
    for y in range(height):
        base = y * (stride + 1)
        kind = raw[base]
        line = bytearray(raw[base + 1:base + 1 + stride])
        if kind == 1:
            for i in range(1, stride):
                line[i] = (line[i] + line[i - 1]) & 255
        elif kind == 2:
            for i in range(stride):
                line[i] = (line[i] + previous[i]) & 255
        elif kind == 3:
            for i in range(stride):
                left = line[i - 1] if i else 0
                line[i] = (line[i] + ((left + previous[i]) >> 1)) & 255
        elif kind == 4:
            for i in range(stride):
                a = line[i - 1] if i else 0
                b = previous[i]
                c = previous[i - 1] if i else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
                line[i] = (line[i] + pred) & 255
        previous = line
        rows.append(bytes(line).hex()[:width])
    return rows


def approval_rows(root):
    table = {}
    for line in (Path(root) / APPROVALS).read_text(encoding="utf-8").splitlines():
        cells = [cell.strip() for cell in line.strip().strip("|").split(" | ")]
        if line.startswith("| ") and len(cells) == 6 and cells[0] != "Board":
            table[cells[0]] = cells
    return table


def write_rows(root, table, original_lines=None):
    path = Path(root) / APPROVALS
    out = []
    for line in path.read_text(encoding="utf-8").splitlines():
        cells = [cell.strip() for cell in line.strip().strip("|").split(" | ")]
        if line.startswith("| ") and len(cells) == 6 and cells[0] != "Board":
            if cells[0] in table:
                out.append("| " + " | ".join(table[cells[0]]) + " |")
        else:
            out.append(line)
    path.write_text(chr(10).join(out) + chr(10), encoding="utf-8", newline=chr(10))


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def link(target, at):
    if sys.platform == "win32":
        subprocess.run(["cmd", "/c", "mklink", "/J", str(at), str(target)], check=True, capture_output=True)
    else:
        os.symlink(target, at, target_is_directory=True)


def unlink(at):
    at = Path(at)
    if at.is_symlink():
        at.unlink()
    elif at.exists():
        os.rmdir(at)


def git(root, *arguments):
    return subprocess.run(
        ["git", "-C", str(root), "-c", "user.name=qa", "-c", "user.email=qa@example.invalid",
         "-c", "commit.gpgsign=false", "-c", "core.autocrlf=false", *arguments],
        check=True, capture_output=True, text=True,
    ).stdout.strip()


def scratch_tree(test, copies, links=(".venv",)):
    root = Path(tempfile.mkdtemp(prefix="dink-qa-"))
    add = test.addClassCleanup if isinstance(test, type) else test.addCleanup
    add(stubs.remove, root)
    for name in links:
        add(unlink, root / name)
    for name in copies:
        source = REPO / name
        target = root / name
        target.parent.mkdir(parents=True, exist_ok=True)
        if source.is_dir():
            shutil.copytree(source, target, ignore=shutil.ignore_patterns("__pycache__"))
        else:
            shutil.copyfile(source, target)
    for name in links:
        if (REPO / name).exists():
            link(REPO / name, root / name)
    subprocess.run(["git", "init", "-q", str(root)], check=True, capture_output=True)
    git(root, "add", "--", *copies)
    git(root, "commit", "-q", "-m", "scratch")
    return root


def light_scratch(test):
    return scratch_tree(test, ["tools/dink", "docs/dink/boards"])


def with_real_sim():
    env = clean_env()
    env["DINK_SIM"] = str(REPO / SIM)
    return env


class RealRun:
    """One run of bash tools/dink/boards on the real tree, shared by the tests."""

    result = None

    @classmethod
    def get(cls):
        if cls.result is None:
            cls.result = boards_script(timeout=1800)
        return cls.result


class Boards(unittest.TestCase):
    def test_a1_boards_writes_every_catalogued_image(self):
        run = RealRun.get()
        self.assertEqual(run.returncode, 0, run.stdout[-2000:] + run.stderr[-2000:])
        states = catalogue()
        self.assertGreater(len(states), 150)
        missing, wrong = [], []
        for entry in states:
            board, state = entry.split("/")
            for theme in THEMES:
                image = BOARDS_OUT / board / f"{state}.{theme}.en.png"
                if not image.is_file():
                    missing.append(str(image))
                    continue
                size = png_header(image)
                expect = (684, 1216, 4, 0)
                if size != expect:
                    wrong.append((str(image), size))
        self.assertEqual(missing, [])
        self.assertEqual(wrong, [])
        landscape = sorted(BOARDS_OUT.glob("reading-page/*.landscape.png"))
        self.assertGreater(len(landscape), 0)
        for image in landscape:
            self.assertEqual(png_header(image), (1216, 684, 4, 0), image.name)
        for image in BOARDS_OUT.glob("*/*.png"):
            if image.parent.name == "approved":
                continue
            width, height, depth, colour = png_header(image)
            self.assertEqual((depth, colour), (4, 0), image.name)

    def test_a16_every_state_has_both_themes_and_the_reading_page_landscape(self):
        RealRun.get()
        for entry in catalogue():
            board, state = entry.split("/")
            for theme in THEMES:
                portrait = BOARDS_OUT / board / f"{state}.{theme}.en.png"
                self.assertTrue(portrait.is_file(), str(portrait))
                self.assertEqual(png_header(portrait)[:2], (684, 1216))
                if board == "reading-page":
                    wide = BOARDS_OUT / board / f"{state}.{theme}.en.landscape.png"
                    self.assertTrue(wide.is_file(), str(wide))
                    self.assertEqual(png_header(wide)[:2], (1216, 684))
                else:
                    self.assertFalse((BOARDS_OUT / board / f"{state}.{theme}.en.landscape.png").exists())

    def test_a4_two_renders_are_pixel_identical(self):
        first, second = QA / "det-a", QA / "det-b"
        for out in (first, second):
            shutil.rmtree(out, ignore_errors=True)
            out.mkdir(parents=True)
            done = sim("render", "--out", str(out), timeout=600)
            self.assertEqual(done.returncode, 0, done.stderr[-1500:])
        names = sorted(p.relative_to(first).as_posix() for p in first.rglob("*") if p.is_file())
        self.assertGreater(len(names), 500)
        self.assertEqual(names, sorted(p.relative_to(second).as_posix() for p in second.rglob("*") if p.is_file()))
        different = [n for n in names if (first / n).read_bytes() != (second / n).read_bytes()]
        self.assertEqual(different, [])
        # The same renders as the board run wrote.
        RealRun.get()
        again = [n for n in names if n.endswith(".png") and (BOARDS_OUT / n).is_file()
                 and (BOARDS_OUT / n).read_bytes() != (first / n).read_bytes()]
        self.assertEqual(again, [])


def fix_row_hash(root, board):
    table = approval_rows(root)
    table[board][4] = sha(Path(root) / "docs/dink/boards" / board / "manifest.sha256")
    write_rows(root, table)


def output(done):
    return done.stdout + done.stderr


class Approvals(unittest.TestCase):
    def test_a22_approved_gate_on_the_finished_branch(self):
        done = boards_script("--approved", timeout=1800)
        self.assertEqual(done.returncode, 0, output(done)[-2000:])
        table = approval_rows(REPO)
        self.assertEqual(sorted(table), sorted(BOARDS))
        self.assertEqual({cells[1] for cells in table.values()}, {"approved"})

    def test_a22_approved_names_a_board_without_a_row_or_pending(self):
        root = light_scratch(self)
        env = with_real_sim()
        control = boards_script("--approved", cwd=root, env=env, timeout=900)
        self.assertEqual(control.returncode, 0, output(control)[-2000:])
        table = approval_rows(root)
        del table["library"]
        write_rows(root, table)
        missing = boards_script("--approved", cwd=root, env=env, timeout=900)
        self.assertNotEqual(missing.returncode, 0, output(missing)[-1500:])
        self.assertRegex(output(missing), r"(?<![A-Za-z0-9-])library(?![A-Za-z0-9-])")
        table = approval_rows(REPO)
        table["settings"][1] = "pending"
        write_rows(root, table)
        pending = boards_script("--approved", cwd=root, env=env, timeout=900)
        self.assertNotEqual(pending.returncode, 0, output(pending)[-1500:])
        self.assertRegex(output(pending), r"(?<![A-Za-z0-9-])settings(?![A-Za-z0-9-])")

    def test_a23_check_catches_bad_records_without_a_token_change(self):
        env = with_real_sim()

        def mutated(change, board="home"):
            root = light_scratch(self)
            folder = root / "docs/dink/boards" / board
            change(folder)
            fix_row_hash(root, board)
            return boards_script("--no-build", "--check", cwd=root, env=env, timeout=900)

        root = light_scratch(self)
        control = boards_script("--no-build", "--check", cwd=root, env=env, timeout=900)
        self.assertEqual(control.returncode, 0, output(control)[-1500:])

        # A row whose hash does not match its manifest.
        root = light_scratch(self)
        table = approval_rows(root)
        digest = table["home"][4]
        table["home"][4] = digest[:-1] + ("0" if digest[-1] != "0" else "1")
        write_rows(root, table)
        done = boards_script("--no-build", "--check", cwd=root, env=env, timeout=900)
        self.assertNotEqual(done.returncode, 0, output(done)[-1500:])
        self.assertIn("home", output(done))

        # A catalogued state without a committed image.
        def drop_image(folder):
            (folder / "populated.light.en.png").unlink()
            manifest = folder / "manifest.sha256"
            kept = [line for line in manifest.read_text(encoding="utf-8").splitlines()
                    if "populated.light.en.png" not in line]
            manifest.write_text(chr(10).join(kept) + chr(10), encoding="utf-8", newline=chr(10))

        done = mutated(drop_image)
        self.assertNotEqual(done.returncode, 0, output(done)[-1500:])
        self.assertIn("populated.light.en", output(done))

        # A committed image whose hash differs from its manifest entry.
        def spoil_entry(folder):
            manifest = folder / "manifest.sha256"
            lines = manifest.read_text(encoding="utf-8").splitlines()
            first = lines[0]
            lines[0] = ("0" if first[0] != "0" else "1") + first[1:]
            manifest.write_text(chr(10).join(lines) + chr(10), encoding="utf-8", newline=chr(10))
            return first.split()[-1].lstrip("*")

        names = {}

        def spoil_and_remember(folder):
            names["image"] = spoil_entry(folder)

        done = mutated(spoil_and_remember)
        self.assertNotEqual(done.returncode, 0, output(done)[-1500:])
        self.assertIn(names["image"], output(done))

        # An image committed for a state the catalogue does not have.
        def add_ghost(folder):
            shutil.copyfile(folder / "populated.light.en.png", folder / "ghost-state.light.en.png")
            manifest = folder / "manifest.sha256"
            line = sha(folder / "ghost-state.light.en.png") + "  ghost-state.light.en.png"
            manifest.write_text(manifest.read_text(encoding="utf-8") + line + chr(10), encoding="utf-8",
                                newline=chr(10))

        done = mutated(add_ghost)
        self.assertNotEqual(done.returncode, 0, output(done)[-1500:])
        self.assertIn("ghost-state", output(done))

    def approve_with_injection(self, sed_command, board):
        real = str(REPO / SIM)
        root = light_scratch(self)
        wrapper = root / "wrapper-sim"
        wrapper.write_text(
            "#!/usr/bin/env bash" + chr(10)
            + '"$REAL_SIM" "$@" || exit $?' + chr(10)
            + 'if [ "$1" = render ]; then' + chr(10)
            + '  for f in "$3/' + board + '"/*.json; do ' + sed_command + ' "$f"; done' + chr(10)
            + "fi" + chr(10),
            encoding="utf-8", newline=chr(10))
        wrapper.chmod(0o755)
        env = clean_env()
        env["DINK_SIM"] = str(wrapper)
        env["REAL_SIM"] = real
        # Remove the board's approval so that a copy would show.
        table = approval_rows(root)
        del table[board]
        write_rows(root, table)
        shutil.rmtree(root / "docs/dink/boards" / board)
        git(root, "add", "-A")
        git(root, "commit", "-q", "-m", "no approval")
        return root, env

    def snapshot(self, root):
        return sorted((p.relative_to(root).as_posix(), sha(p)) for p in (root / "docs/dink/boards").rglob("*")
                      if p.is_file())

    def test_a24_approve_refuses_a_truncation_or_ergonomics_failure(self):
        # Control: with no failure injected the approval copies the board.
        root, env = self.approve_with_injection("true", "home")
        done = boards_script("--approve", "home", "--words", "qa control", cwd=root, env=env, timeout=900)
        self.assertEqual(done.returncode, 0, output(done)[-1500:])
        self.assertTrue((root / "docs/dink/boards/home/manifest.sha256").is_file())
        cases = [
            ("home", "sed -i 's/\"truncatedLabels\":\\[\\]/\"truncatedLabels\":[4]/'"),
            ("library", "sed -i '0,/\"hit\":\\[[0-9]*,[0-9]*,[0-9]*,[0-9]*\\]/s//\"hit\":[0,0,40,40]/'"),
        ]
        for board, sed in cases:
            with self.subTest(board=board):
                root, env = self.approve_with_injection(sed, board)
                before = self.snapshot(root)
                done = boards_script("--approve", board, "--words", "qa refusal", cwd=root, env=env, timeout=900)
                self.assertNotEqual(done.returncode, 0, output(done)[-1500:])
                self.assertEqual(self.snapshot(root), before)
                self.assertFalse((root / "docs/dink/boards" / board).exists())
                self.assertNotIn(board, approval_rows(root))


class TokenChange(unittest.TestCase):
    """One token, chrome smoothing, changed in a scratch tree that builds its own simulator."""

    done = None

    @classmethod
    def setUpClass(cls):
        copies = ["src/dink", "test/dink", "tools/dink", "docs/dink/boards", "lib/miniz", "platformio.ini"]
        scratch = scratch_tree(cls, copies, links=("freeink-sdk", ".venv"))
        cls.root = scratch
        cls.head = git(scratch, "rev-parse", "HEAD")
        cls.before = approval_rows(scratch)
        tokens = scratch / TOKENS
        text = tokens.read_text(encoding="utf-8")
        changed = text.replace("kChromeSmooth = true;", "kChromeSmooth = false;")
        assert changed != text
        tokens.write_text(changed, encoding="utf-8", newline=chr(10))
        cls.check = boards_script("--check", cwd=scratch)
        cls.off = scratch / "build/dink/boards"
        cls.fresh_diff = sorted(p.name for p in (cls.off / "diff").rglob("*.png")) if (cls.off / "diff").is_dir() else []
        cls.differing = re.findall(
            r"(?m)^boards: ([a-z-]+): ([^ ]+[.]png): ([0-9]+) pixels differ, box ([0-9]+),([0-9]+) ([0-9]+)x([0-9]+)$",
            output(cls.check))
        cls.stale = sorted({board for board, *_ in cls.differing})
        cls.snapshot_off = None

    @classmethod
    def tearDownClass(cls):
        pass

    def test_a23_token_change_is_caught_and_pictured(self):
        self.assertNotEqual(self.check.returncode, 0, output(self.check)[-2000:])
        self.assertTrue(self.differing, output(self.check)[-2000:])
        self.assertIn("home", self.stale)
        for board, image, pixels, x, y, w, h in self.differing:
            self.assertIn(board, BOARDS)
            self.assertGreater(int(pixels), 0, image)
            self.assertGreater(int(w) * int(h), 0, image)
        self.assertTrue(self.fresh_diff, "no image under build/dink/boards/diff/")
        self.assertGreaterEqual(len(self.fresh_diff), 2 * len(self.differing) // 2)

    def test_a31_update_makes_check_green_and_rows_pending(self):
        root = self.root
        self.assertTrue(self.stale)
        update = boards_script("--no-build", "--update", *self.stale, cwd=root)
        self.assertEqual(update.returncode, 0, output(update)[-2000:])
        again = boards_script("--no-build", "--check", cwd=root)
        self.assertEqual(again.returncode, 0, output(again)[-2000:])
        after = approval_rows(root)
        for board in self.stale:
            self.assertEqual(after[board][1], "pending", board)
            self.assertEqual(after[board][2:4], self.before[board][2:4], board)
            self.assertEqual(after[board][5], self.head, board)
        gate = boards_script("--no-build", "--approved", cwd=root)
        self.assertNotEqual(gate.returncode, 0, output(gate)[-2000:])
        for board in self.stale:
            self.assertRegex(output(gate), r"(?<![A-Za-z0-9-])" + re.escape(board) + r"(?![A-Za-z0-9-])")

    def test_a7_chrome_is_black_or_white_outside_image_and_text_rectangles(self):
        off = self.off
        self.assertTrue(off.is_dir())
        RealRun.get()
        images = sorted(p for p in off.rglob("*.png") if "diff" not in p.parts and "approved" not in p.parts)
        self.assertGreater(len(images), 500)
        bad, with_image_rects = [], 0
        for image in images:
            relative = image.relative_to(off)
            record = json.loads(image.with_suffix(".json").read_text(encoding="utf-8"))
            images_r, text_r = rects_of(record)
            with_image_rects += bool(images_r)
            for row in outside(png_rows(image), images_r + text_r):
                if row.translate(DROP_BLACK_WHITE):
                    bad.append(relative.as_posix())
                    break
        self.assertEqual(bad, [])
        self.assertGreater(with_image_rects, 10)
        # The record equals that of the board image, for every state and language.
        different = []
        for record_path in off.rglob("*.json"):
            relative = record_path.relative_to(off)
            if "diff" in relative.parts or "approved" in relative.parts:
                continue
            board_record = BOARDS_OUT / relative
            if not board_record.is_file() or json.loads(record_path.read_text(encoding="utf-8")) != json.loads(
                    board_record.read_text(encoding="utf-8")):
                different.append(relative.as_posix())
        self.assertEqual(different, [])


def rects_of(record):
    return [tuple(r) for r in record["imageRects"]], [tuple(r) for r in record["textRects"]]


def outside(rows, rects):
    """The pixels of a frame outside the rectangles, row by row."""
    for y, row in enumerate(rows):
        spans = sorted((x, x + w) for x, top, w, h in rects if top <= y < top + h)
        if not spans:
            yield row
            continue
        kept, at = [], 0
        for start, end in spans:
            kept.append(row[at:max(at, start)])
            at = max(at, end)
        kept.append(row[at:])
        yield "".join(kept)


def crop(rows, rect):
    x, y, w, h = rect
    return [row[x:x + w] for row in rows[y:y + h]]


DROP_BLACK_WHITE = {ord("0"): None, ord("f"): None}


class Smoothing(unittest.TestCase):
    def test_a7_image_rectangles_match_across_themes_and_home_has_gray_chrome(self):
        RealRun.get()
        compared = 0
        for light in sorted(BOARDS_OUT.glob("*/*.light.en.png")):
            night = light.with_name(light.name.replace(".light.", ".night."))
            record = json.loads(light.with_suffix(".json").read_text(encoding="utf-8"))
            images_r, _ = rects_of(record)
            if not images_r:
                continue
            a, b = png_rows(light), png_rows(night)
            for rect in images_r:
                self.assertEqual(crop(a, rect), crop(b, rect), f"{light.name} {rect}")
                compared += 1
        self.assertGreater(compared, 10)
        home = BOARDS_OUT / "home/populated.light.en.png"
        record = json.loads(home.with_suffix(".json").read_text(encoding="utf-8"))
        images_r, text_r = rects_of(record)
        grays = "".join(outside(png_rows(home), images_r + text_r))
        self.assertTrue(set(grays) & set("123456789abcde"), "no chrome pixel between level 1 and level 14")


def lint(files):
    """Run the source-rules lint over a scratch root holding the given files."""
    root = Path(tempfile.mkdtemp(prefix="dink-lint-"))
    try:
        for relative, text in files.items():
            path = root / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8", newline=chr(10))
        done = subprocess.run([sys.executable, str(REPO / LINT), "--root", str(root)], capture_output=True,
                              text=True, encoding="utf-8", errors="replace", timeout=300)
        return done
    finally:
        stubs.remove(root)


def tokens():
    text = (REPO / TOKENS).read_text(encoding="utf-8")
    return {name: int(value) for name, value in re.findall(r"constexpr [a-z0-9_]+ (k[A-Za-z0-9]+) = ([0-9]+);", text)}


def records():
    RealRun.get()
    for path in sorted(BOARDS_OUT.glob("*/*.json")):
        yield path.relative_to(BOARDS_OUT).as_posix(), json.loads(path.read_text(encoding="utf-8"))


class Tokens(unittest.TestCase):
    def test_a5_tokens_hold_the_product_spec_values(self):
        found = tokens()
        expected = {
            "kTouchTarget": 104, "kTargetGap": 16, "kTextCaption": 26, "kTextBody": 34, "kTextTitle": 44,
            "kTextHeading": 56, "kScreenMargin": 32, "kReaderTextMin": 28, "kReaderTextMax": 72,
            "kReaderTextStep": 2, "kReaderTextDefault": 44, "kReaderMarginMin": 24, "kReaderMarginMax": 96,
            "kEdgeDeadBand": 24,
        }
        for name, value in expected.items():
            self.assertEqual(found.get(name), value, name)

    def test_a27_one_fixed_text_scale_and_no_ui_text_size_setting(self):
        text = (REPO / TOKENS).read_text(encoding="utf-8")
        sizes = re.findall(r"constexpr uint16_t (kText[A-Z][a-z]+) = ([0-9]+);", text)
        self.assertEqual(sorted(value for _, value in sizes), ["26", "34", "44", "56"])
        self.assertEqual(max(int(value) for _, value in sizes), 56)
        pattern = re.compile(r"(?i)text size|font size|interface size|ui size|display size|zoom")
        for name, record in records():
            if not name.startswith(("settings/groups", "settings/page-")) or name.startswith("settings/page-reading"):
                continue
            for label in record["labels"]:
                self.assertIsNone(pattern.search(label["text"]), f"{name}: {label['text']}")


class Lint(unittest.TestCase):
    def test_a6_raw_value_lint(self):
        clean = "namespace dink { inline int f(int a) { return a + 2; } }" + chr(10)
        control = lint({"src/dink/screens/Good.cpp": clean, "src/dink/ui/components/Good.h": clean})
        self.assertEqual(control.returncode, 0, output(control))
        for relative in ("src/dink/screens/Bad.cpp", "src/dink/ui/components/Bad.h"):
            with self.subTest(relative=relative):
                bad = lint({relative: "namespace dink { inline int f() { return 7; } }" + chr(10)})
                self.assertNotEqual(bad.returncode, 0, output(bad))
                self.assertIn(relative, output(bad))
                colour = lint({relative: "namespace dink { struct S { freeink::ui::Color c; }; }" + chr(10)})
                self.assertNotEqual(colour.returncode, 0, output(colour))
                self.assertIn(relative, output(colour))
        real = subprocess.run([sys.executable, str(REPO / LINT), "--root", str(REPO)], capture_output=True,
                              text=True, encoding="utf-8", errors="replace", timeout=600)
        self.assertEqual(real.returncode, 0, output(real))

    def test_a8_view_and_renderer_source_rules(self):
        cases = {
            "an Arduino header": ("src/dink/ui/Bad.cpp", "#include <Arduino.h>"),
            "an ESP-IDF header": ("src/dink/screens/Bad.cpp", "#include <esp_system.h>"),
            "a hardware-layer header": ("src/dink/ui/Bad.h", '#include "HalDisplay.h"'),
            "an upstream src header": ("src/dink/screens/Bad.h", '#include "CrossPointSettings.h"'),
            "a dynamically initialised global": ("src/dink/ui/Bad.cpp", "int g = compute();"),
            "a float": ("src/dink/screens/Bad.cpp", "float scale = 1;"),
            "a double": ("src/dink/ui/Bad.h", "inline double ratio();"),
            "the GRAY16 define": ("src/dink/ui/Bad.h", "#define FREEINK_UI_GRAY16 1"),
            "a simulator float": ("tools/dink/simulator/Bad.cpp", "float scale = 1;"),
            "a test double": ("test/dink/Bad.cpp", "double ratio = 1;"),
        }
        control = lint({"src/dink/ui/Ok.h": "#pragma once" + chr(10) + "#include <cstdint>" + chr(10),
                        "src/dink/screens/Ok.cpp": "#include <cstdint>" + chr(10) + "static const int kCount = 2;" + chr(10)})
        self.assertEqual(control.returncode, 0, output(control))
        for label, (relative, body) in cases.items():
            with self.subTest(label):
                done = lint({relative: body + chr(10)})
                self.assertNotEqual(done.returncode, 0, output(done))
                self.assertIn(relative, output(done))
        for folder in ("src/dink/ui", "src/dink/screens"):
            for path in (REPO / folder).rglob("*"):
                if path.suffix not in (".h", ".cpp"):
                    continue
                code = re.sub(r"//[^" + chr(10) + "]*|/[*].*?[*]/", "", path.read_text(encoding="utf-8"), flags=re.S)
                self.assertIsNone(re.search(r"(?<![A-Za-z0-9_])(float|double)(?![A-Za-z0-9_])", code), str(path))
                self.assertIsNone(re.search(r"#include [<]Arduino[.]h[>]|#define[ ]+FREEINK_UI_GRAY16", code), str(path))

    def test_a10_screens_call_no_drawing_primitive(self):
        control = lint({"src/dink/screens/Ok.cpp": "void f() { drawButton(c, r, p); }" + chr(10)})
        self.assertEqual(control.returncode, 0, output(control))
        for call in ("canvas.fill(r)", "target->text(r)", "canvas.stroke(r)", "canvas.line(a, b)", "canvas.image(r)",
                     "canvas.triangle(a, b, c)", "canvas.bitmap(r)", "canvas.readingText(r)", "canvas.cover(r)"):
            with self.subTest(call=call):
                done = lint({"src/dink/screens/Bad.cpp": "void f() { " + call + "; }" + chr(10)})
                self.assertNotEqual(done.returncode, 0, output(done))
                self.assertIn("src/dink/screens/Bad.cpp", output(done))
        real = subprocess.run([sys.executable, str(REPO / LINT), "--root", str(REPO)], capture_output=True,
                              text=True, encoding="utf-8", errors="replace", timeout=600)
        self.assertEqual(real.returncode, 0, output(real))

    def test_a17_pager_not_scroll_and_no_time_input(self):
        paged = 0
        for name, record in records():
            if not name.endswith(".light.en.json"):
                continue
            texts = [label["text"] for label in record["labels"]]
            self.assertFalse(record["scrollIndicator"], name)
            counts = [int(t.split()[-1].replace(",", "")) for t in texts if re.fullmatch(r"Page [0-9]+ of [0-9,]+", t)]
            if any(c > 1 for c in counts):
                self.assertTrue(record["pager"], name)
                paged += 1
            if name.startswith(("library/populated-list", "library/worst-case", "library/filter-")):
                self.assertTrue(record["pager"], name)
        self.assertGreaterEqual(paged, 4)
        for body in ("#include <chrono>", "inline long now() { return millis(); }", "#include <ctime>"):
            with self.subTest(body=body):
                done = lint({"src/dink/screens/Bad.cpp": body + chr(10)})
                self.assertNotEqual(done.returncode, 0, output(done))
                self.assertIn("src/dink/screens/Bad.cpp", output(done))


class Records(unittest.TestCase):
    def test_a11_targets_are_104_square_and_16_apart(self):
        failures, seen = [], 0
        for name, record in records():
            targets = record["targets"]
            plain = [t for t in targets if not t["key"]]
            for t in plain:
                seen += 1
                x, y, w, h = t["hit"]
                if w < 104 or h < 104:
                    failures.append(f"{name}: {t['hit']} is smaller than 104x104")
            for i, a in enumerate(plain):
                for b in plain[i + 1:]:
                    if a["layer"] != b["layer"]:
                        continue
                    ax, ay, aw, ah = a["hit"]
                    bx, by, bw, bh = b["hit"]
                    dx = max(0, bx - (ax + aw), ax - (bx + bw))
                    dy = max(0, by - (ay + ah), ay - (by + bh))
                    if max(dx, dy) < 16:
                        failures.append(f"{name}: {a['hit']} and {b['hit']} are closer than 16")
        self.assertGreater(seen, 500)
        self.assertEqual(failures, [])

    def test_a15_no_fixed_label_is_truncated(self):
        checked, truncated = 0, []
        for name, record in records():
            checked += 1
            if record["truncatedLabels"]:
                truncated.append((name, record["truncatedLabels"]))
        self.assertGreater(checked, 500)
        self.assertEqual(truncated, [])

    def test_a30_keyboard_is_qwerty_ten_per_row_full_width(self):
        record = json.loads((BOARDS_OUT / "components/search-keyboard-default.light.en.json").read_text(encoding="utf-8"))
        keys = [t for t in record["targets"] if t["key"]]
        rows = {}
        for key in keys:
            rows.setdefault(key["hit"][1], []).append(key)
        self.assertEqual(len(rows), 4)
        glyphs = []
        for y, row in sorted(rows.items()):
            row.sort(key=lambda t: t["hit"][0])
            self.assertEqual(len(row), 10, y)
            self.assertEqual(row[0]["hit"][0], 0)
            self.assertEqual(row[-1]["hit"][0] + row[-1]["hit"][2], 684)
            for a, b in zip(row, row[1:]):
                self.assertEqual(a["hit"][0] + a["hit"][2], b["hit"][0])
            for key in row:
                self.assertGreaterEqual(key["hit"][2], 64)
                self.assertGreaterEqual(key["hit"][3], 104)
            letters = ""
            for key in row:
                kx, ky, kw, kh = key["hit"]
                inside = [l["text"] for l in record["labels"]
                          if kx <= l["rect"][0] + l["rect"][2] // 2 < kx + kw and ky <= l["rect"][1] + l["rect"][3] // 2 < ky + kh]
                letters += "".join(inside)
            glyphs.append(letters)
        text = "".join(glyphs).lower()
        for run in ("qwertyuiop", "asdfghjkl", "zxcvbnm"):
            self.assertIn(run, text)
        self.assertTrue(all(ord(c) < 128 for c in text), text)


class Catalogue(unittest.TestCase):
    COMPONENT_STATES = {
        "status-strip": 3, "tab-bar": 4, "hero-card": 3, "cover-tile": 4, "book-row": 3, "segmented-filter": 4,
        "pager": 5, "sheet": 1, "slider-row": 4, "setting-row": 5, "toast": 3, "inline-progress": 3,
        "empty-state": 3, "button": 13, "header-bar": 5, "confirm-dialog": 3, "search-keyboard": 4,
    }
    SCREEN_STATES = {
        "home": [("populated",), ("first", "use"), ("nothing", "progress"), ("one", "book"), ("worst", "case"),
                 ("loading",), ("indexing",), ("error",), ("undo",), ("battery", "low"), ("battery", "charging"),
                 ("focus", "continue"), ("focus", "tile"), ("focus", "tab"), ("pressed",)],
        "library": [("populated", "list"), ("populated", "grid"), ("filter", "unread"), ("filter", "finished"),
                    ("filter", "all"), ("sort",), ("folders",), ("search", "results"), ("search", "none"),
                    ("empty", "first"), ("empty", "filtered"), ("indexing",), ("loading",), ("worst", "case"),
                    ("error",), ("focus", "row"), ("focus", "filter"), ("pressed", "row")],
        "reading-page": [("reading",), ("footer", "percent"), ("footer", "hidden"), ("28",), ("44",), ("72",),
                         ("margin", "24"), ("margin", "96"), ("en",), ("vi",), ("chapter",), ("image",),
                         ("bookmarked",), ("worst", "case"), ("loading",), ("error",)],
        "reader-chrome": [("shown",), ("long", "title"), ("bookmarked",), ("scrubbing",), ("no", "chapters"),
                          ("focus", "back"), ("focus", "scrubber"), ("focus", "text"), ("pressed", "contents")],
        "quick-panel": [("open", "home"), ("open", "reading"), ("min",), ("mid",), ("max",), ("light", "off"),
                        ("wifi", "off"), ("wifi", "connecting"), ("wifi", "on"), ("night", "off"), ("night", "on"),
                        ("refresh", "pressed"), ("error",), ("worst", "case"), ("focus", "slider"),
                        ("focus", "toggle")],
        "book-sheet": [("in", "progress"), ("unread",), ("finished",), ("details",), ("delete",), ("worst", "case"),
                       ("focus",), ("pressed",)],
        "text-sheet": [("open",), ("limit", "min"), ("limit", "max"), ("worst", "case"), ("applying",), ("focus",),
                       ("pressed",)],
        "settings": [("groups",), ("page", "reading"), ("page", "display"), ("page", "controls"),
                     ("page", "library"), ("page", "network"), ("page", "device"), ("changing", "choice"),
                     ("changing", "toggle"), ("changing", "stepper"), ("worst", "case"), ("focus", "group"),
                     ("focus", "row"), ("pressed",)],
        "first-run-setup": [("language",), ("font",), ("tap", "zones"), ("last", "step"), ("focus",)],
        "sleep-screen": [("cover",), ("chosen", "image"), ("placeholder",), ("long", "title"), ("no", "book"),
                         ("low", "battery")],
        "no-sd-card": [("no", "card"), ("unreadable",)],
        "low-battery": [("too", "low"), ("charging",)],
        "crash-report": [("restarted",), ("boot", "loop")],
        "firmware-update": [("found",), ("installing",), ("updated",), ("failed",), ("invalid",)],
    }

    @staticmethod
    def by_board():
        boards = {}
        for entry in catalogue():
            board, state = entry.split("/")
            boards.setdefault(board, []).append(state)
        return boards

    def test_a12_the_catalogue_holds_fifteen_boards_with_every_named_state(self):
        boards = self.by_board()
        self.assertEqual(sorted(boards), sorted(BOARDS))
        for screen, wanted in self.SCREEN_STATES.items():
            free = list(boards[screen])
            for tokens_ in wanted:
                match = next((s for s in free if all(t in s.split("-") or t in s for t in tokens_)), None)
                self.assertIsNotNone(match, f"{screen}: no state for {tokens_} among {free}")
                free.remove(match)

    def test_a9_components_board_shows_each_component_in_each_state_in_both_themes(self):
        states = self.by_board()["components"]
        for component, count in self.COMPONENT_STATES.items():
            names = [s for s in states if s == component or s.startswith(component + "-")]
            self.assertEqual(len(names), count, f"{component}: {names}")
            for state in names:
                for theme in THEMES:
                    self.assertTrue((BOARDS_OUT / "components" / f"{state}.{theme}.en.png").is_file(), state)

    def test_a19_component_set_is_the_thirteen_plus_four(self):
        names = {s for s in self.by_board()["components"] if s != "basics"}
        shown = {c for c in self.COMPONENT_STATES if any(n == c or n.startswith(c + "-") for n in names)}
        self.assertEqual(len(shown), 17)
        for added in ("button", "header-bar", "confirm-dialog", "search-keyboard"):
            self.assertIn(added, shown)
        unexplained = [n for n in names if not any(n == c or n.startswith(c + "-") for c in self.COMPONENT_STATES)]
        self.assertEqual(unexplained, [])

    def test_a13_matrix_answers_every_catalogue_state_for_every_screen(self):
        RealRun.get()
        page = (BOARDS_OUT / "matrix.html").read_text(encoding="utf-8")
        self.assertIn("matrix.html", (BOARDS_OUT / "index.html").read_text(encoding="utf-8"))
        boards = self.by_board()
        rows = {m.group(1): m.group(2) for m in re.finditer(r'<tr id="([a-z-]+)">(.*?)</tr>', page, re.S)}
        self.assertEqual(sorted(rows), sorted(SCREENS))
        columns = ["loading", "empty", "populated", "worst case", "error", "offline", "low battery", "no SD card", "indexing"]
        header = re.findall(r"<th>([^<]+)</th>", re.search(r"<tr><th>Screen</th>.*?</tr>", page, re.S).group(0))[1:]
        self.assertEqual(header, columns)
        for screen, row in rows.items():
            cells = re.findall(r"<td>(.*?)</td>", row, re.S)
            self.assertEqual(len(cells), 9, screen)
            for column, cell in zip(columns, cells):
                links = re.findall(r'href="([a-z-]+)[.]html#([a-z0-9-]+)"', cell)
                if links:
                    for board, state in links:
                        self.assertIn(state, boards[board], f"{screen}/{column}")
                else:
                    text = re.sub(r"<[^>]+>", "", cell).strip()
                    self.assertGreaterEqual(len(text), 20, f"{screen}/{column}: {text!r}")
                    if text.startswith(("none", "deferred")):
                        self.assertRegex(text, r"^(none|deferred to [^:]+): .{8,}", f"{screen}/{column}")

    def test_a29_populated_and_worst_case_states_are_in_vietnamese_with_both_strings(self):
        RealRun.get()
        page = (BOARDS_OUT / "matrix.html").read_text(encoding="utf-8")
        columns = ["loading", "empty", "populated", "worst case", "error", "offline", "low battery", "no SD card", "indexing"]
        wanted = set()
        for screen, row in re.findall(r'<tr id="([a-z-]+)">(.*?)</tr>', page, re.S):
            cells = re.findall(r"<td>(.*?)</td>", row, re.S)
            for column in ("populated", "worst case"):
                for board, state in re.findall(r'href="([a-z-]+)[.]html#([a-z0-9-]+)"', cells[columns.index(column)]):
                    wanted.add((board, state))
        self.assertGreater(len(wanted), 20)
        missing = [(b, s, t) for b, s in sorted(wanted) for t in THEMES
                   if not (BOARDS_OUT / b / f"{s}.{t}.vi.png").is_file()]
        self.assertEqual(missing, [])
        import html
        copy = (BOARDS_OUT / "copy.html").read_text(encoding="utf-8")
        table = {int(i): (html.unescape(en).strip(), html.unescape(vi).strip()) for i, en, vi in re.findall(
            r'<tr id="string-([0-9]+)"><th>[0-9]+</th><td>(.*?)</td><td lang="vi">(.*?)</td>', copy, re.S)}
        self.assertGreater(len(table), 50)
        used = set()
        for name, record in records():
            for label in record["labels"]:
                if label["stringId"] >= 0:
                    used.add(label["stringId"])
        self.assertGreater(len(used), 50)
        for string_id in sorted(used):
            self.assertIn(string_id, table)
            self.assertTrue(table[string_id][0], string_id)
            self.assertTrue(table[string_id][1], string_id)

    def test_a14_worst_case_states_are_built_from_the_dataset(self):
        import unicodedata
        RealRun.get()
        library = json.loads((BOARDS_OUT / "library/worst-case.light.en.json").read_text(encoding="utf-8"))
        texts = [l["text"] for l in library["labels"]]
        pager = [t for t in texts if re.fullmatch(r"Page 1 of [0-9,]+", t)]
        self.assertEqual(len(pager), 1, texts)
        pages = int(pager[0].split()[-1].replace(",", ""))
        per_page = -(-5000 // pages)
        self.assertTrue(3 <= per_page <= 12, (pages, per_page))
        self.assertTrue([l for l in library["labels"] if l["missingGlyphs"] >= 1], "no missing-glyph box")
        everything = []
        for name, record in records():
            if name.startswith(("library/worst-case", "home/worst-case", "sleep-screen/long-title", "book-sheet/worst-case")):
                everything += record["labels"]
        self.assertTrue([l for l in everything if l["ellipsised"]], "no cut title")
        decomposed = [l for name, record in records() for l in record["labels"]
                      if any(unicodedata.combining(c) for c in l["text"])]
        self.assertTrue(decomposed, "no decomposed Vietnamese title")


class Surface(unittest.TestCase):
    def test_a3_unknown_names_exit_non_zero_list_valid_names_and_write_nothing(self):
        cases = [("--board", "nosuch-screen", "home"), ("--board", "home", "--state", "nosuch-state", "populated"),
                 ("--board", "home", "--theme", "nosuch-theme", "night"), ("--board", "home", "--lang", "nosuch-lang", "vi")]
        for case in cases:
            *arguments, listed = case
            with self.subTest(arguments=arguments):
                out = QA / "unknown"
                shutil.rmtree(out, ignore_errors=True)
                out.mkdir(parents=True)
                done = sim("render", "--out", str(out), *arguments)
                self.assertNotEqual(done.returncode, 0, output(done))
                self.assertIn(listed, output(done))
                self.assertEqual(list(out.rglob("*.png")), [])

    def test_a3_missing_bundled_font_exits_non_zero_and_names_the_file(self):
        for missing in ("Bitter-wght.ttf", "Literata-Regular.ttf"):
            with self.subTest(missing=missing):
                fonts = QA / "fonts-without-one"
                out = QA / "missing-font"
                for folder in (fonts, out):
                    shutil.rmtree(folder, ignore_errors=True)
                shutil.copytree(REPO / "src/dink/assets/fonts", fonts)
                (fonts / missing).unlink()
                out.mkdir(parents=True)
                done = bash('source tools/dink/env.sh && DINK_FONT_DIR="$1" exec "${@:2}"',
                            args=[str(fonts), str(REPO / SIM), "render", "--out", str(out), "--board", "home"])
                self.assertNotEqual(done.returncode, 0, output(done))
                self.assertIn(missing, output(done))
                self.assertEqual(list(out.rglob("*.png")), [])

    def test_a26_firmware_budget_hooks_and_submodule(self):
        firmware = REPO / "build/dink/firmware/firmware.bin"
        if not firmware.is_file():
            self.skipTest("no firmware build on disk")
        done = bash('source tools/dink/env.sh && python tools/dink/firmware_budget.py --baseline docs/dink/baseline/e1-firmware-size.txt --bin build/dink/firmware/firmware.bin --limit 4096')
        self.assertEqual(done.returncode, 0, output(done))
        audit = bash("source tools/dink/env.sh && python tools/dink/hooks-audit")
        self.assertEqual(audit.returncode, 0, output(audit))
        changed = subprocess.run(["git", "diff", "--name-only", "a2ce5312", "HEAD", "--", "freeink-sdk", ".gitmodules"],
                                 cwd=REPO, capture_output=True, text=True).stdout.strip()
        self.assertEqual(changed, "")

    def test_a32_font_options_match_platformio(self):
        done = bash("source tools/dink/env.sh && dink_pio project config --json-output > build/dink/qa-scratch/pio.json")
        self.assertEqual(done.returncode, 0, output(done))
        config = json.loads((QA / "pio.json").read_text(encoding="utf-8"))
        flags = []
        for section, items in config:
            if section == "env:metalio_eink4_plus":
                for key, value in items:
                    if key == "build_flags":
                        flags = value if isinstance(value, list) else [value]
        wanted = sorted(re.sub(r"^-D", "", f) for f in flags if f.startswith("-DFREEINK_FONT_"))
        self.assertTrue(wanted)
        compiled = sim("font-options")
        self.assertEqual(compiled.returncode, 0, output(compiled))
        self.assertEqual(sorted(l.strip() for l in compiled.stdout.splitlines() if l.strip()), wanted)
        tool = "python tools/dink/simulator/font_options.py --ini platformio.ini --env metalio_eink4_plus --compare "
        same = bash("source tools/dink/env.sh && " + tool + "build/dink/qa-scratch/pio.json")
        self.assertEqual(same.returncode, 0, output(same))
        name, value = wanted[0].split("=")
        changed = config
        for section, items in changed:
            if section == "env:metalio_eink4_plus":
                for item in items:
                    if item[0] == "build_flags":
                        item[1] = [f.replace(wanted[0], name + "=" + ("0" if value != "0" else "1")) for f in item[1]]
        (QA / "pio-changed.json").write_text(json.dumps(changed), encoding="utf-8")
        differs = bash("source tools/dink/env.sh && " + tool + "build/dink/qa-scratch/pio-changed.json")
        self.assertNotEqual(differs.returncode, 0, output(differs))
        self.assertIn(name, output(differs))

    def test_a33_font_folder_holds_only_role_fonts_and_licences(self):
        folder = REPO / "src/dink/assets/fonts"
        fonts = sorted(p.name for p in folder.iterdir() if p.suffix.lower() in (".ttf", ".otf", ".woff", ".woff2"))
        self.assertEqual(fonts, ["Bitter-wght.ttf", "Literata-Regular.ttf"])
        names = [p.name for p in folder.iterdir()]
        licences = []
        for family in ("Bitter", "Literata"):
            licence = [n for n in names if "OFL" in n and family in n]
            self.assertEqual(len(licence), 1, names)
            self.assertIn("SIL OPEN FONT LICENSE", (folder / licence[0]).read_text(encoding="utf-8", errors="replace").upper())
            licences += licence
        self.assertEqual(sorted(names), sorted(fonts + licences), names)


if __name__ == "__main__":
    unittest.main()
