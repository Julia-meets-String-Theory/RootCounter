"""Check the command-line contract and the result file used by algebra systems."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


EXECUTABLE = Path(__file__).resolve().parents[1] / "RootCounter"
CURVE = "1 0 0 0 0 2 1 0 1 0 0"


class CommandLineTests(unittest.TestCase):
    def test_reports_beside_executable(self):
        with tempfile.TemporaryDirectory(suffix=".with.dots") as directory:
            executable = Path(directory) / "RootCounter"
            executable.symlink_to(EXECUTABLE)
            subprocess.run([executable, CURVE], check=True, capture_output=True)
            data = (executable.parent / "result.txt").read_text()
            self.assertTrue(data.endswith(";"))
            self.assertEqual(json.loads(data[:-1]), [[[0], [1]], [[0], [0]]])
            self.assertEqual((executable.parent / "unsorted_setups.txt").read_text(), "")

    def test_report_error(self):
        with tempfile.TemporaryDirectory() as directory:
            executable = Path(directory) / "RootCounter"
            executable.symlink_to(EXECUTABLE)
            (executable.parent / "result.txt").mkdir()
            result = subprocess.run([executable, CURVE], capture_output=True)
            self.assertGreater(result.returncode, 0)
            self.assertTrue(result.stderr)

    def test_input_errors(self):
        for arguments in ([], [""], ["1 0"], [CURVE + " extra"],
                          ["1 0 0 1 0 1 0 2 1 0 1 0 0"],
                          ["1 0 0 0 0 0 1 0 1 0 0"]):
            with self.subTest(arguments=arguments):
                result = subprocess.run([EXECUTABLE, *arguments], capture_output=True)
                self.assertGreater(result.returncode, 0)
                self.assertTrue(result.stderr)


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        EXECUTABLE = Path(sys.argv.pop(1)).resolve()
    unittest.main()
