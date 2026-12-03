import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
BASELINE = REPO / "tools/dink/baseline.py"


def record(*notes: str, roots=("tools/dink/",)) -> str:
    rows = "".join(f"| {' | '.join(note.split(' ', 2))} | upstream fails here |\n" for note in notes)
    return (
        "# Upstream hooks\n\n## Additive roots\n\n" + "".join(f"- `{root}`\n" for root in roots) + "\n"
        "## Baseline notes\n\n| Platform | Kind | Name | Failure |\n|---|---|---|---|\n" + rows
    )


class BaselineTest(unittest.TestCase):
    def setUp(self):
        self.directory = Path(tempfile.mkdtemp(prefix="dink-baseline-"))
        self.addCleanup(stubs.remove, self.directory)

    def file(self, name: str, text: str) -> str:
        path = self.directory / name
        path.write_text(text, encoding="utf-8", newline="\n")
        return str(path)

    def run_baseline(self, *arguments: str, cwd=None) -> subprocess.CompletedProcess:
        return subprocess.run(
            [sys.executable, str(BASELINE), *arguments],
            capture_output=True, text=True, encoding="utf-8", cwd=cwd or self.directory, timeout=60,
        )

    def validate(self, entries: list[str], notes: list[str], *extra: str, cwd=None, roots=("tools/dink/",)):
        baseline = self.file("baseline.txt", "".join(line + "\n" for line in entries))
        return self.run_baseline(
            "validate", "--baseline", baseline, "--record", self.file("record.md", record(*notes, roots=roots)),
            "--platform", "windows", *extra, cwd=cwd,
        )

    def test_list_filters_by_platform_and_kind(self):
        baseline = self.file(
            "baseline.txt",
            "# known upstream failures\nwindows build-target css_parser_test\n\nlinux test Foo.Bar\n",
        )
        windows = self.run_baseline("list", "--baseline", baseline, "--platform", "windows", "--kind", "build-target")
        self.assertEqual((windows.returncode, windows.stdout.splitlines()), (0, ["css_parser_test"]))
        linux = self.run_baseline("list", "--baseline", baseline, "--platform", "linux", "--kind", "build-target")
        self.assertEqual((linux.returncode, linux.stdout), (0, ""))

    def test_validate_rejects_a_malformed_line(self):
        result = self.validate(["windows css_parser_test"], [])
        self.assertEqual(result.returncode, 1)
        self.assertIn("baseline: malformed: windows css_parser_test", result.stdout.splitlines())

    def test_validate_rejects_an_additive_root(self):
        entry = "windows cppcheck-file tools/dink/x.cpp"
        result = self.validate([entry], [entry])
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout.splitlines(), [f"baseline: additive-root: {entry}"])

    def test_validate_additive_root_covers_targets_and_tests(self):
        entries = ["windows build-target dink_home_test", "windows test DinkHome.Renders",
                   "windows build-target parser_test", "linux build-target dink_home_test"]
        result = self.validate(
            entries, entries,
            "--targets", self.file("targets.txt", "dink_home_test\nparser_test\n"),
            "--tests", self.file("tests.txt", "DinkHome.Renders\n"),
            "--target-paths", self.file("paths.txt", "dink_home_test dink/home/dink_home_test\n"
                                                      "parser_test parser/parser_test\n"),
            "--test-owners", self.file("owners.txt", "DinkHome.Renders dink_home_test\n"),
            roots=("tools/dink/", "test/dink/"),
        )
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout.splitlines(), [
            "baseline: additive-root: windows build-target dink_home_test",
            "baseline: additive-root: windows test DinkHome.Renders",
        ])

    def test_validate_requires_a_note_and_an_entry(self):
        entry = "windows build-target css_parser_test"
        no_note = self.validate([entry], [])
        self.assertEqual(no_note.returncode, 1)
        self.assertEqual(no_note.stdout.splitlines(), [f"baseline: no-note: {entry}"])
        no_entry = self.validate([], [entry])
        self.assertEqual(no_entry.returncode, 1)
        self.assertEqual(no_entry.stdout.splitlines(), [f"baseline: no-entry: {entry}"])

    def test_validate_unknown_name_uses_the_platform_inventory(self):
        entries = ["windows build-target gone_test", "linux build-target other_test"]
        result = self.validate(entries, entries, "--targets", self.file("targets.txt", "css_parser_test\n"))
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout.splitlines(), ["baseline: unknown-name: windows build-target gone_test"])
        result = self.validate(entries, entries, "--targets", self.file("targets.txt", "gone_test\n"))
        self.assertEqual((result.returncode, result.stdout), (0, ""))

        entry = "windows test Gone.Case"
        result = self.validate([entry], [entry], "--tests", self.file("tests.txt", "Parser.One\n"))
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout.splitlines(), [f"baseline: unknown-name: {entry}"])

        repository = self.directory / "repository"
        (repository / "src").mkdir(parents=True)
        (repository / "src/x.cpp").write_text("int x;\n", encoding="utf-8")
        subprocess.run(["git", "init", "-q", str(repository)], check=True, capture_output=True)
        subprocess.run(["git", "-C", str(repository), "add", "src/x.cpp"], check=True, capture_output=True)
        for kind in ("cppcheck-file", "format-file"):
            missing = f"windows {kind} src/missing.cpp"
            tracked = f"windows {kind} src/x.cpp"
            result = self.validate([missing, tracked], [missing, tracked], cwd=repository)
            self.assertEqual(result.returncode, 1)
            self.assertEqual(result.stdout.splitlines(), [f"baseline: unknown-name: {missing}"])


if __name__ == "__main__":
    unittest.main()
