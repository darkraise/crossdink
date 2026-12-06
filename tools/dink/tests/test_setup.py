import importlib.util
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
SETUP = REPO / "tools" / "dink" / "setup"
PIO_LAUNCH = REPO / "tools" / "dink" / "pio_launch.py"

ITEMS = [
    "python", "pioarduino-core", "pioarduino-core-penv", "clang-format",
    "platform-packages", "requirements", "cmake", "ninja", "c++20", "zlib",
    "expat", "autocrlf", "line-endings", "submodule",
]
ENTRY_POINTS = {"setup", "build", "check", "hooks-audit", "archive-toolchain"}

PIOARDUINO_URL = "https://example.invalid/platformio-core/v6.2.0.zip"
REQUIREMENTS = [
    "certifi==2026.11.20",
    f"pioarduino @ {PIOARDUINO_URL}",
    "typing_extensions==4.16.0",
    "urllib3==1.26.20",
    'colorama==0.4.6 ; sys_platform == "win32"',
]
FREEZE = [
    "certifi==2026.11.20",
    f"pioarduino @ {PIOARDUINO_URL}#sha256=0123abcd",
    "typing-extensions==4.16.0",
    "urllib3==1.26.20",
]
PACKAGES = [
    "espressif32 @ 61.4.0+develop",
    "toolchain-riscv32-esp @ 15.2.0+20251204",
    "ArduinoJson @ 7.4.2",
]

LIBPCRE = "libpcre.so.3 (libc6,x86-64) => /lib/x86_64-linux-gnu/libpcre.so.3"

REAL_PYTHON = Path(sys.executable).as_posix()


def base_stubs() -> dict[str, str]:
    return {
        "python": (
            'if [ "${1:-}" = --version ]; then echo "Python 3.13.1"; exit 0; fi\n'
            f'exec "{REAL_PYTHON}" "$@"'
        ),
        "pio": (
            'case "${1:-} ${2:-}" in\n'
            '  "--version ") echo "PlatformIO Core, version 6.2.0" ;;\n'
            '  "pkg list") cat "$DINK_STUB_DIR/pkglist.txt" ;;\n'
            "esac"
        ),
        "uv": 'if [ "${1:-} ${2:-}" = "pip freeze" ]; then echo "pioarduino==6.2.0"; fi',
        "pip": 'if [ "${1:-}" = freeze ]; then cat "$DINK_STUB_DIR/freeze.txt"; fi',
        "clang-format": 'echo "clang-format version 21.1.0"',
        "cmake": (
            'if [ "${1:-}" = --version ]; then echo "cmake version 3.31.2"; exit 0; fi\n'
            'echo "-- DINK_ZLIB=1.3.1"\n'
            'echo "-- DINK_EXPAT=2.6.4"\n'
            'echo "-- DINK_SDL2=2.30.9"'
        ),
        "ninja": "echo 1.12.1",
        "g++": 'if [ "${1:-}" = -dumpfullversion ]; then echo 13.3.0; fi',
        "ldconfig": f'echo "{LIBPCRE}"',
    }


def git(directory: Path, *arguments: str) -> str:
    return subprocess.run(
        ["git", "-C", str(directory), "-c", "user.name=dink", "-c", "user.email=dink@example.invalid",
         "-c", "commit.gpgsign=false", *arguments],
        check=True, capture_output=True, text=True,
    ).stdout.strip()


def write(path: Path, lines: list[str]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("".join(line + "\n" for line in lines))


class Fixture:
    def __init__(self, test, *, platform="linux", stub_bodies=None, autocrlf="false", venv=True,
                 freeze=None, pkglist=None):
        self.platform = platform
        self.root = Path(tempfile.mkdtemp(prefix="dink-root-"))
        test.addCleanup(stubs.remove, self.root)
        core = Path(tempfile.mkdtemp(prefix="dink-core-"))
        test.addCleanup(stubs.remove, core)

        subprocess.run(["git", "init", "-q", str(self.root)], check=True, capture_output=True)
        git(self.root, "config", "core.autocrlf", autocrlf)
        write(self.root / "tools/dink/requirements.txt", REQUIREMENTS)
        write(self.root / "tools/dink/platform-packages.txt", PACKAGES)
        shutil.copyfile(PIO_LAUNCH, self.root / "tools/dink/pio_launch.py")
        if venv:
            write(self.venv_python(), [])

        self.sdk = self.root / "freeink-sdk"
        subprocess.run(["git", "init", "-q", str(self.sdk)], check=True, capture_output=True)
        git(self.sdk, "config", "core.autocrlf", "false")
        for name in ("one", "two"):
            write(self.sdk / name, [name])
            git(self.sdk, "add", name)
            git(self.sdk, "commit", "-q", "-m", name)
        pin = git(self.sdk, "rev-parse", "HEAD")
        git(self.root, "add", "tools")
        git(self.root, "update-index", "--add", "--cacheinfo", f"160000,{pin},freeink-sdk")
        git(self.root, "commit", "-q", "-m", "fixture")

        penv = core / "penv" / ("Scripts/python.exe" if platform == "windows" else "bin/python")
        write(penv, [])

        bodies = base_stubs() if stub_bodies is None else stub_bodies
        self.env, self.stub_dir = stubs.make_env(bodies, platform=platform, root=self.root.as_posix())
        test.addCleanup(stubs.remove, self.stub_dir)
        self.env["PLATFORMIO_CORE_DIR"] = core.as_posix()
        if freeze is None:
            freeze = FREEZE + (["colorama==0.4.6"] if platform == "windows" else [])
        write(self.stub_dir / "freeze.txt", freeze)
        write(self.stub_dir / "pkglist.txt", PACKAGES if pkglist is None else pkglist)

    def venv_python(self) -> Path:
        tail = "Scripts/python.exe" if self.platform == "windows" else "bin/python"
        return self.root / ".venv" / tail

    def setup(self, *arguments: str) -> subprocess.CompletedProcess:
        return subprocess.run(
            [stubs.bash(), SETUP.as_posix(), *arguments],
            env=self.env, capture_output=True, text=True, encoding="utf-8", timeout=600,
        )

    def calls(self, name: str) -> list[str]:
        return stubs.calls(self.stub_dir, name)

    def forget_calls(self) -> None:
        for record in self.stub_dir.glob("*.calls"):
            record.unlink()


def ok_lines(output: str, item: str) -> list[str]:
    return re.findall(rf"(?m)^setup: {re.escape(item)} \S+ ok$", output)


class SetupCheckTest(unittest.TestCase):
    def test_check_passes_on_the_complete_fixture(self):
        result = Fixture(self).setup("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        for item in ITEMS:
            self.assertEqual(len(ok_lines(result.stdout, item)), 1, f"{item}:\n{result.stdout}")
        self.assertNotIn("expected", result.stdout)

    def test_check_names_a_missing_tool(self):
        bodies = base_stubs()
        del bodies["cmake"]
        result = Fixture(self, stub_bodies=bodies).setup("--check")
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("setup: cmake missing — expected 3.16 or newer", result.stdout.splitlines())

    def test_check_rejects_another_pinned_version(self):
        bodies = base_stubs()
        bodies["clang-format"] = 'echo "clang-format version 19.1.0"'
        result = Fixture(self, stub_bodies=bodies).setup("--check")
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertRegex(result.stdout, r"(?m)^setup: clang-format 19\.1\.0 — expected 21")

    def test_check_rejects_a_transitive_package_mismatch(self):
        freeze = [line.replace("urllib3==1.26.20", "urllib3==1.26.19") for line in FREEZE]
        result = Fixture(self, freeze=freeze).setup("--check")
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertRegex(
            result.stdout, r"(?m)^setup: requirements urllib3==1\.26\.19 — expected urllib3==1\.26\.20"
        )

    def test_check_rejects_a_platform_package_mismatch(self):
        pkglist = [line.replace("ArduinoJson @ 7.4.2", "ArduinoJson @ 7.4.3") for line in PACKAGES]
        result = Fixture(self, pkglist=pkglist).setup("--check")
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertRegex(result.stdout, r"(?m)^setup: platform-packages .* — expected ")
        self.assertEqual(ok_lines(result.stdout, "platform-packages"), [])

    def test_check_accepts_host_tool_versions_above_the_floor(self):
        bodies = base_stubs()
        bodies["cmake"] = bodies["cmake"].replace("3.31.2", "3.99.0")
        bodies["ninja"] = "echo 1.99.0"
        result = Fixture(self, stub_bodies=bodies).setup("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        lines = result.stdout.splitlines()
        self.assertIn("setup: cmake 3.99.0 ok", lines)
        self.assertIn("setup: ninja 1.99.0 ok", lines)

    def test_check_rejects_autocrlf_true(self):
        result = Fixture(self, autocrlf="true").setup("--check")
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("setup: autocrlf true — expected false", result.stdout.splitlines())

    def test_check_rejects_a_submodule_off_its_pin(self):
        fixture = Fixture(self)
        git(fixture.sdk, "checkout", "-q", "HEAD~1")
        result = fixture.setup("--check")
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertRegex(result.stdout, r"(?m)^setup: submodule \S+ — expected ")

    def test_check_rejects_a_nested_submodule_off_its_pin(self):
        fixture = Fixture(self)
        nested = fixture.sdk / "nested"
        subprocess.run(["git", "init", "-q", str(nested)], check=True, capture_output=True)
        for name in ("one", "two"):
            write(nested / name, [name])
            git(nested, "add", name)
            git(nested, "commit", "-q", "-m", name)
        write(fixture.sdk / ".gitmodules", ['[submodule "nested"]', "\tpath = nested", "\turl = ./nested"])
        git(fixture.sdk, "add", ".gitmodules", "nested")
        git(fixture.sdk, "commit", "-q", "-m", "nested")
        git(fixture.sdk, "submodule", "init")
        pin = git(fixture.sdk, "rev-parse", "HEAD")
        git(fixture.root, "update-index", "--cacheinfo", f"160000,{pin},freeink-sdk")

        result = fixture.setup("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(f"setup: submodule {pin[:7]} ok", result.stdout.splitlines())

        git(nested, "checkout", "-q", "HEAD~1")
        result = fixture.setup("--check")
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("setup: submodule freeink-sdk/nested — expected the commit freeink-sdk pins",
                      result.stdout.splitlines())

    def test_check_rejects_a_tracked_file_checked_out_with_crlf(self):
        fixture = Fixture(self)
        with open(fixture.root / "tools/dink/platform-packages.txt", "w", encoding="utf-8", newline="") as handle:
            handle.write("".join(line + "\r\n" for line in PACKAGES))
        result = fixture.setup("--check")
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("setup: line-endings 1-crlf-files — expected no tracked file checked out with CRLF",
                      result.stdout.splitlines())
        self.assertEqual(len(ok_lines(result.stdout, "platform-packages")), 1)

    def test_check_names_each_failing_item(self):
        def stub(name: str, body: str) -> dict:
            return {"stub_bodies": {**base_stubs(), name: body}}

        def without(name: str) -> dict:
            return {"stub_bodies": {key: body for key, body in base_stubs().items() if key != name}}

        base = base_stubs()
        cases = [
            ("python_3_14", stub("python", base["python"].replace("3.13.1", "3.14.0")),
             "setup: python 3.14.0 — expected 3.13.x"),
            ("core_6_2_1", stub("pio", base["pio"].replace("6.2.0", "6.2.1")),
             "setup: pioarduino-core 6.2.1 — expected 6.2.0"),
            ("freeze_lacks_a_pin", {"freeze": [line for line in FREEZE if not line.startswith("urllib3")]},
             "setup: requirements missing — expected urllib3==1.26.20"),
            ("freeze_has_an_extra", {"freeze": FREEZE + ["extra==1.0"]},
             "setup: requirements extra==1.0 — expected not installed"),
            ("cmake_below_the_floor", stub("cmake", base["cmake"].replace("3.31.2", "3.15.9")),
             "setup: cmake 3.15.9 — expected 3.16 or newer"),
            ("no_ninja", without("ninja"), "setup: ninja missing — expected any version"),
            ("no_c++20", stub("g++", 'case " $* " in *" -std=c++20 "*) exit 1 ;; esac'),
             "setup: c++20 missing — expected g++ accepting -std=c++20"),
            ("no_zlib", stub("cmake", base["cmake"].replace('echo "-- DINK_ZLIB=1.3.1"\n', "")),
             "setup: zlib missing — expected found by CMake find_package(ZLIB)"),
            ("no_expat", stub("cmake", base["cmake"].replace('echo "-- DINK_EXPAT=2.6.4"', ":")),
             "setup: expat missing — expected found by CMake find_package(EXPAT)"),
            ("no_libpcre", stub("ldconfig", "echo libc.so.6"),
             "setup: libpcre missing — expected libpcre.so.3, which cppcheck loads"),
        ]
        for name, options, line in cases:
            with self.subTest(name):
                result = Fixture(self, **options).setup("--check")
                self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
                failing = [text for text in result.stdout.splitlines() if "expected" in text]
                self.assertEqual(failing, [line])

    def test_libpcre_is_a_linux_item_only(self):
        bodies = {key: body for key, body in base_stubs().items() if key != "ldconfig"}
        result = Fixture(self, platform="windows", stub_bodies=bodies).setup("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(ok_lines(result.stdout, "libpcre"), [])
        result = Fixture(self).setup("--check")
        self.assertEqual(ok_lines(result.stdout, "libpcre"), ["setup: libpcre libpcre.so.3 ok"])

    def test_sdl2_is_verified_on_windows(self):
        result = Fixture(self, platform="windows").setup("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("setup: sdl2 2.30.9 ok", result.stdout.splitlines())

        def cmake(sdl2_line: str) -> dict[str, str]:
            bodies = base_stubs()
            bodies["cmake"] = bodies["cmake"].replace('echo "-- DINK_SDL2=2.30.9"', sdl2_line)
            return bodies

        cases = [
            ("missing", ":", "setup: sdl2 missing — expected found by CMake find_package(SDL2)"),
            ("another_major", 'echo "-- DINK_SDL2=3.2.0"', "setup: sdl2 3.2.0 — expected major version 2"),
        ]
        for name, sdl2_line, line in cases:
            with self.subTest(name):
                result = Fixture(self, platform="windows", stub_bodies=cmake(sdl2_line)).setup("--check")
                self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
                failing = [text for text in result.stdout.splitlines() if "expected" in text]
                self.assertEqual(failing, [line])

        for name, bodies in (("linux_without", cmake(":")), ("linux_with", base_stubs())):
            with self.subTest(name):
                result = Fixture(self, stub_bodies=bodies).setup("--check")
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                self.assertNotIn("sdl2", result.stdout)

    def test_check_mutates_nothing(self):
        bodies = base_stubs()
        for installer in ("winget", "pacman", "apt-get"):
            bodies[installer] = ""
        fixture = Fixture(self, stub_bodies=bodies)
        result = fixture.setup("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        for installer in ("winget", "pacman", "apt-get"):
            self.assertEqual(fixture.calls(installer), [])
        self.assertTrue(fixture.calls("pip"))
        for call in fixture.calls("pip"):
            self.assertNotIn(call.split()[0], {"install", "download", "wheel"})
        for call in fixture.calls("uv"):
            self.assertNotEqual(call.split()[:2], ["pip", "install"])

    def test_windows_pio_calls_go_through_the_launcher(self):
        bodies = base_stubs()
        bodies["pio"] = 'echo "$PYTHONUTF8 $PYTHONIOENCODING" >> "$DINK_STUB_DIR/pio.env"\n' + bodies["pio"]
        fixture = Fixture(self, platform="windows", stub_bodies=bodies)
        result = fixture.setup("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        launched = [call for call in fixture.calls("python") if "tools/dink/pio_launch.py" in call]
        self.assertTrue(fixture.calls("pio"))
        self.assertEqual(len(launched), len(fixture.calls("pio")))
        seen = (fixture.stub_dir / "pio.env").read_text(encoding="utf-8").splitlines()
        self.assertEqual(seen, ["1 utf-8"] * len(fixture.calls("pio")))


def stateful_stubs() -> dict[str, str]:
    need_host = '[ -e "$DINK_STUB_DIR/host.done" ] || exit 127\n'
    need_pip = '[ -e "$DINK_STUB_DIR/pip.done" ] || exit 127\n'
    base = base_stubs()
    return {
        "python": (
            'if [ "${1:-}" = --version ]; then echo "Python 3.13.1"; exit 0; fi\n'
            'if [ "${1:-} ${2:-}" = "-m venv" ]; then\n'
            '  if [ "$DINK_PLATFORM" = windows ]; then tail=Scripts/python.exe; else tail=bin/python; fi\n'
            '  mkdir -p "$(dirname "$3/$tail")" && : > "$3/$tail"\n'
            "  exit 0\n"
            "fi\n"
            f'exec "{REAL_PYTHON}" "$@"'
        ),
        "winget": ': > "$DINK_STUB_DIR/host.done"',
        "pacman": ': > "$DINK_STUB_DIR/host.done"',
        "apt-get": 'if [ "${1:-}" = install ]; then : > "$DINK_STUB_DIR/host.done"; fi',
        "ldconfig": need_host + base["ldconfig"],
        "cmake": need_host + base["cmake"],
        "ninja": need_host + base["ninja"],
        "g++": need_host + base["g++"],
        "pip": (
            'if [ "${1:-}" = install ]; then : > "$DINK_STUB_DIR/pip.done"; exit 0; fi\n'
            + need_pip + base["pip"]
        ),
        "clang-format": need_pip + base["clang-format"],
        "pio": (
            need_pip
            + 'case "${1:-} ${2:-}" in\n'
            '  "--version ") echo "PlatformIO Core, version 6.2.0" ;;\n'
            '  "pkg install") : > "$DINK_STUB_DIR/pkg.done" ;;\n'
            '  "pkg list") if [ -e "$DINK_STUB_DIR/pkg.done" ]; then cat "$DINK_STUB_DIR/pkglist.txt"; fi ;;\n'
            "esac"
        ),
        "uv": (
            'case "${1:-} ${2:-}" in\n'
            '  "pip install") : > "$DINK_STUB_DIR/uv.done" ;;\n'
            '  "pip freeze")\n'
            '    if [ -e "$DINK_STUB_DIR/uv.done" ]; then echo "pioarduino==6.2.0"; else echo "pioarduino==6.2.0.post1"; fi ;;\n'
            "esac"
        ),
    }


class SetupInstallTest(unittest.TestCase):
    def test_second_setup_run_installs_nothing(self):
        for platform, installer in (("windows", "pacman"), ("linux", "apt-get")):
            with self.subTest(platform=platform):
                fixture = Fixture(self, platform=platform, stub_bodies=stateful_stubs(), venv=False)

                first = fixture.setup()
                self.assertEqual(first.returncode, 0, first.stdout + first.stderr)
                self.assertTrue(fixture.calls(installer))
                self.assertTrue(fixture.venv_python().exists())
                self.assertTrue([c for c in fixture.calls("pip") if c.split()[0] == "install"])
                self.assertTrue([c for c in fixture.calls("uv") if c.split()[:2] == ["pip", "install"]])
                self.assertTrue([c for c in fixture.calls("pio") if c.split()[:2] == ["pkg", "install"]])

                fixture.forget_calls()
                second = fixture.setup()
                self.assertEqual(second.returncode, 0, second.stdout + second.stderr)
                for name in ("winget", "pacman", "apt-get"):
                    self.assertEqual(fixture.calls(name), [])
                self.assertEqual([c for c in fixture.calls("pip") if c.split()[0] == "install"], [])
                self.assertEqual([c for c in fixture.calls("uv") if c.split()[:2] == ["pip", "install"]], [])
                for item in ITEMS:
                    self.assertEqual(len(ok_lines(second.stdout, item)), 1, f"{item}:\n{second.stdout}")

    def test_sdl2_package_is_installed(self):
        fixture = Fixture(self, platform="windows", stub_bodies=stateful_stubs(), venv=False)
        result = fixture.setup()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        installs = [call.split() for call in fixture.calls("pacman")]
        self.assertTrue(installs)
        for call in installs:
            self.assertIn("mingw-w64-ucrt-x86_64-SDL2", call)

        # Host tools that are complete but for SDL2 are still a reason to install.
        bodies = stateful_stubs()
        bodies["cmake"] = (
            'if [ "${1:-}" = --version ]; then echo "cmake version 3.31.2"; exit 0; fi\n'
            'echo "-- DINK_ZLIB=1.3.1"\n'
            'echo "-- DINK_EXPAT=2.6.4"\n'
            'if [ -e "$DINK_STUB_DIR/host.done" ]; then echo "-- DINK_SDL2=2.30.9"; fi'
        )
        for name in ("ninja", "g++"):
            bodies[name] = base_stubs()[name]
        fixture = Fixture(self, platform="windows", stub_bodies=bodies, venv=False)
        result = fixture.setup()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertTrue(fixture.calls("pacman"))
        self.assertIn("setup: sdl2 2.30.9 ok", result.stdout.splitlines())

    def test_nothing_is_installed_when_the_venv_cannot_be_created(self):
        bodies = stateful_stubs()
        bodies["python"] = bodies["python"].replace("3.13.1", "3.12.4")
        fixture = Fixture(self, stub_bodies=bodies, venv=False)
        result = fixture.setup()
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("setup: install step venv failed", result.stderr.splitlines())
        self.assertFalse(fixture.venv_python().exists())
        self.assertEqual([call for call in fixture.calls("pip") if call.split()[0] == "install"], [])
        self.assertEqual([call for call in fixture.calls("uv") if call.split()[:2] == ["pip", "install"]], [])
        self.assertEqual([call for call in fixture.calls("pio") if call.split()[:2] == ["pkg", "install"]], [])

    def test_a_failed_libpcre_fallback_fails_the_install_step(self):
        bodies = stateful_stubs()
        bodies["apt-get"] = (
            'case " $* " in *" libpcre3 "*) exit 100 ;; esac\n' + bodies["apt-get"]
        )
        bodies["ldconfig"] = "echo libc.so.6"
        bodies["wget"] = "exit 4"
        fixture = Fixture(self, stub_bodies=bodies, venv=False)
        result = fixture.setup()
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertTrue(fixture.calls("wget"))
        self.assertIn("setup: install step host_tools_linux failed", result.stderr.splitlines())
        self.assertIn("setup: libpcre missing — expected libpcre.so.3, which cppcheck loads",
                      result.stdout.splitlines())

    def test_the_submodule_is_at_its_pin_before_the_packages_install(self):
        bodies = stateful_stubs()
        bodies["pio"] = (
            'if [ "${1:-} ${2:-}" = "pkg install" ]; then\n'
            '  git -C "$DINK_ROOT/freeink-sdk" rev-parse HEAD > "$DINK_STUB_DIR/sdk-at-pkg-install"\n'
            "fi\n" + bodies["pio"]
        )
        fixture = Fixture(self, stub_bodies=bodies, venv=False)
        pin = git(fixture.root, "rev-parse", ":freeink-sdk")
        write(fixture.root / ".gitmodules", ['[submodule "freeink-sdk"]', "\tpath = freeink-sdk",
                                             "\turl = ./freeink-sdk"])
        git(fixture.sdk, "checkout", "-q", "HEAD~1")

        result = fixture.setup()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        seen = (fixture.stub_dir / "sdk-at-pkg-install").read_text(encoding="utf-8").strip()
        self.assertEqual(seen, pin)


class StubsTest(unittest.TestCase):
    def test_stub_path_hides_real_tools(self):
        env, directory = stubs.make_env({})
        self.addCleanup(stubs.remove, directory)
        hidden = subprocess.run(
            [stubs.bash(), "-c", "command -v pip pio clang-format cmake ninja"],
            env=env, capture_output=True, text=True,
        )
        self.assertEqual(hidden.stdout, "")
        self.assertNotEqual(hidden.returncode, 0)
        launched = subprocess.run(
            [stubs.bash(), "-c", 'python -c "print(1)"'], env=env, capture_output=True, text=True,
        )
        self.assertEqual(launched.stdout.strip(), "1")


class EntryPointTest(unittest.TestCase):
    def test_entry_points_are_executable_in_the_index(self):
        tracked = {}
        for line in git(REPO, "ls-files", "-s", "tools/dink").splitlines():
            mode, _sha, _stage, path = line.split(None, 3)
            if Path(path).parent.as_posix() == "tools/dink" and Path(path).name in ENTRY_POINTS:
                tracked[Path(path).name] = (mode, path)
        self.assertIn("setup", tracked)
        for name, (mode, path) in tracked.items():
            self.assertEqual(mode, "100755", name)
            with open(REPO / path, encoding="utf-8") as handle:
                self.assertTrue(handle.readline().startswith("#!/usr/bin/env "), name)


class PioLaunchTest(unittest.TestCase):
    def test_pio_launch_builds_the_child_environment(self):
        spec = importlib.util.spec_from_file_location("pio_launch", PIO_LAUNCH)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        result = module.child_env({
            "MSYSTEM": "MINGW64",
            "MSYS2_PATH_TYPE": "inherit",
            "MINGW_PREFIX": "/mingw64",
            "Msys_Probe": "1",
            "PATH": "/p",
            "HOME": "/h",
        })
        for name in ("MSYSTEM", "MSYS2_PATH_TYPE", "MINGW_PREFIX", "Msys_Probe"):
            self.assertNotIn(name, result)
        self.assertEqual(result["PATH"], "/p")
        self.assertEqual(result["HOME"], "/h")
        self.assertEqual(result["PYTHONUTF8"], "1")
        self.assertEqual(result["PYTHONIOENCODING"], "utf-8")


if __name__ == "__main__":
    unittest.main()
