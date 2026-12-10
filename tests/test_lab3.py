import random
import re
import resource
import subprocess
import sys
import time
from pathlib import Path
import unittest

EXE = sys.argv.pop(1)


def run(args, data="", **kwargs):
    return subprocess.run(
        [EXE, *args], input=data, text=True, capture_output=True,
        timeout=30, **kwargs
    )


class LabTests(unittest.TestCase):
    def check_array(self, values, threads, trace=False):
        args = ["-t", str(threads)]
        if trace:
            args.append("--trace")
        result = run(args, str(len(values)) + "\n" + " ".join(map(str, values)))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(list(map(int, result.stdout.split())), sorted(values))
        return result.stderr

    def test_sort(self):
        for values in ([], [1], [1, 2], [2, 1], [1, 1], [3, -1, 3, 0, -2]):
            self.check_array(values, 1)
        self.check_array([5] * 20000, 4)
        rng = random.Random(42)
        values = [rng.randrange(-100000, 100000) for _ in range(100000)]
        self.check_array(values, 1)
        log = self.check_array(values, 4, trace=True)
        started = re.findall(r"start PID=(\d+) TID=(\d+)", log)
        finished = re.findall(r"finish PID=(\d+) TID=(\d+)", log)
        self.assertEqual(sorted(started), sorted(finished))
        self.assertEqual(len({pid for pid, _ in started}), 1)
        self.assertGreater(len({tid for _, tid in started}), 1)

    def test_invalid_input(self):
        for args, data in ((["-t", "0"], "0"), (["-t", "1"], "2 1")):
            self.assertNotEqual(run(args, data).returncode, 0)

    def test_allocation_failure(self):
        def restrict_memory():
            resource.setrlimit(resource.RLIMIT_AS, (64 * 1024**2, 64 * 1024**2))
        result = run(["-t", "1", "--generate", "100000000"],
                     preexec_fn=restrict_memory)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("malloc", result.stderr)

    def test_os_thread_limit(self):
        # Sampling does not prove the count at every instant.
        limit = 4
        with subprocess.Popen(
            [EXE, "-t", str(limit), "--generate", "5000000", "--trace"],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
        ) as process:
            observed = 0
            deadline = time.monotonic() + 30
            try:
                while process.poll() is None:
                    if time.monotonic() > deadline:
                        self.fail("thread observation timed out")
                    try:
                        status = Path(f"/proc/{process.pid}/status").read_text()
                    except (FileNotFoundError, ProcessLookupError):
                        break
                    match = re.search(r"^Threads:\s+(\d+)", status, re.MULTILINE)
                    if match:
                        count = int(match[1])
                        self.assertLessEqual(count, limit)
                        observed = max(observed, count)
                    time.sleep(0.005)
                self.assertEqual(process.wait(timeout=5), 0)
                self.assertGreaterEqual(observed, 1)
                if limit > 1:
                    self.assertGreater(observed, 1)
            finally:
                if process.poll() is None:
                    process.kill()
                    process.wait()


if __name__ == "__main__":
    unittest.main()
