import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.dink.tests import stubs

REPO = Path(__file__).resolve().parents[3]
SCRIPT = REPO / "tools/dink/firmware_budget.py"


class Budget(unittest.TestCase):
    def setUp(self):
        self.directory = Path(tempfile.mkdtemp(prefix="dink-budget-"))
        self.addCleanup(stubs.remove, self.directory)
        self.baseline = self.directory / "baseline.txt"
        self.baseline.write_text("1000\n", encoding="utf-8")

    def run_script(self, size: int) -> subprocess.CompletedProcess:
        binary = self.directory / "firmware.bin"
        binary.write_bytes(b"\0" * size)
        return subprocess.run(
            [sys.executable, str(SCRIPT), "--baseline", str(self.baseline), "--bin", str(binary), "--limit", "4096"],
            capture_output=True, text=True, encoding="utf-8", timeout=60,
        )

    def test_within_and_over(self):
        within = self.run_script(5096)
        self.assertEqual(within.returncode, 0, within.stderr)
        self.assertEqual(within.stdout.splitlines(), ["budget: +4096 bytes of 4096 ok"])

        over = self.run_script(5097)
        self.assertEqual(over.returncode, 1, over.stderr)
        self.assertEqual(over.stdout.splitlines(), ["budget: +4097 bytes exceeds 4096"])

    def test_smaller_firmware_is_within(self):
        smaller = self.run_script(990)
        self.assertEqual(smaller.returncode, 0, smaller.stderr)
        self.assertEqual(smaller.stdout.splitlines(), ["budget: -10 bytes of 4096 ok"])

    def test_missing_file_fails(self):
        result = subprocess.run(
            [sys.executable, str(SCRIPT), "--baseline", str(self.baseline), "--bin",
             str(self.directory / "absent.bin"), "--limit", "4096"],
            capture_output=True, text=True, encoding="utf-8", timeout=60,
        )
        self.assertEqual(result.returncode, 2, result.stdout + result.stderr)

    def test_baseline_that_is_no_number_fails(self):
        self.baseline.write_text("about 6 MB\n", encoding="utf-8")
        result = self.run_script(1000)
        self.assertEqual(result.returncode, 2, result.stdout + result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertTrue(result.stderr.startswith("budget: "), result.stderr)


if __name__ == "__main__":
    unittest.main()
