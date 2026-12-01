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
    def test_polytope_110_submatrix(self):
        # Rows h0=4,5 and columns 0,1 unresolved nodes in the exact and
        # lower-bound matrices of tst/poly110.cpp at ac174aea.
        curve = ("6 16 48 32 32 16 16 0 1 0 0 0 0 "
                 "10 2 1 3 0 3 1 4 2 4 0 5 0 5 4 2 3 2 3 1 5 6 20")
        expected = [[[27732238, 14776766], [168000, 0]],
                    [[5762, 51234], [0, 0]]]
        for threads in (1, 4):
            with self.subTest(threads=threads), tempfile.TemporaryDirectory() as directory:
                executable = Path(directory) / "RootCounter"
                executable.symlink_to(EXECUTABLE)
                subprocess.run([executable, f"{curve} {threads} 4 5 0 1"],
                               check=True, capture_output=True)
                data = (executable.parent / "result.txt").read_text()
                self.assertTrue(data.endswith(";"))
                self.assertEqual(json.loads(data[:-1]), expected)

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

    def test_invalid_curve_parameters(self):
        cases = [
            ("0", "at least one vertex"),
            ("1 0 0 -1", "nonnegative edge count"),
            ("1 0 2 0 0 2 1 0 1 0 0", "Component genera"),
            ("1 0 0 0 0 2 1 2 1 0 0", "Invalid h0 range"),
            ("1 0 0 0 0 2 1 0 1 0 1", "Invalid node range"),
            ("1 0 0 0 0 2 0 0 1 0 0", "Thread count"),
            ("1 0 0 0 0 2 101 0 1 0 0", "Thread count"),
            ("1 1 0 0 0 2 1 0 1 0 0", "Total degree"),
        ]
        for curve, diagnostic in cases:
            with self.subTest(curve=curve):
                result = subprocess.run([EXECUTABLE, curve], capture_output=True, text=True)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(diagnostic, result.stderr)


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        EXECUTABLE = Path(sys.argv.pop(1)).resolve()
    unittest.main()
