"""The closing proof of epic E1.

The last test builds the simulator in a scratch copy of the tree, which takes
minutes, so it runs only with DINK_ACCEPTANCE_BUILT=1.
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
FONTS = REPO / "src/dink/assets/fonts"
TOKENS = "src/dink/ui/DinkTokens.h"
APPROVALS = "docs/dink/boards/approvals.md"
# What a build of the simulator and a render of its boards read.
SCRATCH_COPIES = ["src/dink", "test/dink", "tools/dink", "docs/dink/boards", "lib/miniz", "platformio.ini"]
SCRATCH_LINKS = ["freeink-sdk", ".venv"]
TIMEOUT = 3600


def section(text: str, heading: str) -> str:
    """The lines under a `## ` heading, up to the next one."""
    match = re.search(rf"(?ms)^## {re.escape(heading)}\n(.*?)(?=^## |\Z)", text)
    return match.group(1) if match else ""


def link(target: Path, at: Path) -> None:
    if sys.platform == "win32":
        # A junction needs no privilege, which a symbolic link does.
        subprocess.run(["cmd", "/c", "mklink", "/J", str(at), str(target)], check=True, capture_output=True)
    else:
        os.symlink(target, at, target_is_directory=True)


def unlink(at: Path) -> None:
    if at.is_symlink():
        at.unlink()
    elif at.exists():
        os.rmdir(at)


def rows(root: Path) -> dict[str, list[str]]:
    table = {}
    for line in (root / APPROVALS).read_text(encoding="utf-8").splitlines():
        cells = [cell.strip() for cell in line.strip().strip("|").split(" | ")]
        if line.startswith("| ") and len(cells) == 6 and cells[0] != "Board":
            table[cells[0]] = cells
    return table


class Closing(unittest.TestCase):
    def test_gates_declare_the_boards_gate(self):
        gates = (REPO / "docs/dforge/gates.md").read_text(encoding="utf-8")
        self.assertEqual(re.findall(r"(?m)^## (.*)$", gates), ["1. Checks", "2. Firmware build", "3. Boards"])
        boards = section(gates, "3. Boards").splitlines()
        self.assertIn("Command: `bash tools/dink/boards --approved`", boards)
        self.assertIn("Green: exit 0", boards)
        self.assertIn("Evidence: exit", boards)
        applies = [line for line in boards if line.startswith("Applies: ")]
        self.assertEqual(len(applies), 1, boards)
        for named in ("`src/dink/`", "`lib/Dink*/`", "`test/dink/`", "`tools/dink/simulator/`",
                      "`docs/dink/boards/`", "`freeink-sdk` commit"):
            self.assertIn(named, applies[0])
        self.assertTrue([line for line in boards if line.startswith("Why: ")], boards)
        self.assertEqual([line for line in boards if line.startswith("Tier")], [])

    def test_ci_uploads_boards_on_failure(self):
        workflow = (REPO / ".github/workflows/dink-ci.yml").read_text(encoding="utf-8")
        job = re.search(r"(?ms)^  check:\n(.*?)(?=^  \w[\w-]*:\n|\Z)", workflow)
        self.assertIsNotNone(job)
        steps = re.split(r"(?m)^      - ", job.group(1))
        uploads = [step for step in steps
                   if step.startswith("if: failure()\n") and "uses: actions/upload-artifact@" in step
                   and re.search(r"(?m)^\s+path: build/dink/boards$", step)]
        self.assertEqual(len(uploads), 1, job.group(1))

    def test_fonts_folder_holds_only_what_roles_name(self):
        self.assertEqual(
            sorted(path.name for path in FONTS.iterdir()),
            ["Bitter-wght.ttf", "Literata-Regular.ttf", "OFL-Bitter.txt", "OFL-Literata.txt", "SOURCES.md"],
        )
        loader = (REPO / "tools/dink/simulator/FontLoader.h").read_text(encoding="utf-8")
        named = set(re.findall(r'inline constexpr char k\w+File\[\] = "([^"]+)";', loader))
        self.assertEqual({path.name for path in FONTS.glob("*.ttf")}, named)

    @unittest.skipUnless(os.environ.get("DINK_ACCEPTANCE_BUILT") == "1",
                         "builds the simulator in a scratch tree: set DINK_ACCEPTANCE_BUILT=1")
    def test_token_change_is_caught(self):
        scratch = Path(tempfile.mkdtemp(prefix="dink-closing-"))
        self.addCleanup(stubs.remove, scratch)
        # Cleanups run last in, first out: the links go before the tree does,
        # so removing the tree never reaches what they point at.
        for name in SCRATCH_LINKS:
            self.addCleanup(unlink, scratch / name)
        for name in SCRATCH_COPIES:
            source = REPO / name
            if source.is_dir():
                shutil.copytree(source, scratch / name, ignore=shutil.ignore_patterns("__pycache__"))
            else:
                shutil.copyfile(source, scratch / name)
        for name in SCRATCH_LINKS:
            if (REPO / name).exists():
                link(REPO / name, scratch / name)

        def git(*arguments: str) -> str:
            return subprocess.run(
                ["git", "-C", str(scratch), "-c", "user.name=dink", "-c", "user.email=dink@example.invalid",
                 "-c", "commit.gpgsign=false", "-c", "core.autocrlf=false", *arguments],
                check=True, capture_output=True, text=True,
            ).stdout.strip()

        subprocess.run(["git", "init", "-q", str(scratch)], check=True, capture_output=True)
        git("add", "--", *SCRATCH_COPIES)
        git("commit", "-q", "-m", "scratch")
        head = git("rev-parse", "HEAD")
        before = rows(scratch)
        approved = sorted(board for board, cells in before.items() if cells[1] == "approved")
        self.assertTrue(approved)

        tokens = scratch / TOKENS
        text = tokens.read_text(encoding="utf-8")
        changed = text.replace("kScreenMargin = 32;", "kScreenMargin = 40;")
        self.assertNotEqual(changed, text)
        tokens.write_text(changed, encoding="utf-8", newline="\n")

        env = {key: value for key, value in os.environ.items() if key not in ("DINK_SIM", "DINK_ROOT", "DINK_NO_ENV")}

        def boards(*arguments: str) -> subprocess.CompletedProcess:
            return subprocess.run(
                [stubs.bash(), "tools/dink/boards", *arguments],
                cwd=scratch, env=env, capture_output=True, text=True, encoding="utf-8", timeout=TIMEOUT,
            )

        check = boards("--check")
        self.assertEqual(check.returncode, 1, check.stdout + check.stderr)
        differing = re.findall(r"(?m)^boards: ([\w-]+): (\S+\.png): (\d+) pixels differ, box \d+,\d+ \d+x\d+$",
                               check.stdout)
        self.assertTrue(differing, check.stdout)
        stale = sorted({board for board, _image, _pixels in differing})
        self.assertIn("home", stale)
        for board, image, pixels in differing:
            self.assertIn(board, approved)
            self.assertGreater(int(pixels), 0, image)

        update = boards("--no-build", "--update", *stale)
        self.assertEqual(update.returncode, 0, update.stdout + update.stderr)
        again = boards("--no-build", "--check")
        self.assertEqual(again.returncode, 0, again.stdout + again.stderr)
        after = rows(scratch)
        for board in stale:
            self.assertEqual(after[board][1], "pending", board)
            # Date and Words are the owner's; Commit names where the approved images still are.
            self.assertEqual(after[board][2:4], before[board][2:4], board)
            self.assertEqual(after[board][5], head, board)

        gate = boards("--no-build", "--approved")
        self.assertEqual(gate.returncode, 1, gate.stdout + gate.stderr)
        for board in stale:
            self.assertIn(f"boards: {board}: pending", gate.stdout.splitlines())


if __name__ == "__main__":
    unittest.main()
