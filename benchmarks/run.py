#!/usr/bin/env python3
"""Measure a Release CLI on the same legacy-compatible input at three sizes."""

import argparse
from pathlib import Path
import statistics
import subprocess
import tempfile
import time


def write_log(path, lines):
    with path.open("w", encoding="ascii") as output:
        for index in range(lines):
            status = 200 if index % 5 else 404
            output.write(
                f'192.0.2.{1 + index % 250} - - '
                f'[15/Oct/2024:{index % 24:02d}:32:01 +0300] '
                f'"GET /api/users HTTP/1.1" {status} 1234\n'
            )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries", type=Path, nargs="+")
    parser.add_argument("--repeats", type=int, default=5)
    args = parser.parse_args()
    if args.repeats < 1:
        parser.error("--repeats must be at least 1")

    print("lines\tmedian_seconds\tlines_per_second\tbinary", flush=True)
    with tempfile.TemporaryDirectory() as directory:
        log = Path(directory) / "access.log"
        for lines in (10_000, 100_000, 1_000_000):
            write_log(log, lines)  # Generation and file creation are outside the timing.
            for binary in args.binaries:
                timings = []
                for attempt in range(args.repeats + 1):
                    start = time.perf_counter()
                    result = subprocess.run(
                        [binary.resolve()], input=f"{log}\n",
                        text=True, capture_output=True, check=True,
                    )
                    elapsed = time.perf_counter() - start
                    if f"Total requests - {lines}\n" not in result.stdout:
                        raise RuntimeError(f"{binary} did not process all {lines} lines")
                    if attempt > 0:  # First run warms up the file cache.
                        timings.append(elapsed)
                median = statistics.median(timings)
                print(f"{lines}\t{median:.4f}\t{lines / median:.0f}\t{binary}", flush=True)


if __name__ == "__main__":
    main()
