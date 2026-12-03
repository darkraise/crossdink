import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
AUDIT = REPO / "tools" / "dink" / "hooks-audit"
ZERO = "0" * 40


def git(directory: Path, *arguments: str, stdin: str | None = None) -> str:
    return subprocess.run(
        ["git", "-C", str(directory), "-c", "user.name=dink", "-c", "user.email=dink@example.invalid",
         "-c", "commit.gpgsign=false", *arguments],
        check=True, capture_output=True, text=True, input=stdin,
    ).stdout.strip()


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def record(upstream: str | None, roots=("tools/dink/",), hooks=()) -> str:
    lines = ["# Upstream hooks", "", "## Base", ""]
    if upstream is not None:
        lines.append(f"upstream: {upstream}")
    lines += [f"sdk: {ZERO}", f"pre-merge-main: {ZERO}", "", "## Additive roots", ""]
    lines += [f"- `{root}`" for root in roots]
    lines += ["", "## Hooks", "", "| Path | Kind | Reason |", "|---|---|---|"]
    lines += [f"| `{path}` | {kind} | test |" for path, kind in hooks]
    lines += ["", "## Baseline notes", "", "| Platform | Kind | Name | Failure |", "|---|---|---|---|",
              "", "## Merge checklist", ""]
    return "\n".join(lines) + "\n"


class Repo:
    """A base commit holding a.txt, b.txt and the symbolic link entry `link`."""

    def __init__(self, test):
        self.dir = Path(tempfile.mkdtemp(prefix="dink-audit-"))
        test.addCleanup(stubs.remove, self.dir)
        self.scratch = Path(tempfile.mkdtemp(prefix="dink-record-"))
        test.addCleanup(stubs.remove, self.scratch)
        subprocess.run(["git", "init", "-q", str(self.dir)], check=True, capture_output=True)
        git(self.dir, "config", "core.autocrlf", "false")
        self.stage("a.txt", "a\n")
        self.stage("b.txt", "b\n")
        target = git(self.dir, "hash-object", "-w", "--stdin", stdin="a.txt")
        git(self.dir, "update-index", "--add", "--cacheinfo", f"120000,{target},link")
        self.base = self.commit("base")

    def stage(self, path: str, text: str) -> None:
        write(self.dir / path, text)
        git(self.dir, "add", path)

    def commit(self, message: str) -> str:
        git(self.dir, "commit", "-q", "-m", message)
        return git(self.dir, "rev-parse", "HEAD")

    def audit(self, record_text: str | None) -> subprocess.CompletedProcess:
        command = [sys.executable, str(AUDIT), "--repo", str(self.dir)]
        if record_text is not None:
            write(self.scratch / "record.md", record_text)
            command += ["--record", str(self.scratch / "record.md")]
        return subprocess.run(command, capture_output=True, text=True, encoding="utf-8", timeout=120)


class HooksAuditTest(unittest.TestCase):
    def assertFails(self, result, *lines):
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        for line in lines:
            self.assertIn(line, result.stdout.splitlines())

    def assertPasses(self, result):
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_clean_fork_passes(self):
        repo = Repo(self)
        repo.stage("a.txt", "changed\n")
        repo.stage("tools/dink/x/y.py", "pass\n")
        repo.commit("fork")
        result = repo.audit(record(repo.base, hooks=[("a.txt", "content")]))
        self.assertPasses(result)
        self.assertEqual(result.stdout.splitlines(), [f"hooks-audit: ok (1 hooks, base {repo.base[:7]})"])

    def test_unlisted_change(self):
        repo = Repo(self)
        repo.stage("a.txt", "changed\n")
        repo.commit("fork")
        self.assertFails(repo.audit(record(repo.base)), "hooks-audit: unlisted-change: a.txt")

    def test_unlisted_delete(self):
        repo = Repo(self)
        git(repo.dir, "rm", "-q", "b.txt")
        repo.commit("fork")
        self.assertFails(repo.audit(record(repo.base)), "hooks-audit: unlisted-delete: b.txt")
        self.assertPasses(repo.audit(record(repo.base, hooks=[("b.txt", "deleted")])))

    def test_stale_hook(self):
        repo = Repo(self)
        result = repo.audit(record(repo.base, hooks=[("a.txt", "content")]))
        self.assertFails(result, "hooks-audit: stale-hook: a.txt")

    def test_root_matching_is_by_component(self):
        roots = ("tools/dink/", "lib/Dink*/", "docs/upstream-hooks.md", ".github/workflows/dink-*.yml")
        inside = ["tools/dink/a/b/c.py", "lib/DinkLibrary/src/x.cpp", "docs/upstream-hooks.md",
                  ".github/workflows/dink-ci.yml"]
        outside = ["tools/dinky/x", "lib/Other/x.cpp", "lib/DinkLibrary.cpp", "docs/upstream-hooks.md.bak",
                   ".github/workflows/dink-a/b.yml", "src/new.cpp"]

        repo = Repo(self)
        for path in inside:
            repo.stage(path, "x\n")
        repo.commit("inside")
        self.assertPasses(repo.audit(record(repo.base, roots=roots)))

        for path in outside:
            repo.stage(path, "x\n")
        repo.commit("outside")
        result = repo.audit(record(repo.base, roots=roots))
        self.assertFails(result, *[f"hooks-audit: outside-roots: {path}" for path in outside])
        self.assertEqual(len(result.stdout.splitlines()), len(outside))

    def test_kind_mismatch(self):
        repo = Repo(self)
        blob = git(repo.dir, "hash-object", "-w", "--stdin", stdin="now a file\n")
        git(repo.dir, "update-index", "--cacheinfo", f"100644,{blob},link")
        repo.commit("fork")
        result = repo.audit(record(repo.base, hooks=[("link", "content")]))
        self.assertFails(result, "hooks-audit: kind-mismatch: link")
        self.assertPasses(repo.audit(record(repo.base, hooks=[("link", "type")])))

    def test_bad_base_malformed(self):
        repo = Repo(self)
        for upstream in ("xyz", None):
            with self.subTest(upstream=upstream):
                result = repo.audit(record(upstream))
                self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
                self.assertTrue(result.stdout.startswith("hooks-audit: bad-base:"), result.stdout)

    def test_bad_base_unavailable_object(self):
        repo = Repo(self)
        result = repo.audit(record("1234567890" * 4))
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertTrue(result.stdout.startswith("hooks-audit: bad-base:"), result.stdout)

    def test_bad_base_not_an_ancestor(self):
        repo = Repo(self)
        tree = git(repo.dir, "rev-parse", "HEAD^{tree}")
        unrelated = git(repo.dir, "commit-tree", tree, "-m", "unrelated root")
        result = repo.audit(record(unrelated))
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertTrue(result.stdout.startswith("hooks-audit: bad-base:"), result.stdout)

    def test_reads_the_index_not_the_working_tree(self):
        repo = Repo(self)
        write(repo.dir / "a.txt", "edited, not staged\n")
        write(repo.dir / "src/new.cpp", "untracked\n")
        self.assertPasses(repo.audit(record(repo.base)))

    def test_default_record_is_read_from_the_index(self):
        repo = Repo(self)
        roots = ("docs/upstream-hooks.md",)
        repo.stage("docs/upstream-hooks.md", record(repo.base, roots=roots))
        repo.stage("a.txt", "changed\n")
        write(repo.dir / "docs/upstream-hooks.md", record(repo.base, roots=roots, hooks=[("a.txt", "content")]))
        self.assertFails(repo.audit(None), "hooks-audit: unlisted-change: a.txt")


if __name__ == "__main__":
    unittest.main()
