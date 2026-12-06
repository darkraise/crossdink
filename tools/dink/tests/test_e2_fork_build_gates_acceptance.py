"""Acceptance tests for the E2 fork, build and gates spec (A1 to A3, A5 to A11, A14).

Written from the spec's acceptance text. Every test here is cheap and uses
temporary repositories or stub tools, so the script-tests step of
tools/dink/check stays bounded and never reaches a real toolchain or the
network. Checks that need either are skipped unless their variable is set:
DINK_ACCEPTANCE_EPIC_CLOSE=1 (A3's equality with refs/remotes/origin/upstream,
which the spec checks once) and DINK_ACCEPTANCE_BUILT=1 (A5's flash set from a
real build in build/dink/firmware/).
"""

import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.dink.tests import stubs
from tools.dink.tests import test_build as tb
from tools.dink.tests import test_check as tc
from tools.dink.tests import test_setup as ts

REPO = Path(__file__).resolve().parents[3]
AUDIT = REPO / "tools" / "dink" / "hooks-audit"
BASELINE = REPO / "tools" / "dink" / "baseline.py"
IMAGE_NAMES = ["bootloader.bin", "partitions.bin", "boot_app0.bin", "firmware.bin"]
HEX40 = r"[0-9a-f]{40}"


def git(directory, *arguments, stdin=None, check=True):
    done = subprocess.run(
        ["git", "-C", str(directory), "-c", "user.name=qa", "-c", "user.email=qa@example.invalid",
         "-c", "commit.gpgsign=false", *arguments],
        capture_output=True, text=True, encoding="utf-8", input=stdin,
    )
    if check and done.returncode != 0:
        raise AssertionError(f"git {arguments} failed: {done.stderr}")
    return done.stdout.strip()


def write(path, text):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def record_text():
    return git(REPO, "show", ":docs/upstream-hooks.md")


def record_field(name):
    match = re.search(rf"(?m)^{name}:\s*({HEX40})\s*$", record_text())
    assert match, f"docs/upstream-hooks.md has no {name}: line"
    return match.group(1)


def record_roots():
    block = record_text().split("## Additive roots", 1)[1].split("\n## ", 1)[0]
    return re.findall(r"(?m)^\s*[-*]\s+`([^`]+)`", block)


def record_hooks():
    block = record_text().split("\n## Hooks", 1)[1].split("\n## ", 1)[0]
    hooks = {}
    for line in block.splitlines():
        cells = [cell.strip().strip("`") for cell in line.strip().strip("|").split("|")]
        if line.strip().startswith("|") and len(cells) >= 2 and cells[1] in ("content", "type", "deleted"):
            hooks[cells[0]] = cells[1]
    return hooks


def under_roots(path, roots):
    for root in roots:
        body = "[^/]*".join(re.escape(piece) for piece in root.split("*"))
        pattern = body + ".+" if root.endswith("/") else body
        if re.fullmatch(pattern, path):
            return True
    return False


class Acceptance(unittest.TestCase):
    # ---------------------------------------------------------------- A1
    def test_A1_audit_exits_zero_on_the_finished_branch(self):
        done = subprocess.run([sys.executable, str(AUDIT), "--repo", str(REPO)],
                              capture_output=True, text=True, encoding="utf-8", timeout=120)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)

    def test_A1_every_difference_is_listed_and_every_addition_is_under_a_root(self):
        base, roots, hooks = record_field("upstream"), record_roots(), record_hooks()
        self.assertTrue(roots)
        fields = git(REPO, "diff", "--cached", "--name-status", "--no-renames", "-z", base).split("\0")
        changes = dict(zip(fields[1::2], fields[0::2]))
        kinds = {"D": "deleted", "T": "type", "M": "content"}
        modified = {path: kinds[status] for path, status in changes.items() if status != "A"}
        self.assertEqual(modified, hooks)
        for path, status in changes.items():
            if status == "A":
                self.assertTrue(under_roots(path, roots), f"{path} lies outside the additive roots")

    # ---------------------------------------------------------------- A2
    def audit_repo(self):
        directory = Path(tempfile.mkdtemp(prefix="qa-audit-"))
        self.addCleanup(stubs.remove, directory)
        subprocess.run(["git", "init", "-q", str(directory)], check=True, capture_output=True)
        git(directory, "config", "core.autocrlf", "false")
        for name in ("a.txt", "b.txt", "c.txt"):
            write(directory / name, name + "\n")
        git(directory, "add", ".")
        git(directory, "commit", "-q", "-m", "base")
        return directory, git(directory, "rev-parse", "HEAD")

    def audit(self, directory, base, hooks=(), upstream_line=None):
        line = f"upstream: {base}" if upstream_line is None else upstream_line
        rows = "".join(f"| `{path}` | {kind} | reason |\n" for path, kind in hooks)
        text = (f"# Upstream hooks\n\n## Base\n\n{line}\n\n## Additive roots\n\n- `tools/dink/`\n\n"
                f"## Hooks\n\n| Path | Kind | Reason |\n|---|---|---|\n{rows}\n## Baseline notes\n\n")
        write(directory.parent / (directory.name + "-record.md"), text)
        self.addCleanup(lambda: (directory.parent / (directory.name + "-record.md")).unlink(missing_ok=True))
        return subprocess.run(
            [sys.executable, str(AUDIT), "--repo", str(directory),
             "--record", str(directory.parent / (directory.name + "-record.md"))],
            capture_output=True, text=True, encoding="utf-8", timeout=120)

    def assertAuditFails(self, done, *names):
        output = done.stdout + done.stderr
        self.assertNotEqual(done.returncode, 0, output)
        for name in names:
            self.assertIn(name, output)

    def test_A2_a_clean_repository_passes(self):
        directory, base = self.audit_repo()
        done = self.audit(directory, base)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)

    def test_A2_a_modified_upstream_file_that_is_not_listed(self):
        directory, base = self.audit_repo()
        write(directory / "a.txt", "changed\n")
        git(directory, "add", "a.txt")
        self.assertAuditFails(self.audit(directory, base), "a.txt")
        listed = self.audit(directory, base, [("a.txt", "content")])
        self.assertEqual(listed.returncode, 0, listed.stdout + listed.stderr)

    def test_A2_a_deleted_upstream_file_that_is_not_listed_as_deleted(self):
        directory, base = self.audit_repo()
        git(directory, "rm", "-q", "b.txt")
        self.assertAuditFails(self.audit(directory, base), "b.txt")
        self.assertAuditFails(self.audit(directory, base, [("b.txt", "content")]), "b.txt")
        listed = self.audit(directory, base, [("b.txt", "deleted")])
        self.assertEqual(listed.returncode, 0, listed.stdout + listed.stderr)

    def test_A2_a_listed_file_that_does_not_differ_from_the_base(self):
        directory, base = self.audit_repo()
        self.assertAuditFails(self.audit(directory, base, [("c.txt", "content")]), "c.txt")

    def test_A2_a_new_tracked_file_outside_the_additive_roots(self):
        directory, base = self.audit_repo()
        write(directory / "elsewhere/new.txt", "new\n")
        git(directory, "add", "elsewhere/new.txt")
        self.assertAuditFails(self.audit(directory, base), "elsewhere/new.txt")
        git(directory, "rm", "-q", "--cached", "elsewhere/new.txt")
        write(directory / "tools/dink/new.txt", "new\n")
        git(directory, "add", "tools/dink/new.txt")
        inside = self.audit(directory, base)
        self.assertEqual(inside.returncode, 0, inside.stdout + inside.stderr)

    def test_A2_a_file_listed_as_content_whose_mode_changed(self):
        directory, base = self.audit_repo()
        git(directory, "update-index", "--chmod=+x", "a.txt")
        self.assertEqual(git(directory, "ls-files", "-s", "a.txt").split()[0], "100755")
        self.assertAuditFails(self.audit(directory, base, [("a.txt", "content")]), "a.txt")
        listed = self.audit(directory, base, [("a.txt", "type")])
        self.assertEqual(listed.returncode, 0, listed.stdout + listed.stderr)

    def test_A2_a_recorded_base_that_is_missing_unparseable_or_not_an_ancestor(self):
        directory, base = self.audit_repo()
        missing = self.audit(directory, base, upstream_line="sdk: " + "0" * 40)
        self.assertAuditFails(missing)
        self.assertTrue((missing.stdout + missing.stderr).strip())
        self.assertAuditFails(self.audit(directory, base, upstream_line="upstream: not-a-commit"), "not-a-commit")
        absent = "d" * 40
        self.assertAuditFails(self.audit(directory, base, upstream_line=f"upstream: {absent}"), absent)

        git(directory, "checkout", "-q", "-b", "side")
        write(directory / "side.txt", "side\n")
        git(directory, "add", "side.txt")
        git(directory, "commit", "-q", "-m", "side")
        side = git(directory, "rev-parse", "HEAD")
        git(directory, "checkout", "-q", "-")
        git(directory, "commit", "-q", "--allow-empty", "-m", "main moves on")
        self.assertAuditFails(self.audit(directory, base, upstream_line=f"upstream: {side}"), side)

    # ---------------------------------------------------------------- A3
    def test_A3_base_and_pre_merge_main_are_ancestors_of_head(self):
        for field in ("upstream", "pre-merge-main"):
            done = subprocess.run(["git", "-C", str(REPO), "merge-base", "--is-ancestor", record_field(field), "HEAD"])
            self.assertEqual(done.returncode, 0, f"{field} is not an ancestor of HEAD")

    @unittest.skipUnless(os.environ.get("DINK_ACCEPTANCE_EPIC_CLOSE") == "1",
                         "checked once at epic close: set DINK_ACCEPTANCE_EPIC_CLOSE=1")
    def test_A3_base_equals_the_origin_upstream_ref(self):
        self.assertEqual(record_field("upstream"), git(REPO, "rev-parse", "refs/remotes/origin/upstream"))

    def test_A3_the_sdk_submodule_is_the_private_fork_at_the_pinned_commit(self):
        urls = git(REPO, "config", "-f", ".gitmodules", "--get-regexp", r"^submodule\..*\.url$")
        self.assertRegex(urls, r"freeink-sdk\.url\s+\S*github\.com[:/][^/\s]+/crossdink-freeink-sdk(\.git)?\s*$")
        gitlink = git(REPO, "ls-files", "-s", "freeink-sdk").split()
        self.assertEqual(gitlink[0], "160000")
        self.assertEqual(gitlink[1], record_field("sdk"))

    def test_A3_the_pinned_sdk_commit_is_on_a_remote_ref_of_the_submodule(self):
        sdk = REPO / "freeink-sdk"
        pin = record_field("sdk")
        if not (sdk / ".git").exists() or subprocess.run(
                ["git", "-C", str(sdk), "cat-file", "-e", pin + "^{commit}"], capture_output=True).returncode != 0:
            self.skipTest("the submodule is not checked out here")
        if not git(sdk, "for-each-ref", "refs/remotes/origin/"):
            self.skipTest("the submodule has no fetched origin refs here")
        self.assertTrue(git(sdk, "for-each-ref", "--contains", pin, "refs/remotes/origin/"))

    # ---------------------------------------------------------------- A5
    def assert_flash_set(self, folder):
        folder = Path(folder)
        self.assertEqual(sorted(path.name for path in folder.iterdir()), sorted(IMAGE_NAMES + ["manifest.json"]))
        manifest = json.loads((folder / "manifest.json").read_text(encoding="utf-8"))
        records = []

        def walk(node):
            if isinstance(node, dict):
                records.append(node)
                for value in node.values():
                    walk(value)
            elif isinstance(node, list):
                for value in node:
                    walk(value)

        walk(manifest)
        for name in IMAGE_NAMES:
            digest = hashlib.sha256((folder / name).read_bytes()).hexdigest()
            owners = [r for r in records
                      if any(isinstance(v, str) and v.replace("\\", "/").rsplit("/", 1)[-1] == name for v in r.values())]
            self.assertTrue(owners, f"{name} is not in the manifest")
            self.assertTrue(any(digest in [str(v).lower() for v in r.values()] for r in owners),
                            f"{name}: no SHA-256 in the manifest matches the file")
            self.assertTrue(any(any("offset" in key.lower() and str(value).strip() not in ("", "None")
                                    for key, value in r.items()) for r in owners),
                            f"{name}: the manifest gives no offset")

    def test_A5_a_build_leaves_the_four_images_and_a_matching_manifest(self):
        fixture = tb.Fixture(self)
        done = fixture.build()
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assert_flash_set(fixture.out)

    @unittest.skipUnless(os.environ.get("DINK_ACCEPTANCE_BUILT") == "1",
                         "needs a real build: set DINK_ACCEPTANCE_BUILT=1 after tools/dink/build")
    def test_A5_the_real_build_output_is_a_complete_flash_set(self):
        self.assert_flash_set(REPO / "build/dink/firmware")

    # ---------------------------------------------------------------- A6
    def test_A6_no_script_invokes_an_upload_erase_or_flash_write_command(self):
        listing = git(REPO, "ls-files", "-z", "tools/dink").split("\0")
        scripts = [name for name in listing if name and not name.startswith("tools/dink/tests/")]
        self.assertIn("tools/dink/build", scripts)
        pattern = re.compile(
            r"\bespflash\b|write[_-]flash|erase[_-]flash|erase[_-]region|\buploadfs\b"
            r"|(-t|--target)[ =]+(upload|erase)\b|\bdfu-util\b|\bavrdude\b", re.I)
        offenders = []
        for name in scripts:
            for number, line in enumerate((REPO / name).read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                if pattern.search(line):
                    offenders.append(f"{name}:{number}: {line.strip()}")
        self.assertEqual(offenders, [])

    def test_A6_build_succeeds_with_no_device_and_calls_no_upload_target(self):
        fixture = tb.Fixture(self)
        done = fixture.build()
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        calls = stubs.calls(fixture.stub_dir, "pio")
        self.assertTrue(calls)
        for line in calls:
            self.assertNotRegex(line, r"upload|erase|(^|\s)(-t|--target)\b")

    # ---------------------------------------------------------------- A7
    def test_A7_build_refuses_when_platformio_local_ini_exists(self):
        fixture = tb.Fixture(self)
        write(fixture.root / "platformio.local.ini", "[env]\n")
        done = fixture.build()
        self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("platformio.local.ini", done.stdout + done.stderr)
        self.assertFalse(fixture.manifest().exists())

    def test_A7_a_failed_build_leaves_no_manifest_and_no_planted_image(self):
        fixture = tb.Fixture(self)
        fixture.plant_old_set()
        write(fixture.stub_dir / "run.fail", "")
        done = fixture.build()
        self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertFalse(fixture.manifest().exists())
        for name in IMAGE_NAMES:
            self.assertFalse((fixture.out / name).exists(), name)

    # ---------------------------------------------------------------- A8
    def test_A8_check_exits_zero_prints_six_result_lines_and_leaves_status_alone(self):
        fixture = tc.Fixture(self)
        before = git(fixture.root, "status", "--porcelain")
        done = fixture.check()
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        results = [line for line in done.stdout.splitlines() if re.fullmatch(r"check: \S+ ok", line)]
        self.assertEqual(len(results), 6, done.stdout)
        self.assertEqual(len(set(results)), 6)
        self.assertEqual(git(fixture.root, "status", "--porcelain"), before)

    # ---------------------------------------------------------------- A9
    FORMAT_STUB = (
        'for f in "$@"; do\n'
        '  if [ -f "$f" ] && grep -q BADFORMAT "$f"; then echo "$f:1:1: error: code should be clang-formatted '
        '[-Wclang-format-violations]" >&2; exit 1; fi\n'
        "done\nexit 0"
    )

    def failure_names(self, fixture, done):
        self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
        match = re.search(r"(?m)^check: (\S+) FAILED.*?(build/dink/logs/[\w.-]+\.log)", done.stdout)
        self.assertIsNotNone(match, done.stdout)
        self.assertTrue((fixture.root / match.group(2)).is_file())
        return match.group(1).lower(), match.group(2)

    def test_A9_a_mis_formatted_untracked_file_under_an_additive_root_fails_check(self):
        fixture = tc.Fixture(self, clang_format=self.FORMAT_STUB)
        write(fixture.root / "src/dink/Good.cpp", "int good;\n")
        self.assertEqual(fixture.check().returncode, 0)
        write(fixture.root / "src/dink/Bad.cpp", "int  BADFORMAT ;\n")
        self.assertEqual(git(fixture.root, "ls-files", "src/dink"), "")
        step, log = self.failure_names(fixture, fixture.check())
        self.assertTrue(step.startswith("format"), step)
        self.assertTrue(log.startswith("build/dink/logs/format"), log)

    def test_A9_a_failing_host_test_fails_check(self):
        fixture = tc.Fixture(self)
        write(fixture.stub_dir / "ctest.out", "The following tests FAILED:\n  1 - Parser.One (Failed)\n")
        write(fixture.stub_dir / "ctest.exit", "8")
        step, log = self.failure_names(fixture, fixture.check())
        self.assertIn("host", step)
        self.assertIn("host", log)

    # ---------------------------------------------------------------- A10
    def baseline_case(self, entries, notes, targets=("BarTest",), tests=("Foo",), files=()):
        directory = Path(tempfile.mkdtemp(prefix="qa-baseline-"))
        self.addCleanup(stubs.remove, directory)
        write(directory / "baseline.txt", "".join(" ".join(e) + "\n" for e in entries))
        rows = "".join(f"| {' | '.join(n)} | upstream fails |\n" for n in notes)
        write(directory / "record.md",
              "# Upstream hooks\n\n## Base\n\nupstream: " + "1" * 40 + "\n\n## Additive roots\n\n- `src/dink/`\n\n"
              "## Hooks\n\n| Path | Kind | Reason |\n|---|---|---|\n\n"
              "## Baseline notes\n\n| Platform | Kind | Name | Failure |\n|---|---|---|---|\n" + rows)
        write(directory / "targets.txt", "".join(t + "\n" for t in targets))
        write(directory / "tests.txt", "".join(t + "\n" for t in tests))
        if files:
            subprocess.run(["git", "init", "-q", str(directory)], check=True, capture_output=True)
        for name in files:
            write(directory / name, "int x;\n")
            git(directory, "add", name)
        return directory

    def validate(self, directory, platform="windows"):
        return subprocess.run(
            [sys.executable, str(BASELINE), "validate", "--record", "record.md", "--platform", platform,
             "--targets", "targets.txt", "--tests", "tests.txt", "--baseline", "baseline.txt"],
            cwd=directory, capture_output=True, text=True, encoding="utf-8", timeout=60)

    def test_A10_a_consistent_baseline_validates(self):
        entries = [("windows", "test", "Foo"), ("windows", "build-target", "BarTest"),
                   ("windows", "cppcheck-file", "src/old.cpp")]
        directory = self.baseline_case(entries, entries, files=["src/old.cpp"])
        done = self.validate(directory)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)

    def test_A10_an_entry_under_an_additive_root_fails(self):
        entry = [("windows", "cppcheck-file", "src/dink/x.cpp")]
        directory = self.baseline_case(entry, entry, files=["src/dink/x.cpp"])
        done = self.validate(directory)
        self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("src/dink/x.cpp", done.stdout + done.stderr)

    def test_A10_an_entry_without_a_note_fails(self):
        directory = self.baseline_case([("windows", "test", "Foo")], [])
        done = self.validate(directory)
        self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("Foo", done.stdout + done.stderr)

    def test_A10_a_note_without_an_entry_fails(self):
        directory = self.baseline_case([], [("windows", "test", "Foo")])
        done = self.validate(directory)
        self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("Foo", done.stdout + done.stderr)

    def test_A10_an_entry_naming_something_that_does_not_exist_fails(self):
        for entry in (("windows", "build-target", "Ghost"), ("windows", "test", "Ghost"),
                      ("windows", "cppcheck-file", "src/ghost.cpp")):
            with self.subTest(entry=entry):
                directory = self.baseline_case([entry], [entry])
                done = self.validate(directory)
                self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
                self.assertIn("Ghost" if "Ghost" in entry[2] else "ghost", done.stdout + done.stderr)

    def test_A10_an_entry_for_windows_does_not_remove_the_suite_from_the_linux_list(self):
        directory = self.baseline_case([("windows", "test", "Foo"), ("linux", "test", "Bar")], [])

        def listed(platform):
            done = subprocess.run(
                [sys.executable, str(BASELINE), "list", "--platform", platform, "--kind", "test",
                 "--baseline", "baseline.txt"],
                cwd=directory, capture_output=True, text=True, encoding="utf-8", timeout=60)
            self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
            return done.stdout.split()

        self.assertEqual(listed("linux"), ["Bar"])
        self.assertEqual(listed("windows"), ["Foo"])

    def test_A10_a_windows_entry_leaves_the_linux_ctest_run_unfiltered(self):
        fixture = tc.Fixture(self, entries=(("windows", "test", "Zip.One"),), platform="linux")
        done = fixture.check()
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        runs = fixture.ctest_runs()
        self.assertTrue(runs)
        for run in runs:
            self.assertNotIn("-E", run.split())

    def test_A10_check_fails_when_an_entry_names_something_under_an_additive_root(self):
        fixture = tc.Fixture(self, entries=(("linux", "cppcheck-file", "src/dink/x.cpp"),), platform="linux")
        done = fixture.check()
        self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("FAILED", done.stdout)

    # --------------------------------------------------------------- A11
    def test_A11_a_second_setup_installs_nothing_and_lists_each_tool_with_its_version(self):
        for platform in ("windows", "linux"):
            with self.subTest(platform=platform):
                fixture = ts.Fixture(self, platform=platform, stub_bodies=ts.stateful_stubs(), venv=False)
                first = fixture.setup()
                self.assertEqual(first.returncode, 0, first.stdout + first.stderr)
                fixture.forget_calls()
                second = fixture.setup()
                self.assertEqual(second.returncode, 0, second.stdout + second.stderr)
                for installer in ("winget", "pacman", "apt-get"):
                    self.assertEqual(fixture.calls(installer), [], installer)
                for call in fixture.calls("pip") + fixture.calls("uv"):
                    self.assertNotRegex(call, r"^(pip )?install\b")
                self.assertEqual([c for c in fixture.calls("pio") if c.startswith("pkg install")], [])
                for tool, version in (("python", "3.13.1"), ("cmake", "3.31.2"), ("ninja", "1.12.1"),
                                      ("clang-format", "21.1.0")):
                    self.assertRegex(second.stdout, rf"(?m)^.*{re.escape(tool)}.*{re.escape(version)}.*$")

    def test_A11_check_passes_on_a_complete_toolchain(self):
        done = ts.Fixture(self).setup("--check")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)

    def test_A11_check_names_a_missing_tool(self):
        for tool in ("cmake", "ninja", "clang-format"):
            with self.subTest(tool=tool):
                bodies = ts.base_stubs()
                del bodies[tool]
                done = ts.Fixture(self, stub_bodies=bodies).setup("--check")
                self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
                self.assertIn(tool, done.stdout + done.stderr)

    def test_A11_check_names_a_tool_at_another_version(self):
        for tool, body in (("clang-format", 'echo "clang-format version 19.1.0"'),
                           ("python", 'if [ "${1:-}" = --version ]; then echo "Python 3.12.4"; exit 0; fi\n'
                                      f'exec "{Path(sys.executable).as_posix()}" "$@"')):
            with self.subTest(tool=tool):
                bodies = ts.base_stubs()
                bodies[tool] = body
                done = ts.Fixture(self, stub_bodies=bodies).setup("--check")
                self.assertNotEqual(done.returncode, 0, done.stdout + done.stderr)
                self.assertIn(tool, done.stdout + done.stderr)

    # --------------------------------------------------------------- A14
    def test_A14_claude_md_is_a_regular_file_and_agent_rules_match_the_base(self):
        self.assertEqual(git(REPO, "ls-files", "-s", "CLAUDE.md").split()[0], "100644")
        base = record_field("upstream")
        self.assertEqual(git(REPO, "diff", "--cached", "--name-only", base, "--", "AGENTS.md", ".agents"), "")
        self.assertTrue(git(REPO, "ls-files", "AGENTS.md", ".agents"))


if __name__ == "__main__":
    unittest.main()
