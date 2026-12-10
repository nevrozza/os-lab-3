#!/usr/bin/env python3
"""Measure sort time with identical inputs for every thread limit."""
import argparse
import csv
import os
import platform
import statistics
import subprocess
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", default="build/lab3")
    parser.add_argument("--sizes", nargs="+", type=int, default=[100000, 1000000, 10000000])
    parser.add_argument("--threads", nargs="+", type=int, default=[1, 2, 4, 6, 8])
    parser.add_argument("--patterns", nargs="+", choices=["random", "sorted", "reverse", "duplicates"],
                        default=["random", "sorted", "reverse", "duplicates"])
    parser.add_argument("--repeats", type=int, default=5)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--output", type=Path, default=Path("results"))
    args = parser.parse_args()
    if (args.repeats < 1 or any(n <= 0 for n in args.sizes)
            or any(p <= 0 for p in args.threads) or not 1 in args.threads
            or len(set(args.threads)) != len(args.threads)
            or not 0 <= args.seed <= 4294967295):
        parser.error("Use positive sizes, repeats and unique thread limits including 1; seed must fit unsigned int")

    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "environment.txt").write_text(
        f"OS: {platform.platform()}\nCPU: {platform.machine()}\n"
        f"Logical CPUs: {os.cpu_count()}\nAvailable CPUs: {len(os.sched_getaffinity(0))}\n"
        f"Parameters: {args}\n"
        + Path("/proc/cpuinfo").read_text(),
        encoding="utf-8"
    )
    with (args.output / "raw.csv").open("w", newline="") as raw_file, \
         (args.output / "summary.csv").open("w", newline="") as summary_file:
        raw = csv.writer(raw_file)
        summary = csv.writer(summary_file)
        raw.writerow(["pattern", "size", "threads", "repeat", "seed", "seconds"])
        summary.writerow(["pattern", "size", "threads", "median_seconds", "speedup", "efficiency"])
        for pattern in args.patterns:
            for size in args.sizes:
                times = {p: [] for p in args.threads}
                # Interleave thread counts and rotate their order between
                # repeats to reduce systematic warming/temperature bias.
                for repeat in range(args.repeats):
                    offset = repeat % len(args.threads)
                    for p in args.threads[offset:] + args.threads[:offset]:
                        result = subprocess.run(
                            [args.exe, "-t", str(p), "--generate", str(size),
                             "--pattern", pattern, "--seed", str(args.seed), "--benchmark"],
                            text=True, capture_output=True, check=True, timeout=600
                        )
                        elapsed = float(result.stdout.strip())
                        if elapsed <= 0:
                            raise RuntimeError("Timer resolution too low; increase the array size")
                        times[p].append(elapsed)
                        raw.writerow([pattern, size, p, repeat + 1, args.seed, elapsed])
                        raw_file.flush()
                baseline = statistics.median(times[1])
                for p in args.threads:
                    elapsed = statistics.median(times[p])
                    speedup = baseline / elapsed
                    summary.writerow([pattern, size, p, elapsed, speedup, speedup / p])
                    print(f"{pattern:10} n={size:10} p={p:2} T={elapsed:.6f}s S={speedup:.3f} E={speedup/p:.3f}")
                summary_file.flush()


if __name__ == "__main__":
    main()
