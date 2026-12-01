"""Replay the small-curve audit against a compiled RootCounter executable."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile


DATA = Path(__file__).resolve().parent


def read_counts(stdout, bounds):
    # All three revisions print the integer table before the first Total line.
    # Older result.txt files lack separators between successive rows.
    table, total, _ = stdout.partition("Total:")
    if not total:
        raise ValueError("Missing integer table")
    h_min, h_max, k_min, k_max = bounds
    rows = [line.split() for line in table.splitlines() if re.match(r"^\d+:\t", line)]
    if [row[0] for row in rows] != [f"{k}:" for k in range(k_min, k_max + 1)]:
        raise ValueError("Unexpected node range in integer table")
    cells = []
    for k, row in enumerate(rows, k_min):
        values = list(map(int, row[1:]))
        if len(values) != 2 * (h_max - h_min + 1):
            raise ValueError("Unexpected section range in integer table")
        for h in range(h_min, h_max + 1):
            offset = 2 * (h - h_min)
            exact, lower = values[offset:offset + 2]
            if exact or lower:
                cells.append([h, k, exact, lower])
    return cells


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--with-differences", choices=["historical", "corrected"],
                        help="also replay the separately documented pre-speed-up corrections")
    args = parser.parse_args()
    files = [("agree.jsonl", "counts")]
    if args.with_differences:
        files.append(("differences.jsonl", args.with_differences))

    tested = 0
    with tempfile.TemporaryDirectory() as work:
        (Path(work) / "RootCounter").symlink_to(args.executable.resolve(strict=True))
        for filename, key in files:
            with (DATA / filename).open() as records:
                for line in records:
                    case = json.loads(line)
                    description = case["input"]
                    bounds = list(map(int, description.split()[-4:]))
                    # This invocation also directs the historical CLI's reports into work.
                    result = subprocess.run(["././RootCounter", description], cwd=work,
                                            capture_output=True, text=True, timeout=30)
                    if result.returncode:
                        raise SystemExit(f"{case['id']} exited {result.returncode}\n"
                                         f"{description}\n{result.stderr}")
                    actual = read_counts(result.stdout, bounds)
                    if actual != case[key]:
                        raise SystemExit(f"{case['id']}\n{description}\n"
                                         f"Expected {case[key]}\nReceived {actual}")
                    tested += 1
    print(f"Matched every exact and lower-bound entry for {tested} cases.")


if __name__ == "__main__":
    main()
