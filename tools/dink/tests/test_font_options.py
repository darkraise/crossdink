import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
SCRIPT = REPO / "tools/dink/simulator/font_options.py"
ENV = "metalio_eink4_plus"
INI = """[platformio]
default_envs = default

[other]
build_flags =
  -DOTHER=1

[base]
build_flags =
  ${other.build_flags}
  -DARDUINO_USB_MODE=1
  -DFREEINK_FONT_ENABLE_CFF=1
  -DFREEINK_FONT_ENABLE_AUTOHINT=1 ; the auto-hinter

[env:metalio_eink4_plus]
extends = base
board = plus
"""


class FontOptions(unittest.TestCase):
    def setUp(self):
        self.directory = Path(tempfile.mkdtemp(prefix="dink-font-options-"))
        self.addCleanup(stubs.remove, self.directory)
        self.ini = self.directory / "platformio.ini"
        self.ini.write_text(INI, encoding="utf-8", newline="\n")

    def run_script(self, *arguments: str) -> subprocess.CompletedProcess:
        return subprocess.run(
            [sys.executable, str(SCRIPT), "--ini", str(self.ini), "--env", ENV, *arguments],
            capture_output=True, text=True, encoding="utf-8", timeout=60,
        )

    def config(self, flags) -> str:
        path = self.directory / "project-config.json"
        path.write_text(json.dumps(
            [["platformio", [["default_envs", ["default"]]]], [f"env:{ENV}", [["build_flags", flags]]]]
        ), encoding="utf-8")
        return str(path)

    def test_reads_extended_flags(self):
        result = self.run_script()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.splitlines(),
                         ["FREEINK_FONT_ENABLE_AUTOHINT=1", "FREEINK_FONT_ENABLE_CFF=1"])

    def test_sections_that_name_each_other_end(self):
        circular = INI.replace("  -DOTHER=1", "  -DOTHER=1\n  ${base.build_flags}\n  -DFREEINK_FONT_ENABLE_SBIX=1")
        self.ini.write_text(circular, encoding="utf-8", newline="\n")
        result = self.run_script()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.splitlines(),
                         ["FREEINK_FONT_ENABLE_AUTOHINT=1", "FREEINK_FONT_ENABLE_CFF=1", "FREEINK_FONT_ENABLE_SBIX=1"])

    def test_own_flags_referencing_another_section(self):
        self.ini.write_text(INI.replace("extends = base\n", "extends = base\nbuild_flags =\n  ${base.build_flags}\n"
                                        "  -DFREEINK_FONT_ENABLE_CFF=0\n"), encoding="utf-8", newline="\n")
        result = self.run_script()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.splitlines(),
                         ["FREEINK_FONT_ENABLE_AUTOHINT=1", "FREEINK_FONT_ENABLE_CFF=0"])

    def test_compare_passes_when_platformio_agrees(self):
        result = self.run_script("--compare", self.config(
            ["-DFREEINK_FONT_ENABLE_AUTOHINT=1", "-DOTHER=1", "-DFREEINK_FONT_ENABLE_CFF=1"]))
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_compare_reports_mismatch(self):
        result = self.run_script("--compare", self.config(["-DFREEINK_FONT_ENABLE_AUTOHINT=1"]))
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("font-options: mismatch: FREEINK_FONT_ENABLE_CFF", result.stdout.splitlines())
        self.assertNotIn("font-options: mismatch: FREEINK_FONT_ENABLE_AUTOHINT", result.stdout.splitlines())

    def test_unknown_environment_fails(self):
        result = subprocess.run(
            [sys.executable, str(SCRIPT), "--ini", str(self.ini), "--env", "absent"],
            capture_output=True, text=True, encoding="utf-8", timeout=60,
        )
        self.assertEqual(result.returncode, 2, result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main()
