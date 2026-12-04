import json
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
STEPS = ["tools", "format", "static", "host-tests", "audit", "script-tests"]
SDK_URL = "https://github.com/alice/crossdink-freeink-sdk.git"
COPIED = ("check", "baseline.py", "roots.py", "env.sh", "pio_launch.py", "hooks-audit")

PIO_STUB = """
case "${1:-} ${2:-}" in
  "project config") cat "$DINK_STUB_DIR/config.json" ;;
  "check "*)
    [ ! -e "$DINK_STUB_DIR/check.out" ] || cat "$DINK_STUB_DIR/check.out"
    [ ! -e "$DINK_STUB_DIR/check.fail" ] || exit 1
    ;;
esac
exit 0
"""
CMAKE_STUB = """
if [ "${1:-}" = --build ]; then
  if [ -e "$DINK_STUB_DIR/build.remove" ]; then
    while IFS= read -r file; do rm -f "$file"; done < "$DINK_STUB_DIR/build.remove"
    exit 1
  fi
  [ ! -e "$DINK_STUB_DIR/build.fail" ] || exit 1
  case "${2:-}" in
    */build/dink/test-dink) [ ! -e "$DINK_STUB_DIR/build.dink.fail" ] || exit 1 ;;
  esac
fi
exit 0
"""
NINJA_STUB = """
case " $* " in
  *" -n "*)
    for last; do :; done
    if grep -q -x -F "$last" "$DINK_STUB_DIR/ninja.dirty" 2>/dev/null; then
      echo "[1/1] Linking CXX executable $last"
    else
      echo "ninja: no work to do."
    fi
    exit 0
    ;;
esac
echo "all: phony"
echo "parser/CMakeFiles/alpha_test.dir/AlphaTest.cpp.o: CXX_COMPILER__alpha_test_"
echo "parser/alpha_test: CXX_EXECUTABLE_LINKER__alpha_test_"
echo "parser/alpha_test_abc_tests.cmake: CXX_EXECUTABLE_LINKER__alpha_test_"
echo "$DINK_ROOT/build/test/parser/alpha_test_abc_tests.cmake: CXX_EXECUTABLE_LINKER__alpha_test_"
echo "zip/beta_test: CXX_EXECUTABLE_LINKER__beta_test_"
"""
CTEST_STUB = """
{ pwd -W 2>/dev/null || pwd; } >> "$DINK_STUB_DIR/ctest.dirs"
case " $* " in
  *" --show-only=json-v1 "*)
    cat "$DINK_STUB_DIR/ctest.json"
    exit 0
    ;;
esac
printf '%s %s\\n' "${PYTHONUTF8:-}" "${PYTHONIOENCODING:-}" >> "$DINK_STUB_DIR/ctest.env"
[ ! -e "$DINK_STUB_DIR/ctest.out" ] || cat "$DINK_STUB_DIR/ctest.out"
case "$PWD" in
  */build/dink/test-dink) [ ! -e "$DINK_STUB_DIR/ctest.dink.exit" ] || exit "$(cat "$DINK_STUB_DIR/ctest.dink.exit")" ;;
esac
[ ! -e "$DINK_STUB_DIR/ctest.exit" ] || exit "$(cat "$DINK_STUB_DIR/ctest.exit")"
exit 0
"""
BAD_FORMAT_STUB = """
case " $* " in *" BAD "*) exit 1 ;; esac
exit 0
"""
VIOLATIONS_STUB = """
for _ in 1 2; do
  echo "src/x.cpp:3:1: error: code should be clang-formatted [-Wclang-format-violations]" >&2
done
exit 1
"""
SENTINEL = """import os
import unittest
from pathlib import Path


class SentinelTest(unittest.TestCase):
    def test_runs(self):
        Path(os.environ["DINK_STUB_DIR"], "sentinel.ran").write_text("ran")
        FAIL
"""


def git(directory: Path, *arguments: str) -> str:
    return subprocess.run(
        ["git", "-C", str(directory), "-c", "user.name=dink", "-c", "user.email=dink@example.invalid",
         "-c", "commit.gpgsign=false", *arguments],
        check=True, capture_output=True, text=True,
    ).stdout.strip()


def init(directory: Path) -> None:
    subprocess.run(["git", "init", "-q", str(directory)], check=True, capture_output=True)
    git(directory, "config", "core.autocrlf", "false")


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


class Fixture:
    def __init__(self, test, *, entries=(), platform="linux", setup_stub="exit 0", clang_format="exit 0",
                 sentinel_fails=False, gitmodules_url=SDK_URL, sdk_on_origin=True, sdk_branch_deleted=False,
                 roots=()):
        self.root = Path(tempfile.mkdtemp(prefix="dink-check-"))
        self.side = Path(tempfile.mkdtemp(prefix="dink-check-side-"))
        test.addCleanup(stubs.remove, self.root)
        test.addCleanup(stubs.remove, self.side)
        init(self.root)

        self.sdk = self.root / "freeink-sdk"
        init(self.sdk)
        write(self.sdk / "sdk.txt", "sdk\n")
        git(self.sdk, "add", "sdk.txt")
        git(self.sdk, "commit", "-q", "-m", "sdk")
        bare = (self.side / "sdk.git").as_posix()
        subprocess.run(["git", "clone", "-q", "--bare", str(self.sdk), bare], check=True, capture_output=True)
        if not sdk_on_origin:
            write(self.sdk / "sdk.txt", "never pushed\n")
            git(self.sdk, "commit", "-q", "-am", "local only")
        git(self.sdk, "config", "remote.origin.url", SDK_URL)
        git(self.sdk, "config", "remote.origin.fetch", "+refs/heads/*:refs/remotes/origin/*")
        git(self.sdk, "config", f"url.{bare}.insteadOf", SDK_URL)
        if sdk_branch_deleted:
            # The pin is held by one origin branch, which is deleted after this clone fetched it.
            write(self.sdk / "sdk.txt", "on a branch that goes away\n")
            git(self.sdk, "commit", "-q", "-am", "branch only")
            git(self.sdk, "push", "-q", "origin", "HEAD:refs/heads/gone")
            git(self.sdk, "fetch", "-q", "origin")
            subprocess.run(["git", "-C", bare, "update-ref", "-d", "refs/heads/gone"], check=True, capture_output=True)

        write(self.root / "test/CMakeLists.txt", "cmake_minimum_required(VERSION 3.20)\n")
        write(self.root / ".gitignore", "/build/\n")
        write(self.root / "src/x.cpp", "int x;\n")
        write(self.root / ".gitmodules",
              f'[submodule "freeink-sdk"]\n\tpath = freeink-sdk\n\turl = {gitmodules_url}\n')
        git(self.root, "add", "test", ".gitignore", "src", ".gitmodules", "freeink-sdk")
        git(self.root, "commit", "-q", "-m", "base")
        base = git(self.root, "rev-parse", "HEAD")

        (self.root / "tools/dink").mkdir(parents=True)
        for name in COPIED:
            shutil.copyfile(REPO / "tools/dink" / name, self.root / "tools/dink" / name)
        lines = [" ".join(entry) for entry in entries]
        write(self.root / "tools/dink/baseline.txt", "".join(line + "\n" for line in lines))
        write(self.root / "tools/dink/sentinel/__init__.py", "")
        write(self.root / "tools/dink/sentinel/test_sentinel.py",
              SENTINEL.replace("FAIL", 'self.fail("sentinel failure text")' if sentinel_fails else "pass"))
        notes = "".join(f"| {' | '.join(entry)} | upstream fails here |\n" for entry in entries)
        write(self.root / "docs/upstream-hooks.md",
              f"# Upstream hooks\n\n## Base\n\nupstream: {base}\nsdk: {'2' * 40}\npre-merge-main: {'3' * 40}\n\n"
              "## Additive roots\n\n- `tools/dink/`\n- `src/dink/`\n- `docs/upstream-hooks.md`\n"
              + "".join(f"- `{root}`\n" for root in roots) + "\n"
              "## Hooks\n\n| Path | Kind | Reason |\n|---|---|---|\n\n"
              "## Baseline notes\n\n| Platform | Kind | Name | Failure |\n|---|---|---|---|\n" + notes)
        git(self.root, "add", "tools", "docs")
        git(self.root, "commit", "-q", "-m", "crossdink")
        git(self.root, "config", "remote.origin.url", "https://github.com/alice/crossdink.git")

        self.env, self.stub_dir = stubs.make_env(
            {"clang-format": clang_format, "pio": PIO_STUB, "cmake": CMAKE_STUB, "ninja": NINJA_STUB,
             "ctest": CTEST_STUB},
            platform=platform, root=self.root.as_posix(), tools={"setup": setup_stub},
        )
        test.addCleanup(stubs.remove, self.stub_dir)
        self.env["DINK_TESTS_DIR"] = (self.root / "tools/dink/sentinel").as_posix()
        self.env.pop("DINK_CHECK_FLAGS_MODE", None)
        write(self.stub_dir / "config.json", json.dumps(
            [["platformio", [["default_envs", ["default"]]]],
             ["env:metalio_eink4_plus", [["check_tool", ["cppcheck"]], ["check_flags", ["--a", "--b"]]]]]))
        self.use_tree(self.root)

    def executable(self, tree: Path, name: str) -> Path:
        return tree / "build/test" / {"alpha_test": "parser", "beta_test": "zip"}[name] / name

    def use_tree(self, tree: Path) -> None:
        for name in ("alpha_test", "beta_test"):
            write(self.executable(tree, name), "built\n")
        write(self.stub_dir / "ctest.json", json.dumps({"tests": [
            {"name": "Parser.One", "command": [self.executable(tree, "alpha_test").as_posix()]},
            {"name": "Zip.One", "command": [self.executable(tree, "beta_test").as_posix()]},
        ]}))

    def build_removes(self, tree: Path, *names: str) -> None:
        write(self.stub_dir / "build.remove", "".join(self.executable(tree, name).as_posix() + "\n" for name in names))

    def discovery_crashes(self, tree: Path) -> None:
        """The build fails with beta_test left on disk, and CTest lists its placeholder."""
        write(self.stub_dir / "build.fail", "")
        write(self.stub_dir / "ctest.json", json.dumps({"tests": [
            {"name": "Parser.One", "command": [self.executable(tree, "alpha_test").as_posix()]},
            {"name": "beta_test_NOT_BUILT", "command": ["beta_test_NOT_BUILT"]},
        ]}))

    def check(self, *arguments: str) -> subprocess.CompletedProcess:
        return subprocess.run(
            [stubs.bash(), (self.root / "tools/dink/check").as_posix(), *arguments],
            env=self.env, capture_output=True, text=True, encoding="utf-8", timeout=300,
        )

    def calls(self, name: str, prefix: str = "") -> list[str]:
        return [line for line in stubs.calls(self.stub_dir, name) if line.startswith(prefix)]

    def ctest_runs(self) -> list[str]:
        return [line for line in self.calls("ctest") if "--show-only" not in line]

    def log(self, step: str) -> str:
        return (self.root / "build/dink/logs" / f"{step}.log").read_text(encoding="utf-8", errors="replace")


class CheckTest(unittest.TestCase):
    def assertFailsAt(self, result, step: str):
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn(f"check: {step} FAILED — see build/dink/logs/{step}.log", result.stdout.splitlines())

    def assertPasses(self, result):
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(result.stdout.splitlines(), [f"check: {step} ok" for step in STEPS])

    def test_all_steps_pass(self):
        fixture = Fixture(self)
        before = git(fixture.root, "status", "--porcelain")
        self.assertPasses(fixture.check())
        for step in STEPS:
            self.assertTrue((fixture.root / "build/dink/logs" / f"{step}.log").is_file(), step)
        self.assertTrue((fixture.stub_dir / "sentinel.ran").is_file())
        self.assertEqual(git(fixture.root, "status", "--porcelain"), before)
        interpreter = sys.executable.replace("\\", "/")
        self.assertTrue(fixture.calls("cmake", "-S ")[0].endswith(f" -DPython3_EXECUTABLE={interpreter}"))
        environment = (fixture.stub_dir / "ctest.env").read_text().splitlines()
        self.assertEqual(environment, ["1 utf-8"])
        logs = fixture.root / "build/dink/logs"
        self.assertEqual((logs / "target-paths.txt").read_text().splitlines(),
                         ["alpha_test parser/alpha_test", "beta_test zip/beta_test"])
        self.assertEqual((logs / "test-owners.txt").read_text().splitlines(),
                         ["Parser.One alpha_test", "Zip.One beta_test"])
        self.assertEqual(
            fixture.calls("pio", "check "),
            ["check -e metalio_eink4_plus --fail-on-defect low --fail-on-defect medium --fail-on-defect high"
             " --flags --a --b"])

    def test_failing_setup_reports_both_lines(self):
        fixture = Fixture(self, setup_stub="exit 1")
        result = fixture.check()
        self.assertFailsAt(result, "tools")
        self.assertIn("run tools/dink/setup", result.stdout.splitlines())
        self.assertEqual(fixture.calls("clang-format"), [])

    def test_misformatted_untracked_file_fails_format(self):
        fixture = Fixture(self, clang_format=BAD_FORMAT_STUB.replace("BAD", "src/dink/bad.cpp"))
        write(fixture.root / "src/dink/bad.cpp", "int  bad;\n")
        self.assertFailsAt(fixture.check(), "format")
        self.assertEqual(fixture.calls("pio", "check "), [])

    def test_misformatted_file_with_a_non_ascii_name_fails_format(self):
        name = "src/dink/Ti\u1ebfngVi\u1ec7t.cpp"
        fixture = Fixture(self, clang_format=BAD_FORMAT_STUB.replace("BAD", name))
        write(fixture.root / name, "int  bad;\n")
        self.assertFailsAt(fixture.check(), "format")

    def test_format_file_entry_skips_that_file_on_its_platform(self):
        stub = BAD_FORMAT_STUB.replace("BAD", "src/x.cpp")
        listed = Fixture(self, entries=[("linux", "format-file", "src/x.cpp")], clang_format=stub)
        self.assertIn("check: format ok", listed.check().stdout.splitlines())
        self.assertFalse([call for call in listed.calls("clang-format") if "src/x.cpp" in call])
        self.assertTrue(listed.calls("pio", "check "))
        elsewhere = Fixture(self, entries=[("windows", "format-file", "src/x.cpp")], clang_format=stub)
        self.assertFailsAt(elsewhere.check(), "format")

    def test_failing_host_test_fails_host_tests(self):
        fixture = Fixture(self)
        write(fixture.stub_dir / "ctest.exit", "8")
        self.assertFailsAt(fixture.check(), "host-tests")

    def test_platform_entries_apply_to_their_platform_only(self):
        entries = [("windows", "test", "Parser.One")]
        linux = Fixture(self, entries=entries, platform="linux")
        self.assertPasses(linux.check())
        self.assertNotIn("Parser", linux.ctest_runs()[0])
        windows = Fixture(self, entries=entries, platform="windows")
        self.assertPasses(windows.check())
        self.assertIn("-E ^(Parser\\.One)$", windows.ctest_runs()[0])

    def test_unbuilt_executable_must_be_listed(self):
        unlisted = Fixture(self)
        unlisted.build_removes(unlisted.root, "beta_test")
        self.assertFailsAt(unlisted.check(), "host-tests")
        self.assertIn("not in the baseline: beta_test", unlisted.log("host-tests"))

        entries = [("linux", "build-target", "beta_test")]
        listed = Fixture(self, entries=entries)
        listed.build_removes(listed.root, "beta_test")
        self.assertPasses(listed.check())
        self.assertIn("-E ^(Zip\\.One)$", listed.ctest_runs()[0])

        another = Fixture(self, entries=entries)
        another.build_removes(another.root, "beta_test", "alpha_test")
        self.assertFailsAt(another.check(), "host-tests")
        self.assertIn("not in the baseline: alpha_test", another.log("host-tests"))

    def test_stale_executable_of_a_failed_build_counts_as_unbuilt(self):
        fixture = Fixture(self, entries=[("linux", "build-target", "beta_test")])
        fixture.build_removes(fixture.root, "beta_test")
        write(fixture.stub_dir / "ninja.dirty", "parser/alpha_test\n")
        self.assertFailsAt(fixture.check(), "host-tests")
        self.assertTrue(fixture.executable(fixture.root, "alpha_test").is_file())
        self.assertIn("not in the baseline: alpha_test", fixture.log("host-tests"))

    def test_discovery_crash_counts_as_unbuilt(self):
        unlisted = Fixture(self)
        unlisted.discovery_crashes(unlisted.root)
        self.assertFailsAt(unlisted.check(), "host-tests")
        self.assertIn("not in the baseline: beta_test", unlisted.log("host-tests"))

        listed = Fixture(self, entries=[("linux", "build-target", "beta_test")])
        listed.discovery_crashes(listed.root)
        self.assertPasses(listed.check())
        self.assertIn("-E ^(beta_test_NOT_BUILT)$", listed.ctest_runs()[0])

        measured = Fixture(self)
        tree = measured.side / "tree"
        init(tree)
        write(tree / "test/CMakeLists.txt", "cmake_minimum_required(VERSION 3.20)\n")
        git(tree, "add", "test")
        measured.use_tree(tree)
        measured.discovery_crashes(tree)
        report = measured.side / "report.md"
        result = measured.check("--measure", "--tree", tree.as_posix(), "--report", report.as_posix())
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertRegex(report.read_text(encoding="utf-8"),
                         r"Executables that failed to build \(1\):\n\n- `beta_test`\n")

        unexplained = Fixture(self)
        write(unexplained.stub_dir / "build.fail", "")
        self.assertFailsAt(unexplained.check(), "host-tests")
        self.assertIn("the build failed, yet every executable was built", unexplained.log("host-tests"))

    def test_audit_step_fails_when_sdk_commit_not_on_origin(self):
        fixture = Fixture(self, sdk_on_origin=False)
        self.assertFailsAt(fixture.check(), "audit")
        self.assertIn("is on no origin ref", fixture.log("audit"))

    def test_audit_step_fails_when_the_sdk_branch_holding_the_pin_was_deleted(self):
        fixture = Fixture(self, sdk_branch_deleted=True)
        self.assertFailsAt(fixture.check(), "audit")
        self.assertIn("is on no origin ref", fixture.log("audit"))

    def test_baseline_entry_under_an_additive_root_fails_audit(self):
        entries = [("linux", "test", "Parser.One"), ("linux", "build-target", "alpha_test")]
        fixture = Fixture(self, entries=entries, roots=("test/parser/",))
        self.assertFailsAt(fixture.check(), "audit")
        for entry in entries:
            self.assertIn(f"baseline: additive-root: {' '.join(entry)}", fixture.log("audit").splitlines())

    def test_audit_step_fails_on_another_owners_sdk(self):
        other = "https://github.com/mallory/crossdink-freeink-sdk.git"
        fixture = Fixture(self, gitmodules_url=other)
        self.assertFailsAt(fixture.check(), "audit")
        self.assertIn(f"audit: .gitmodules names {other}", fixture.log("audit"))

        fixture = Fixture(self)
        git(fixture.sdk, "config", "remote.origin.url", other)
        self.assertFailsAt(fixture.check(), "audit")
        self.assertIn(f"audit: the submodule's origin is {other}", fixture.log("audit"))

        fixture = Fixture(self)
        self.assertNotEqual(git(fixture.sdk, "remote", "get-url", "origin"), SDK_URL)
        for origin in ("https://github.com/alice/crossdink.git", "https://github.com/alice/crossdink",
                       "git@github.com:alice/crossdink.git"):
            git(fixture.root, "config", "remote.origin.url", origin)
            self.assertPasses(fixture.check())

    def static_flags(self, mode: str, entries) -> str | None:
        fixture = Fixture(self, entries=entries)
        fixture.env["DINK_CHECK_FLAGS_MODE"] = mode
        self.assertPasses(fixture.check())
        call = fixture.calls("pio", "check ")[0]
        return call.split("--flags ", 1)[1] if "--flags" in call else None

    def test_static_flags_in_replace_mode(self):
        entries = [("linux", "cppcheck-file", "src/x.cpp")]
        self.assertEqual(self.static_flags("replace", entries), "--a --b --suppress=*:src/x.cpp")

    def test_static_flags_in_append_mode(self):
        entries = [("linux", "cppcheck-file", "src/x.cpp")]
        self.assertEqual(self.static_flags("append", entries), "--suppress=*:src/x.cpp")
        self.assertIsNone(self.static_flags("append", []))

    def test_static_fails_on_a_defect_or_an_unreadable_configuration(self):
        defect = Fixture(self)
        write(defect.stub_dir / "check.fail", "")
        self.assertFailsAt(defect.check(), "static")
        self.assertEqual(defect.calls("cmake"), [])

        other_env = [["env:other", [["check_flags", ["--a"]]]]]
        no_flags = [["env:metalio_eink4_plus", [["check_tool", ["cppcheck"]]]]]
        for name, text in (("no_env", json.dumps(other_env)), ("no_check_flags", json.dumps(no_flags)),
                           ("not_json", "pio crashed\n")):
            with self.subTest(name):
                fixture = Fixture(self, entries=[("linux", "cppcheck-file", "src/x.cpp")])
                write(fixture.stub_dir / "config.json", text)
                self.assertFailsAt(fixture.check(), "static")
                self.assertEqual(fixture.calls("pio", "check "), [])

    def test_script_tests_step_propagates_failure(self):
        fixture = Fixture(self, sentinel_fails=True)
        self.assertFailsAt(fixture.check(), "script-tests")
        self.assertIn("sentinel failure text", fixture.log("script-tests"))

    def test_measure_runs_every_step_and_writes_the_report(self):
        fixture = Fixture(self, clang_format=VIOLATIONS_STUB)
        tree = fixture.side / "tree"
        init(tree)
        write(tree / "src/x.cpp", "int x;\n")
        write(tree / "test/CMakeLists.txt", "cmake_minimum_required(VERSION 3.20)\n")
        git(tree, "add", "src", "test")
        fixture.use_tree(tree)
        fixture.build_removes(tree, "beta_test")
        write(fixture.stub_dir / "check.out",
              f"{tree.as_posix()}/src/a.cpp:10: [medium:warning] Something odd [oddId]\n"
              "lib\\b.cpp:3: [low:style] Another thing [otherId]\n")
        write(fixture.stub_dir / "check.fail", "")
        write(fixture.stub_dir / "ctest.out", "The following tests FAILED:\n\t  2 - Zip.One (Failed)\n")
        write(fixture.stub_dir / "ctest.exit", "8")
        report = fixture.side / "report.md"

        result = fixture.check("--measure", "--tree", tree.as_posix(), "--report", report.as_posix())
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        where = tree.as_posix()
        self.assertIn(f"-d {where}", fixture.calls("pio", "check ")[0])
        self.assertIn(f"-d {where}", fixture.calls("pio", "run ")[0])
        self.assertIn(f"-S {where}/test -B {where}/build/test", fixture.calls("cmake", "-S ")[0])
        self.assertTrue(fixture.calls("cmake", f"--build {where}/build/test"))
        directories = (fixture.stub_dir / "ctest.dirs").read_text().splitlines()
        self.assertEqual(len(directories), 2)
        for directory in directories:
            self.assertTrue(Path(directory).samefile(tree / "build/test"), directory)
        self.assertNotIn("--test-dir", "".join(fixture.calls("ctest")))
        self.assertTrue(fixture.calls("clang-format"))

        text = report.read_text(encoding="utf-8")
        for step, outcome in (("format", "fail"), ("static", "fail"), ("host-tests", "fail"), ("build", "pass")):
            self.assertRegex(text, rf"(?m)^\| {step} \| .* \| {outcome} \| \d+ \|$")
        self.assertRegex(text, r"Files with violations \(1\):\n\n- `src/x\.cpp`\n\n")
        self.assertIn("cppcheck defect count: **2**", text)
        self.assertIn("- `src/a.cpp`: Something odd [oddId]", text)
        self.assertIn("- `lib/b.cpp`: Another thing [otherId]", text)
        self.assertRegex(text, r"Executables that failed to build \(1\):\n\n- `beta_test`\n")
        self.assertRegex(text, r"Failing tests \(1\):\n\n- `Zip\.One`\n")

    def test_measure_applies_no_baseline_entry(self):
        entries = [("linux", "test", "Zip.One"), ("linux", "cppcheck-file", "src/x.cpp"),
                   ("linux", "format-file", "src/x.cpp")]
        fixture = Fixture(self, entries=entries)
        tree = fixture.side / "tree"
        init(tree)
        write(tree / "src/x.cpp", "int x;\n")
        write(tree / "test/CMakeLists.txt", "cmake_minimum_required(VERSION 3.20)\n")
        git(tree, "add", "src", "test")
        fixture.use_tree(tree)
        report = fixture.side / "report.md"
        result = fixture.check("--measure", "--tree", tree.as_posix(), "--report", report.as_posix())
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertNotIn("--suppress", fixture.calls("pio", "check ")[0])
        self.assertNotIn(" -E ", fixture.ctest_runs()[0] + " ")
        self.assertTrue([call for call in fixture.calls("clang-format") if "src/x.cpp" in call.split()])

    def test_measure_fails_format_outside_a_git_work_tree(self):
        fixture = Fixture(self)
        tree = fixture.side / "plain"
        write(tree / "src/x.cpp", "int x;\n")
        write(tree / "test/CMakeLists.txt", "cmake_minimum_required(VERSION 3.20)\n")
        fixture.use_tree(tree)
        fixture.env["GIT_CEILING_DIRECTORIES"] = fixture.side.as_posix()
        report = fixture.side / "report.md"
        result = fixture.check("--measure", "--tree", tree.as_posix(), "--report", report.as_posix())
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertRegex(report.read_text(encoding="utf-8"), r"(?m)^\| format \| .* \| fail \| \d+ \|$")
        self.assertEqual(fixture.calls("clang-format"), [])


class CheckHostTests(unittest.TestCase):
    def fixture(self, *, with_dink: bool) -> Fixture:
        fixture = Fixture(self, roots=("test/dink/",))
        if with_dink:
            write(fixture.root / "test/dink/CMakeLists.txt", "cmake_minimum_required(VERSION 3.16)\n")
            git(fixture.root, "add", "test/dink")
            git(fixture.root, "commit", "-q", "-m", "dink tests")
            # The cmake stub configures nothing, so the build directory is made here.
            (fixture.root / "build/dink/test-dink").mkdir(parents=True)
        return fixture

    def test_dink_project_runs_after_upstream(self):
        fixture = self.fixture(with_dink=True)
        result = fixture.check()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(result.stdout.splitlines(), [f"check: {step} ok" for step in STEPS])

        where = fixture.root.as_posix()
        configures = fixture.calls("cmake", "-S ")
        self.assertEqual(len(configures), 2, configures)
        self.assertTrue(configures[0].startswith(f"-S {where}/test -B {where}/build/test "), configures[0])
        interpreter = sys.executable.replace("\\", "/")
        self.assertEqual(
            configures[1],
            f"-S {where}/test/dink -B {where}/build/dink/test-dink -G Ninja -DCMAKE_BUILD_TYPE=Release"
            f" -DPython3_EXECUTABLE={interpreter}")
        self.assertTrue(fixture.calls("cmake", f"--build {where}/build/dink/test-dink"))

        directories = (fixture.stub_dir / "ctest.dirs").read_text().splitlines()
        self.assertEqual(len(directories), 3, directories)
        for directory in directories[:2]:
            self.assertTrue(Path(directory).samefile(fixture.root / "build/test"), directory)
        self.assertTrue(Path(directories[2]).samefile(fixture.root / "build/dink/test-dink"), directories[2])
        self.assertEqual(fixture.ctest_runs()[-1], "--output-on-failure -j 8")

    def test_dink_project_failure_fails_host_tests(self):
        fixture = self.fixture(with_dink=True)
        write(fixture.stub_dir / "ctest.dink.exit", "8")
        result = fixture.check()
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("check: host-tests FAILED — see build/dink/logs/host-tests.log", result.stdout.splitlines())

    def test_dink_project_build_failure_fails_host_tests(self):
        fixture = self.fixture(with_dink=True)
        write(fixture.stub_dir / "build.dink.fail", "")
        result = fixture.check()
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("check: host-tests FAILED — see build/dink/logs/host-tests.log", result.stdout.splitlines())
        directories = (fixture.stub_dir / "ctest.dirs").read_text().splitlines()
        self.assertEqual(len(directories), 2, directories)

    def test_dink_project_absent_is_skipped(self):
        fixture = self.fixture(with_dink=False)
        result = fixture.check()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual([line for line in fixture.calls("cmake") if "test/dink" in line or "test-dink" in line], [])
        self.assertEqual(len((fixture.stub_dir / "ctest.dirs").read_text().splitlines()), 2)


if __name__ == "__main__":
    unittest.main()
