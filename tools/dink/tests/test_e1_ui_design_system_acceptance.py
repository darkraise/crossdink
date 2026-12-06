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


if __name__ == "__main__":
    unittest.main()
