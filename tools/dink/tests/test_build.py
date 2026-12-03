import hashlib
import json
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
PIO_ENV = "metalio_eink4_plus"
BOARD = "esp32-s31-coreboard-1"
UPSTREAM = "1" * 40
SDK_IN_RECORD = "2" * 40
PLATFORM_URL = (
    "https://github.com/pioarduino/platform-espressif32/releases/download/61.04.00-RC1/platform-espressif32.zip"
)
OVERRIDE_MESSAGE = "build: platformio.local.ini is present; remove it or move the override under tools/dink/"
IMAGES = ["bootloader.bin", "partitions.bin", "boot_app0.bin", "firmware.bin"]

# An ESP image header: magic, segment count, flash mode (2 is dio), size and frequency.
BOOTLOADER = b"\xe9\x03\x02\x4f" + b"BOOT" * 63
FIRMWARE = b"APPLICATION" * 40
BOOT_APP0 = b"\x01" * 32

PIO_STUB = """
build_dir="$DINK_ROOT/.pio/build/metalio_eink4_plus"
case "${1:-}" in
  run)
    [ -e "$DINK_STUB_DIR/run.fail" ] && exit 1
    printf '%s' "${SCONSFLAGS:-}" > "$DINK_STUB_DIR/run.sconsflags"
    mkdir -p "$build_dir"
    for image in "$DINK_STUB_DIR"/prep/*; do
      grep -q -x -F "$(basename "$image")" "$DINK_STUB_DIR/run.skip" 2>/dev/null || cp "$image" "$build_dir/"
    done
    ;;
  project)
    case "${2:-}" in
      metadata)
        # PlatformIO removes the build folder when the project's source file
        # list has changed, as it has after a first build generated sources.
        [ -e "$DINK_STUB_DIR/sources.changed" ] && rm -rf "$DINK_ROOT/.pio/build"
        cat "$DINK_STUB_DIR/metadata.json"
        ;;
      config) cat "$DINK_STUB_DIR/config.json" ;;
    esac
    ;;
esac
"""
SETUP_OK = 'echo "setup: python 3.13.1 ok"\necho "setup: cmake 3.31.2 ok"'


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


def entry(kind: int, subtype: int, offset: int, size: int, label: str) -> bytes:
    return (b"\xaa\x50" + bytes([kind, subtype]) + struct.pack("<II", offset, size)
            + label.encode().ljust(16, b"\0") + b"\0" * 4)


def table(*entries: bytes) -> bytes:
    return b"".join(entries).ljust(0xC00, b"\xff")


NVS = entry(0x01, 0x02, 0x9000, 0x5000, "nvs")
OTADATA = entry(0x01, 0x00, 0xE000, 0x2000, "otadata")
APP0 = entry(0x00, 0x10, 0x10000, 0x640000, "app0")
APP1 = entry(0x00, 0x11, 0x650000, 0x640000, "app1")
PARTITIONS = table(NVS, OTADATA, APP0, APP1)
FACTORY = b"\xff" * 0x10000 + FIRMWARE


class Fixture:
    def __init__(self, test, setup_stub: str = SETUP_OK):
        self.root = Path(tempfile.mkdtemp(prefix="dink-build-"))
        test.addCleanup(stubs.remove, self.root)
        subprocess.run(["git", "init", "-q", str(self.root)], check=True, capture_output=True)
        git(self.root, "config", "core.autocrlf", "false")
        write(self.root / "docs/upstream-hooks.md",
              f"# Upstream hooks\n\n## Base\n\nupstream: {UPSTREAM}\nsdk: {SDK_IN_RECORD}\n"
              f"pre-merge-main: {'3' * 40}\n\n## Additive roots\n")
        (self.root / "tools/dink").mkdir(parents=True)
        for name in ("build", "flashset.py", "env.sh", "pio_launch.py"):
            shutil.copyfile(REPO / "tools/dink" / name, self.root / "tools/dink" / name)
        git(self.root, "add", "docs", "tools")
        git(self.root, "commit", "-q", "-m", "fixture")
        self.head = git(self.root, "rev-parse", "HEAD")

        sdk = self.root / "freeink-sdk"
        subprocess.run(["git", "init", "-q", str(sdk)], check=True, capture_output=True)
        write(sdk / "sdk.txt", "sdk\n")
        git(sdk, "add", "sdk.txt")
        git(sdk, "commit", "-q", "-m", "sdk")
        self.sdk_head = git(sdk, "rev-parse", "HEAD")

        self.env, self.stub_dir = stubs.make_env(
            {"pio": PIO_STUB}, root=self.root.as_posix(), tools={"setup": setup_stub}
        )
        test.addCleanup(stubs.remove, self.stub_dir)
        self.build_dir = self.root / ".pio/build" / PIO_ENV
        self.out = self.root / "build/dink/firmware"
        self.prep = self.stub_dir / "prep"
        self.core = self.stub_dir / "core"
        self.env["PLATFORMIO_CORE_DIR"] = self.core.as_posix()

        write(self.prep / "bootloader.bin", BOOTLOADER)
        write(self.prep / "firmware.bin", FIRMWARE)
        write(self.prep / "partitions.bin", PARTITIONS)
        write(self.prep / "firmware.factory.bin", FACTORY)
        self.package = self.stub_dir / "packages/framework-x"
        write(self.package / "package.json", json.dumps({"name": "framework-x", "version": "4.0.0-rc1"}))
        write(self.package / "tools/partitions/boot_app0.bin", BOOT_APP0)
        self.board_file = self.core / "platforms/espressif32/boards" / f"{BOARD}.json"
        self.write_board({"build": {"f_flash": "80000000L", "flash_mode": "dio"}, "upload": {"flash_size": "4MB"}})

        self.metadata = {
            "prog_path": (self.build_dir / "firmware.elf").as_posix(),
            "extra": {"flash_images": [
                {"offset": "0x2000", "path": (self.build_dir / "bootloader.bin").as_posix()},
                {"offset": "0x8000", "path": (self.build_dir / "partitions.bin").as_posix()},
                {"offset": "0xe000", "path": (self.package / "tools/partitions/boot_app0.bin").as_posix()},
            ]},
        }
        self.options = {
            "platform": PLATFORM_URL,
            "board": BOARD,
            "board_build.flash_mode": "qio",
            "board_upload.flash_size": "16MB",
        }
        self.write_queries()

    def write_board(self, board: dict) -> None:
        write(self.board_file, json.dumps(board))

    def write_queries(self) -> None:
        write(self.stub_dir / "metadata.json", json.dumps({PIO_ENV: self.metadata}))
        config = [["platformio", [["default_envs", ["default"]]]],
                  [f"env:{PIO_ENV}", [[key, value] for key, value in self.options.items()]]]
        write(self.stub_dir / "config.json", json.dumps(config))

    def plant_old_set(self) -> None:
        for name in IMAGES:
            write(self.out / name, b"old " + name.encode())
        write(self.out / "manifest.json", "{}")

    def build(self) -> subprocess.CompletedProcess:
        return subprocess.run(
            [stubs.bash(), (self.root / "tools/dink/build").as_posix()],
            env=self.env, capture_output=True, text=True, encoding="utf-8", timeout=300,
        )

    def manifest(self) -> Path:
        return self.out / "manifest.json"


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


# Every target that starts with upload or erase: uploadfs and erase_upload write too.
_PIO = r"(^|[^A-Za-z0-9])(pio|platformio)\b.*(-t|--target)[ =]+(upload|erase)"
_ESPTOOL_WORDS = ["write_" "flash", "write-" "flash", "erase_" "flash", "erase-" "flash", "erase_" "region",
                  "erase-" "region"]
_ESPTOOL = r"esptool(\.py)?\b.*\b(" + "|".join(_ESPTOOL_WORDS) + r")\b"


def device_write_lines(text: str) -> list[str]:
    lines = text.replace("\\\n", " ").splitlines()
    return [line for line in lines if re.search(_PIO, line) or re.search(_ESPTOOL, line)]


class BuildTest(unittest.TestCase):
    def assertFailsWithoutManifest(self, fixture, result):
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertFalse(fixture.manifest().exists())

    def test_success_writes_the_exact_manifest(self):
        fixture = Fixture(self)
        result = fixture.build()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(sorted(p.name for p in fixture.out.iterdir()), sorted(IMAGES + ["manifest.json"]))
        contents = {"bootloader.bin": BOOTLOADER, "partitions.bin": PARTITIONS, "boot_app0.bin": BOOT_APP0,
                    "firmware.bin": FIRMWARE}
        for name, data in contents.items():
            self.assertEqual((fixture.out / name).read_bytes(), data)
        offsets = {"bootloader.bin": "0x2000", "partitions.bin": "0x8000", "boot_app0.bin": "0xe000",
                   "firmware.bin": "0x10000"}
        expected = {
            "images": [
                {"name": name, "offset": offsets[name], "sha256": sha256(contents[name]),
                 "prebuilt": name == "boot_app0.bin",
                 "package_version": "4.0.0-rc1" if name == "boot_app0.bin" else None}
                for name in IMAGES
            ],
            # The configuration says qio and the board file dio; the bootloader's header decides.
            "flash": {"mode": "dio", "freq": "80m", "size": "16MB"},
            "commits": {"crossdink": fixture.head, "upstream": UPSTREAM, "sdk": fixture.sdk_head},
            "platform": "61.04.00-RC1",
            "tools": {"python": "3.13.1", "cmake": "3.31.2"},
        }
        self.assertEqual(json.loads(fixture.manifest().read_text(encoding="utf-8")), expected)
        self.assertIn("--cache-disable", (fixture.stub_dir / "run.sconsflags").read_text().split())
        self.assertFalse((fixture.root / "build/dink/build.lock").exists())

        with self.subTest("the mode follows the header"):
            fixture = Fixture(self)
            write(fixture.prep / "bootloader.bin", b"\xe9\x03\x03\x4f" + BOOTLOADER[4:])
            result = fixture.build()
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            manifest = json.loads(fixture.manifest().read_text(encoding="utf-8"))
            self.assertEqual(manifest["flash"], {"mode": "dout", "freq": "80m", "size": "16MB"})

    def test_a_redirected_build_folder_is_refused(self):
        fixture = Fixture(self)
        fixture.plant_old_set()
        fixture.env["PLATFORMIO_BUILD_DIR"] = (fixture.root / "elsewhere").as_posix()
        result = fixture.build()
        self.assertFailsWithoutManifest(fixture, result)
        self.assertIn("build: PLATFORMIO_BUILD_DIR is set; unset it, the build folder must be .pio/build",
                      result.stdout.splitlines())
        self.assertEqual(stubs.calls(fixture.stub_dir, "pio"), [])

    def test_a_second_build_in_the_worktree_is_refused(self):
        fixture = Fixture(self)
        lock = fixture.root / "build/dink/build.lock"
        lock.mkdir(parents=True)
        result = fixture.build()
        self.assertFailsWithoutManifest(fixture, result)
        self.assertIn("build: another build holds build/dink/build.lock; when none is running, remove that folder",
                      result.stdout.splitlines())
        self.assertEqual(stubs.calls(fixture.stub_dir, "pio"), [])
        self.assertTrue(lock.is_dir())

    def test_the_build_is_the_last_pio_call(self):
        fixture = Fixture(self)
        write(fixture.stub_dir / "sources.changed", "")
        result = fixture.build()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(stubs.calls(fixture.stub_dir, "pio"), [
            f"project metadata -e {PIO_ENV} --json-output",
            "project config --json-output",
            f"run -e {PIO_ENV}",
        ])

    def test_local_override_is_refused_and_leaves_no_manifest(self):
        fixture = Fixture(self)
        fixture.plant_old_set()
        write(fixture.root / "platformio.local.ini", "[env]\n")
        result = fixture.build()
        self.assertFailsWithoutManifest(fixture, result)
        self.assertIn(OVERRIDE_MESSAGE, result.stdout.splitlines())
        self.assertEqual(stubs.calls(fixture.stub_dir, "pio"), [])

    def test_failed_setup_check_leaves_no_manifest(self):
        fixture = Fixture(self, setup_stub='echo "setup: cmake missing — expected 3.16 or newer"\nexit 1')
        fixture.plant_old_set()
        result = fixture.build()
        self.assertFailsWithoutManifest(fixture, result)
        self.assertIn("run tools/dink/setup", result.stdout.splitlines())
        self.assertEqual(stubs.calls(fixture.stub_dir, "pio"), [])

    def test_failed_build_leaves_no_stale_set(self):
        fixture = Fixture(self)
        fixture.plant_old_set()
        write(fixture.stub_dir / "run.fail", "")
        result = fixture.build()
        self.assertFailsWithoutManifest(fixture, result)
        self.assertTrue(stubs.calls(fixture.stub_dir, "pio"))
        for name in IMAGES:
            self.assertFalse((fixture.out / name).exists(), name)

    def test_generated_images_must_be_regenerated(self):
        generated = ["bootloader.bin", "partitions.bin", "firmware.bin", "firmware.factory.bin"]
        for name in generated:
            with self.subTest(name):
                fixture = Fixture(self)
                self.assertEqual(sorted(path.name for path in fixture.prep.iterdir()), sorted(generated))
                for path in fixture.prep.iterdir():
                    write(fixture.build_dir / path.name, path.read_bytes())
                write(fixture.stub_dir / "run.skip", name + "\n")
                result = fixture.build()
                self.assertFailsWithoutManifest(fixture, result)
                self.assertTrue(stubs.calls(fixture.stub_dir, "pio"))
                self.assertIn("flashset: ", result.stdout + result.stderr)

    def test_missing_application_source_fails(self):
        with self.subTest("no prog_path"):
            fixture = Fixture(self)
            del fixture.metadata["prog_path"]
            fixture.write_queries()
            self.assertFailsWithoutManifest(fixture, fixture.build())
        with self.subTest("no partitions.bin entry"):
            fixture = Fixture(self)
            del fixture.metadata["extra"]["flash_images"][1]
            fixture.write_queries()
            self.assertFailsWithoutManifest(fixture, fixture.build())
        with self.subTest("no ota_0 entry"):
            fixture = Fixture(self)
            write(fixture.prep / "partitions.bin", table(NVS, OTADATA, APP1))
            self.assertFailsWithoutManifest(fixture, fixture.build())

    def test_unexpected_partition_layout_fails(self):
        factory = entry(0x00, 0x00, 0xC90000, 0x100000, "factory")
        for name, layout in (("factory", table(NVS, OTADATA, APP0, APP1, factory)),
                             ("two ota_0", table(NVS, OTADATA, APP0, APP0, APP1))):
            with self.subTest(name):
                fixture = Fixture(self)
                write(fixture.prep / "partitions.bin", layout)
                result = fixture.build()
                self.assertFailsWithoutManifest(fixture, result)
                self.assertIn("unexpected partition layout", result.stdout + result.stderr)

    def test_application_must_fit_its_partition(self):
        fixture = Fixture(self)
        small = entry(0x00, 0x10, 0x10000, len(FIRMWARE) - 1, "app0")
        write(fixture.prep / "partitions.bin", table(NVS, OTADATA, small, APP1))
        self.assertFailsWithoutManifest(fixture, fixture.build())

    def test_application_must_match_the_factory_image(self):
        with self.subTest("one byte differs"):
            fixture = Fixture(self)
            changed = bytearray(FACTORY)
            changed[0x10000 + 5] ^= 0xFF
            write(fixture.prep / "firmware.factory.bin", bytes(changed))
            self.assertFailsWithoutManifest(fixture, fixture.build())
        with self.subTest("no factory image"):
            fixture = Fixture(self)
            (fixture.prep / "firmware.factory.bin").unlink()
            self.assertFailsWithoutManifest(fixture, fixture.build())

    def test_missing_flash_setting_fails(self):
        def no_platform(fixture):
            del fixture.options["platform"]

        def no_release_tag(fixture):
            fixture.options["platform"] = "espressif32"

        def no_frequency(fixture):
            fixture.write_board({"build": {"flash_mode": "dio"}, "upload": {"flash_size": "4MB"}})

        def two_platform_folders(fixture):
            other = fixture.core / "platforms/espressif32@other/boards" / f"{BOARD}.json"
            write(other, fixture.board_file.read_text(encoding="utf-8"))

        def bad_image_magic(fixture):
            write(fixture.prep / "bootloader.bin", b"\x00" + BOOTLOADER[1:])

        def bad_mode_byte(fixture):
            write(fixture.prep / "bootloader.bin", BOOTLOADER[:2] + b"\x07" + BOOTLOADER[3:])

        for change in (no_platform, no_release_tag, no_frequency, two_platform_folders, bad_image_magic,
                       bad_mode_byte):
            with self.subTest(change.__name__):
                fixture = Fixture(self)
                change(fixture)
                fixture.write_queries()
                result = fixture.build()
                self.assertFailsWithoutManifest(fixture, result)
                self.assertIn("flashset: ", result.stdout + result.stderr)

    def test_device_write_guard(self):
        forbidden = [
            "pio run -e x -t " + "upload",
            "platformio run --target " + "upload",
            "dink_pio run -e x -t " + "erase",
            "python -m esptool --chip auto write_" + "flash 0x0 a.bin",
            "esptool.py erase_" + "region 0x0 0x1000",
            "esptool.py erase-" + "region 0x0 0x1000",
            "pio run -e x -t " + "uploadfs",
            "pio run -e x -t " + "erase_upload",
        ]
        for line in forbidden:
            self.assertEqual(device_write_lines("echo first\n" + line + "\n"), [line])
        continued = "pio run -e x \\\n  --target " + "upload\n"
        self.assertEqual(len(device_write_lines("echo first\n" + continued)), 1)
        self.assertEqual(device_write_lines('# never upload from here\necho "no upload step"\n'), [])
        tracked = git(REPO, "ls-files", "tools/dink").splitlines()
        self.assertIn("tools/dink/build", tracked)
        for path in tracked:
            text = (REPO / path).read_text(encoding="utf-8")
            self.assertEqual(device_write_lines(text), [], path)


if __name__ == "__main__":
    unittest.main()
