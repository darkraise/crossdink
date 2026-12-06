import datetime
import hashlib
import json
import shutil
import subprocess
import stat
import sys
import tempfile
import time
import unittest
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
BOARDS = "docs/dink/boards"
FRESH = "build/dink/boards"
WORDS = "Looks right"

# list prints the catalogue, render copies the board folders a test laid out,
# and diff reports what diff.txt says for two files whose bytes differ. A file
# named slow, render-fails or diff-unreadable makes that command hang or fail.
SIM_STUB = """
case "${1:-}" in
  list)
    if [ -e "$DINK_STUB_DIR/slow" ]; then sleep 20; fi
    cat "$DINK_STUB_DIR/list.txt"
    ;;
  render)
    if [ -e "$DINK_STUB_DIR/render-fails" ]; then echo "dink-sim: cannot write $3" >&2; exit 2; fi
    out=$3
    board=${5:-}
    for folder in "$DINK_STUB_DIR"/render/*/; do
      name=$(basename "$folder")
      if [ -n "$board" ] && [ "$board" != "$name" ]; then continue; fi
      mkdir -p "$out/$name"
      cp "$folder"* "$out/$name/"
    done
    ;;
  gallery) : ;;
  diff)
    if [ -e "$DINK_STUB_DIR/diff-unreadable" ]; then echo "dink-sim: cannot read image $2" >&2; exit 2; fi
    [ -e "$DINK_STUB_DIR/diff.txt" ] || exit 0
    if [ "${4:-}" = --out ]; then printf 'difference' > "$5"; fi
    cat "$DINK_STUB_DIR/diff.txt"
    exit 1
    ;;
esac
"""

CLEAN = {"targets": [], "droppedTargets": 0, "imageRects": [], "textRects": [], "truncatedLabels": [], "labels": [],
         "pager": False, "scrollIndicator": False}


def git(directory: Path, *arguments: str) -> str:
    return subprocess.run(
        ["git", "-C", str(directory), "-c", "user.name=dink", "-c", "user.email=dink@example.invalid",
         "-c", "commit.gpgsign=false", *arguments],
        check=True, capture_output=True, text=True,
    ).stdout.strip()


def write(path: Path, data) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if isinstance(data, bytes):
        path.write_bytes(data)
    else:
        with open(path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(data)


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def target(x: int, y: int, width: int, height: int, *, layer: int = 0, key: bool = False) -> dict:
    return {"hit": [x, y, width, height], "action": 1, "value": 0, "layer": layer, "key": key}


def image_names(states: list[str]) -> list[str]:
    return [f"{state}.{theme}.en.png" for state in states for theme in ("light", "night")]


class Fixture:
    """A repository with boards.py and a simulator a test drives through files."""

    def __init__(self, test, catalogue: dict[str, list[str]] | None = None, programs: dict[str, str] | None = None):
        self.root = Path(tempfile.mkdtemp(prefix="dink-boards-"))
        test.addCleanup(stubs.remove, self.root)
        subprocess.run(["git", "init", "-q", str(self.root)], check=True, capture_output=True)
        git(self.root, "config", "core.autocrlf", "false")
        (self.root / "tools/dink").mkdir(parents=True)
        for name in ("boards.py", "boards", "env.sh"):
            shutil.copyfile(REPO / "tools/dink" / name, self.root / "tools/dink" / name)
        write(self.root / ".gitignore", "build/\n")
        self.commit("fixture")

        self.env, self.stub_dir = stubs.make_env({"dink-sim": SIM_STUB, **(programs or {})}, root=self.root.as_posix())
        test.addCleanup(stubs.remove, self.stub_dir)
        self.env["DINK_SIM"] = "dink-sim"
        self.docs = self.root / BOARDS
        self.fresh = self.root / FRESH
        self.catalogue = {}
        for board, states in (catalogue or {"home": ["populated", "worst-case"], "library": ["populated"]}).items():
            self.render(board, states)

    def render(self, board: str, states: list[str], version: str = "v1") -> None:
        """What the simulator renders for the board from now on."""
        folder = self.stub_dir / "render" / board
        shutil.rmtree(folder, ignore_errors=True)
        for state in states:
            for theme in ("light", "night"):
                write(folder / f"{state}.{theme}.en.png", self.pixels(board, state, theme, version))
                for lang in ("en", "vi"):
                    write(folder / f"{state}.{theme}.{lang}.json", json.dumps(CLEAN))
        self.catalogue[board] = states
        listed = [f"{name}/{state}\n" for name, names in self.catalogue.items() for state in names]
        write(self.stub_dir / "list.txt", "".join(listed))

    @staticmethod
    def pixels(board: str, state: str, theme: str, version: str = "v1") -> bytes:
        return f"{board} {state} {theme} {version}".encode()

    def record(self, board: str, name: str, record: dict) -> None:
        write(self.stub_dir / "render" / board / name, json.dumps(record))

    def forget(self, board: str) -> None:
        del self.catalogue[board]
        shutil.rmtree(self.stub_dir / "render" / board)
        listed = [f"{name}/{state}\n" for name, names in self.catalogue.items() for state in names]
        write(self.stub_dir / "list.txt", "".join(listed))

    def run(self, *arguments: str) -> subprocess.CompletedProcess:
        return subprocess.run(
            [sys.executable, "tools/dink/boards.py", *arguments],
            cwd=self.root, env=self.env, capture_output=True, text=True, encoding="utf-8", timeout=300,
        )

    def script(self, *arguments: str) -> subprocess.CompletedProcess:
        return subprocess.run(
            [stubs.bash(), "tools/dink/boards", *arguments],
            cwd=self.root, env=self.env, capture_output=True, text=True, encoding="utf-8", timeout=300,
        )

    def approve(self, *boards: str) -> None:
        result = self.run("--approve", *boards, "--words", WORDS)
        if result.returncode != 0:
            raise AssertionError(result.stdout + result.stderr)

    def commit(self, message: str) -> str:
        git(self.root, "add", "-A")
        git(self.root, "commit", "-q", "--allow-empty", "-m", message)
        return git(self.root, "rev-parse", "HEAD")

    def manifest(self, board: str) -> bytes:
        return (self.docs / board / "manifest.sha256").read_bytes()

    def rows(self) -> list[str]:
        lines = (self.docs / "approvals.md").read_text(encoding="utf-8").splitlines()
        return [line for line in lines if line.startswith("| ") and not line.startswith("| Board ")]

    def edit_row(self, board: str, column: int, value: str) -> None:
        path = self.docs / "approvals.md"
        lines = path.read_text(encoding="utf-8").splitlines()
        for index, line in enumerate(lines):
            cells = line.split(" | ")
            if cells[0] == f"| {board}":
                cells[column] = value
                lines[index] = " | ".join(cells)
        write(path, "\n".join(lines) + "\n")

    def committed(self, board: str) -> list[str]:
        return sorted(path.name for path in (self.docs / board).iterdir())


def lines(result: subprocess.CompletedProcess) -> list[str]:
    return result.stdout.splitlines()


def today() -> str:
    return datetime.date.today().isoformat()


class BoardsTest(unittest.TestCase):
    def assertExit(self, result, code: int):
        self.assertEqual(result.returncode, code, result.stdout + result.stderr)


class Approve(BoardsTest):
    def test_writes_images_manifest_and_row(self):
        fixture = Fixture(self)
        result = fixture.run("--approve", "home", "--words", WORDS)
        self.assertExit(result, 0)
        names = image_names(["populated", "worst-case"])
        self.assertEqual(fixture.committed("home"), sorted(names + ["manifest.sha256"]))
        for name in names:
            state, theme = name.split(".")[:2]
            self.assertEqual((fixture.docs / "home" / name).read_bytes(), fixture.pixels("home", state, theme))
        expected = "".join(
            f"{sha256((fixture.docs / 'home' / name).read_bytes())}  {name}\n" for name in sorted(names)
        ).encode()
        self.assertEqual(fixture.manifest("home"), expected)
        self.assertEqual(fixture.rows(), [f'| home | approved | {today()} | "{WORDS}" | {sha256(expected)} | - |'])
        self.assertFalse((fixture.docs / "library").exists())

    def test_approves_several_boards_in_catalogue_order(self):
        fixture = Fixture(self)
        self.assertExit(fixture.run("--approve", "library", "home", "--words", "Both | fine"), 0)
        rows = fixture.rows()
        self.assertEqual([row.split(" | ")[0] for row in rows], ["| home", "| library"])
        self.assertIn('"Both \\| fine"', rows[0])
        self.assertExit(fixture.run("--check"), 0)

    def test_refuses_a_failing_board(self):
        truncated = dict(CLEAN, truncatedLabels=[4])
        small = dict(CLEAN, targets=[target(0, 0, 90, 90)])
        close = dict(CLEAN, targets=[target(0, 0, 104, 104), target(114, 0, 104, 104)])
        layered = dict(CLEAN, targets=[target(0, 0, 104, 104), target(50, 50, 104, 104, layer=1)])
        narrow_key = dict(CLEAN, targets=[target(0, 0, 60, 104, key=True), target(60, 0, 64, 104, key=True)])
        short_key = dict(CLEAN, targets=[target(0, 0, 64, 103, key=True)])
        dropped = dict(CLEAN, droppedTargets=1)
        cases = [("a truncated label", truncated, 1), ("a small target", small, 1), ("two close targets", close, 2),
                 ("a dropped target", dropped, 1),
                 ("a narrow key", narrow_key, 1), ("a short key", short_key, 1)]
        for name, record, failures in cases:
            with self.subTest(name):
                fixture = Fixture(self)
                fixture.record("home", "populated.light.en.json", record)
                result = fixture.run("--approve", "home", "library", "--words", WORDS)
                self.assertExit(result, 1)
                self.assertEqual(lines(result), [f"boards: home: {failures} truncation or ergonomics failures"])
                self.assertFalse(fixture.docs.exists())

        with self.subTest("both languages and both themes are read, a theme once"):
            fixture = Fixture(self)
            for name in ("populated.light.vi.json", "populated.night.vi.json", "worst-case.night.en.json"):
                fixture.record("home", name, truncated)
            result = fixture.run("--approve", "home", "--words", WORDS)
            self.assertEqual(lines(result), ["boards: home: 2 truncation or ergonomics failures"])

        with self.subTest("targets of two layers may overlap"):
            fixture = Fixture(self)
            fixture.record("home", "populated.light.en.json", layered)
            self.assertExit(fixture.run("--approve", "home", "--words", WORDS), 0)

    def test_requires_words(self):
        fixture = Fixture(self)
        self.assertExit(fixture.run("--approve", "home"), 2)
        self.assertExit(fixture.run("--approve", "home", "--words", ""), 2)
        self.assertExit(fixture.run("--approve", "home", "--words", "two\nlines"), 2)
        # Each of these would start a second row when the record is read back, or hide one.
        for words in ("fine\r| work | approved |", "fine\u2028| work | approved |", "fine\x0c", "a\ttab", "bell\x07"):
            with self.subTest(words=words):
                self.assertExit(fixture.run("--approve", "home", "--words", words), 2)
        self.assertFalse(fixture.docs.exists())

    def test_refuses_an_image_with_no_record(self):
        fixture = Fixture(self)
        (fixture.stub_dir / "render/home/populated.light.en.json").unlink()
        result = fixture.run("--approve", "home", "library", "--words", WORDS)
        self.assertExit(result, 1)
        self.assertEqual(lines(result), ["boards: home: populated.light.en.png: no record"])
        self.assertFalse(fixture.docs.exists())

    def test_refuses_a_board_nothing_was_rendered_for(self):
        fixture = Fixture(self)
        result = fixture.run("--approve", "home", "--words", WORDS, "--rendered")
        self.assertExit(result, 1)
        self.assertEqual(lines(result), ["boards: home: no rendered images"])
        self.assertFalse(fixture.docs.exists())

    def test_refuses_an_unknown_board(self):
        fixture = Fixture(self)
        result = fixture.run("--approve", "hom", "--words", WORDS)
        self.assertExit(result, 2)
        self.assertIn("boards: unknown board 'hom'; valid: home, library", result.stderr.splitlines())
        self.assertFalse(fixture.docs.exists())

    def test_replaces_an_earlier_approval(self):
        fixture = Fixture(self)
        fixture.approve("home")
        fixture.render("home", ["populated"], "v2")
        self.assertExit(fixture.run("--approve", "home", "--words", "Better"), 0)
        self.assertEqual(fixture.committed("home"), sorted(image_names(["populated"]) + ["manifest.sha256"]))
        self.assertEqual(fixture.rows(),
                         [f'| home | approved | {today()} | "Better" | {sha256(fixture.manifest("home"))} | - |'])


class Update(BoardsTest):
    def test_sets_pending_and_keeps_the_approval(self):
        fixture = Fixture(self)
        fixture.approve("home")
        fixture.edit_row("home", 2, "2026-11-30")
        approved = fixture.commit("approve home")
        before = fixture.manifest("home")

        fixture.render("home", ["populated", "worst-case"], "v2")
        self.assertExit(fixture.run("--update", "home"), 0)
        self.assertEqual((fixture.docs / "home/populated.light.en.png").read_bytes(),
                         fixture.pixels("home", "populated", "light", "v2"))
        self.assertNotEqual(fixture.manifest("home"), before)
        row = f'| home | pending | 2026-11-30 | "{WORDS}" | {sha256(fixture.manifest("home"))} | {approved} |'
        self.assertEqual(fixture.rows(), [row])

        fixture.commit("update home")
        fixture.render("home", ["populated", "worst-case"], "v3")
        self.assertExit(fixture.run("--update", "home"), 0)
        row = f'| home | pending | 2026-11-30 | "{WORDS}" | {sha256(fixture.manifest("home"))} | {approved} |'
        self.assertEqual(fixture.rows(), [row])
        self.assertExit(fixture.run("--check"), 0)

    def test_needs_a_row(self):
        fixture = Fixture(self)
        result = fixture.run("--update", "home")
        self.assertExit(result, 1)
        self.assertEqual(lines(result), ["boards: home: no-row"])
        self.assertFalse(fixture.docs.exists())


class Check(BoardsTest):
    def approved(self, *boards: str) -> Fixture:
        fixture = Fixture(self)
        fixture.approve(*(boards or ("home",)))
        fixture.commit("approve")
        return fixture

    def assertFails(self, fixture: Fixture, expected: list[str]):
        result = fixture.run("--check")
        self.assertExit(result, 1)
        self.assertEqual(lines(result), expected)

    def test_passes_when_committed_equals_fresh(self):
        fixture = Fixture(self)
        self.assertExit(fixture.run("--check"), 0)
        fixture.approve("home")
        result = fixture.run("--check")
        self.assertExit(result, 0)
        self.assertEqual(lines(result), [])

        fixture.commit("approve home")
        fixture.render("home", ["populated", "worst-case"], "v2")
        self.assertExit(fixture.run("--update", "home"), 0)
        self.assertExit(fixture.run("--check"), 0)

    def test_renders_only_the_boards_with_a_row(self):
        fixture = self.approved()
        (fixture.stub_dir / "dink-sim.calls").unlink()
        self.assertExit(fixture.run("--check"), 0)
        self.assertEqual(stubs.calls(fixture.stub_dir, "dink-sim"), ["list", f"render --out {FRESH} --board home"])

        (fixture.stub_dir / "dink-sim.calls").unlink()
        self.assertExit(fixture.run("--check", "--rendered"), 0)
        self.assertEqual(stubs.calls(fixture.stub_dir, "dink-sim"), ["list"])

    def test_reports_each_failure(self):
        with self.subTest("pixels differ"):
            fixture = self.approved()
            fixture.render("home", ["populated", "worst-case"], "v2")
            write(fixture.stub_dir / "diff.txt", "diff: 12 pixels, box 3,4 5x6\n")
            self.assertFails(fixture, [f"boards: home: {name}: 12 pixels differ, box 3,4 5x6"
                                       for name in sorted(image_names(["populated", "worst-case"]))])
            diff = fixture.fresh / "diff/home"
            self.assertEqual((diff / "populated.light.en.png").read_bytes(),
                             fixture.pixels("home", "populated", "light", "v2"))
            self.assertEqual((diff / "populated.light.en.diff.png").read_bytes(), b"difference")

        with self.subTest("other bytes, the same pixels"):
            fixture = self.approved()
            fixture.render("home", ["populated", "worst-case"], "v2")
            self.assertExit(fixture.run("--check"), 0)
            self.assertFalse((fixture.fresh / "diff").exists())

        with self.subTest("missing"):
            fixture = self.approved()
            fixture.render("home", ["populated", "worst-case", "empty"])
            self.assertFails(fixture, ["boards: home: empty.light.en.png: missing",
                                       "boards: home: empty.night.en.png: missing"])

        with self.subTest("row-hash"):
            fixture = self.approved()
            fixture.edit_row("home", 4, "0" * 64)
            self.assertFails(fixture, ["boards: home: -: row-hash"])

        with self.subTest("image-hash"):
            fixture = self.approved()
            write(fixture.docs / "home/populated.night.en.png", b"edited by hand")
            self.assertFails(fixture, ["boards: home: populated.night.en.png: image-hash"])

        with self.subTest("manifest, an absent image"):
            fixture = self.approved()
            (fixture.docs / "home/populated.night.en.png").unlink()
            self.assertFails(fixture, ["boards: home: populated.night.en.png: manifest",
                                       "boards: home: populated.night.en.png: missing"])

        with self.subTest("manifest, an unlisted image"):
            fixture = self.approved()
            kept = fixture.manifest("home").decode().splitlines(keepends=True)[1:]
            write(fixture.docs / "home/manifest.sha256", "".join(kept))
            fixture.edit_row("home", 4, sha256("".join(kept).encode()))
            self.assertFails(fixture, ["boards: home: populated.light.en.png: manifest"])

        with self.subTest("stale, a row"):
            fixture = self.approved("home", "library")
            fixture.forget("library")
            self.assertFails(fixture, ["boards: library: -: stale"])

        with self.subTest("stale, a folder"):
            fixture = self.approved()
            write(fixture.docs / "old/populated.light.en.png", b"left behind")
            self.assertFails(fixture, ["boards: old: -: stale"])

        with self.subTest("stale, an image"):
            fixture = self.approved()
            fixture.render("home", ["populated"])
            self.assertFails(fixture, ["boards: home: worst-case.light.en.png: stale",
                                       "boards: home: worst-case.night.en.png: stale"])

        with self.subTest("unreadable, a diff the simulator could not make"):
            fixture = self.approved()
            fixture.render("home", ["populated", "worst-case"], "v2")
            write(fixture.stub_dir / "diff-unreadable", "")
            self.assertFails(fixture, [f"boards: home: {name}: unreadable"
                                       for name in sorted(image_names(["populated", "worst-case"]))])

        with self.subTest("stale, nothing was rendered"):
            fixture = self.approved()
            shutil.rmtree(fixture.fresh)
            result = fixture.run("--check", "--rendered")
            self.assertExit(result, 1)
            self.assertEqual(lines(result), [f"boards: home: {name}: stale"
                                             for name in sorted(image_names(["populated", "worst-case"]))])

    def test_a_render_that_fails_stops_the_check(self):
        fixture = self.approved()
        write(fixture.stub_dir / "render-fails", "")
        result = fixture.run("--check")
        self.assertExit(result, 1)
        self.assertEqual(result.stderr.splitlines(),
                         ["boards: dink-sim render failed for home", f"dink-sim: cannot write {FRESH}"])

    def test_a_simulator_that_hangs_is_one_failure(self):
        fixture = self.approved()
        write(fixture.stub_dir / "slow", "")
        fixture.env["DINK_SIM_TIMEOUT"] = "1"
        started = time.monotonic()
        result = fixture.run("--check")
        self.assertExit(result, 1)
        self.assertEqual(result.stderr.splitlines(), ["boards: dink-sim list did not finish in 1 s"])
        # Well under the stub's 20 s: the hung program was not waited for.
        self.assertLess(time.monotonic() - started, 12)

    def test_a_record_line_that_is_not_a_row_stops_every_command(self):
        cases = [("an unknown state", 1, "aproved"), ("a board that is a path", 0, "| ../../x"),
                 ("a commit that is an option", 5, "--output=x |"), ("a short commit", 5, "deadbee |")]
        for name, column, value in cases:
            with self.subTest(name):
                fixture = self.approved()
                fixture.edit_row("home", column, value)
                for arguments in (["--check"], ["--approved"], ["--update", "home"],
                                  ["--approve", "home", "--words", WORDS],
                                  ["--export-approved", f"{FRESH}/approved"]):
                    result = fixture.run(*arguments)
                    self.assertExit(result, 1)
                    self.assertEqual(result.stderr.splitlines(),
                                     ["boards: approvals.md line 7: not a row of the record"])
                self.assertFalse((fixture.fresh / "approved").exists())

        with self.subTest("a cell too many"):
            fixture = self.approved()
            path = fixture.docs / "approvals.md"
            write(path, path.read_text(encoding="utf-8") + "| library | approved | 2026-12-01 | \"x\" | 0 | - | - |\n")
            result = fixture.run("--check")
            self.assertExit(result, 1)
            self.assertEqual(result.stderr.splitlines(), ["boards: approvals.md line 8: not a row of the record"])


class Pending(BoardsTest):
    def test_last_approved_images_come_from_the_recorded_commit(self):
        fixture = Fixture(self)
        fixture.approve("home", "library")
        fixture.commit("approve")
        fixture.render("home", ["populated"], "v2")
        self.assertExit(fixture.run("--update", "home"), 0)
        fixture.commit("update home")

        out = fixture.fresh / "approved"
        write(out / "stale/left.png", b"from an earlier run")
        result = fixture.run("--export-approved", f"{FRESH}/approved")
        self.assertExit(result, 0)
        self.assertEqual(lines(result), [])
        self.assertEqual(sorted(path.name for path in out.iterdir()), ["home", "library"])
        self.assertEqual(sorted(path.name for path in (out / "home").iterdir()),
                         sorted(image_names(["populated", "worst-case"])))
        for name in image_names(["populated", "worst-case"]):
            state, theme = name.split(".")[:2]
            self.assertEqual((out / "home" / name).read_bytes(), fixture.pixels("home", state, theme, "v1"))
        self.assertEqual((out / "library/populated.light.en.png").read_bytes(),
                         fixture.pixels("library", "populated", "light"))

        fixture.edit_row("home", 5, "deadbeef" * 5 + " |")
        result = fixture.run("--export-approved", f"{FRESH}/approved")
        self.assertExit(result, 0)
        message = "home: approved images unavailable (commit deadbee not found)"
        self.assertEqual(lines(result), [f"boards: {message}"])
        self.assertEqual(sorted(path.name for path in out.iterdir()), ["library", "unavailable.txt"])
        self.assertEqual((out / "unavailable.txt").read_text(encoding="utf-8"), message + "\n")

    def test_a_commit_git_cannot_read_is_unavailable(self):
        fixture = Fixture(self)
        fixture.approve("home")
        approved = fixture.commit("approve")
        fixture.render("home", ["populated"], "v2")
        self.assertExit(fixture.run("--update", "home"), 0)
        fixture.commit("update home")
        # The commit is there and its tree is not, as in a clone made without trees.
        tree = git(fixture.root, "rev-parse", f"{approved}^{{tree}}")
        lost = fixture.root / ".git/objects" / tree[:2] / tree[2:]
        lost.chmod(stat.S_IWRITE)
        lost.unlink()

        result = fixture.run("--export-approved", f"{FRESH}/approved")
        self.assertExit(result, 0)
        message = f"home: approved images unavailable (git could not read commit {approved[:7]})"
        self.assertEqual(lines(result), [f"boards: {message}"])
        out = fixture.fresh / "approved"
        self.assertEqual([path.name for path in out.iterdir()], ["unavailable.txt"])
        self.assertEqual((out / "unavailable.txt").read_text(encoding="utf-8"), message + "\n")

    def test_export_writes_below_the_build_tree_only(self):
        fixture = Fixture(self)
        fixture.approve("home")
        outside = Path(tempfile.mkdtemp(prefix="dink-export-"))
        self.addCleanup(stubs.remove, outside)
        write(outside / "kept.txt", "kept")
        for directory in (".", "build/dink", "docs", f"{FRESH}/../../../tools", outside.as_posix()):
            with self.subTest(directory):
                result = fixture.run("--export-approved", directory)
                self.assertExit(result, 2)
                self.assertEqual(result.stderr.splitlines(),
                                 [f"boards: --export-approved writes below build/dink/ only, not to {directory}"])
        self.assertTrue((fixture.root / "tools/dink/boards.py").is_file())
        self.assertTrue((fixture.docs / "approvals.md").is_file())
        self.assertTrue((outside / "kept.txt").is_file())


class Approved(BoardsTest):
    def test_needs_every_board_approved(self):
        fixture = Fixture(self)
        fixture.approve("home")
        result = fixture.run("--approved")
        self.assertExit(result, 1)
        self.assertEqual(lines(result), ["boards: library: no-row"])

        fixture.approve("library")
        fixture.commit("approve")
        self.assertExit(fixture.run("--approved"), 0)

        fixture.render("home", ["populated", "worst-case"], "v2")
        self.assertExit(fixture.run("--update", "home"), 0)
        result = fixture.run("--approved")
        self.assertExit(result, 1)
        self.assertEqual(lines(result), ["boards: home: pending"])

        fixture.approve("home")
        self.assertExit(fixture.run("--approved"), 0)

    def test_fails_when_the_check_fails(self):
        fixture = Fixture(self)
        fixture.approve("home", "library")
        fixture.edit_row("library", 4, "0" * 64)
        result = fixture.run("--approved")
        self.assertExit(result, 1)
        self.assertEqual(lines(result), ["boards: library: -: row-hash"])


class Script(BoardsTest):
    RENDER = f"render --out {FRESH}"
    GALLERY = f"gallery --images {FRESH} --out {FRESH} --approved {FRESH}/approved"

    def test_renders_and_writes_the_gallery(self):
        fixture = Fixture(self)
        result = fixture.script()
        self.assertExit(result, 0)
        self.assertEqual(stubs.calls(fixture.stub_dir, "dink-sim"), [self.RENDER, self.GALLERY])
        self.assertIn(f"boards: 6 images in {FRESH}", lines(result))
        self.assertTrue((fixture.fresh / "approved").is_dir())

    def test_the_record_command_runs_between_render_and_gallery(self):
        fixture = Fixture(self)
        result = fixture.script("--no-build", "--approve", "home", "library", "--words", "- fine, both")
        self.assertExit(result, 0)
        self.assertEqual(stubs.calls(fixture.stub_dir, "dink-sim"), [self.RENDER, "list", self.GALLERY])
        self.assertEqual([row.split(" | ")[3] for row in fixture.rows()], ['"- fine, both"'] * 2)
        self.assertTrue((fixture.fresh / "approved/home/populated.light.en.png").is_file())

        fixture.commit("approve")
        self.assertExit(fixture.script("--check"), 0)
        self.assertExit(fixture.script("--approved"), 0)

    def test_a_failed_check_is_the_exit_status_and_the_gallery_is_still_written(self):
        fixture = Fixture(self)
        fixture.approve("home")
        fixture.edit_row("home", 4, "0" * 64)
        (fixture.stub_dir / "dink-sim.calls").unlink()
        result = fixture.script("--check")
        self.assertExit(result, 1)
        self.assertIn("boards: home: -: row-hash", lines(result))
        self.assertEqual(stubs.calls(fixture.stub_dir, "dink-sim"), [self.RENDER, "list", self.GALLERY])

    def test_a_simulator_that_does_not_build_stops_the_script(self):
        fixture = Fixture(self, programs={"cmake": "echo 'CMake Error: no compiler'\nexit 1"})
        del fixture.env["DINK_SIM"]
        result = fixture.script("--check")
        self.assertExit(result, 1)
        self.assertIn("CMake Error: no compiler", lines(result))
        self.assertIn("boards: the simulator did not build; the whole log is build/dink/logs/sim-build.log",
                      lines(result))
        self.assertEqual(stubs.calls(fixture.stub_dir, "dink-sim"), [])
        self.assertFalse(fixture.fresh.exists())

    def test_a_render_that_fails_stops_the_script(self):
        fixture = Fixture(self)
        write(fixture.stub_dir / "render-fails", "")
        result = fixture.script("--check")
        self.assertExit(result, 1)
        self.assertEqual(stubs.calls(fixture.stub_dir, "dink-sim"), [self.RENDER])

    def test_bad_usage_exits_two(self):
        fixture = Fixture(self)
        for arguments in (["--frobnicate"], ["--words"], ["--approve", "home"], ["--approve", "hom", "--words", "x"]):
            with self.subTest(arguments):
                self.assertExit(fixture.script(*arguments), 2)
        self.assertFalse(fixture.docs.exists())
        self.assertEqual(stubs.calls(fixture.stub_dir, "dink-sim").count(self.GALLERY), 0)


class Usage(BoardsTest):
    def test_one_mode_is_required(self):
        fixture = Fixture(self)
        self.assertExit(fixture.run(), 2)
        self.assertExit(fixture.run("--check", "--approved"), 2)
        self.assertExit(fixture.run("--frobnicate"), 2)


if __name__ == "__main__":
    unittest.main()
