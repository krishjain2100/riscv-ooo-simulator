"""Command line options work, and invalid ones are refused."""
import tempfile
from functools import partial
from pathlib import Path

from checks.harness import ROOT, SIMULATOR, Check, Failure, execute, expect, simulate

SAMPLE = ROOT / "programs" / "sum.s"

# Name, exit status, text that must be printed, arguments
OPTIONS = [
    ("--stats", 0, "Instructions committed: 23", [SAMPLE, "--stats"]),
    ("options before the program", 0, "HALTED AT CYCLE LIMIT (CYCLE 5)", ["-cycles", "5", SAMPLE]),
    ("--mem-size", 1, "the program does not fit in memory (400 bytes)", [SAMPLE, "--mem-size", "400"]),
    ("unknown option", 1, "unknown option '--rob'", [SAMPLE, "--rob", "4"]),
    ("missing value", 1, "--rob-size needs a value", [SAMPLE, "--rob-size"]),
    ("uneven cache size", 1, "cache size 96 is not a multiple of line size x ways (64)",
     [SAMPLE, "--dcache-size", "96"]),
    ("zero size", 1, "--rob-size must be at least 1", [SAMPLE, "--rob-size", "0"]),
    ("superscalar", 0, "Decode, by slot (2 per cycle):", [SAMPLE, "--width", "2", "--stats"]),
    ("timeline past the end", 0, "ended at cycle 69", [SAMPLE, "--timeline", "100-200"]),
    ("invalid timeline range", 1, "invalid cycle range '9-3'", [SAMPLE, "--timeline", "9-3"]),
]


def check_option(status, text, arguments):
    result = execute(SIMULATOR, *arguments)
    expect(result, status, text, result.stdout + result.stderr)


def check_log():
    with tempfile.TemporaryDirectory() as folder:  # logs are written to the current folder
        logs = Path(folder) / "logs"
        simulate(SAMPLE, folder=folder)
        if logs.exists():
            raise Failure("wrote a log without being asked to")
        simulate(SAMPLE, "--log", folder=folder)
        if not any("COMMIT" in log.read_text() for log in logs.glob("*.log")):
            raise Failure("no log that shows commits")


CHECKS = [
    *(Check(name, partial(check_option, *option)) for name, *option in OPTIONS),
    Check("--log", check_log),
]
