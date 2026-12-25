"""What the checks use to run the simulator and to describe a failure."""
from __future__ import annotations

import re
import signal
import subprocess
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

ROOT = Path(__file__).resolve().parents[2]
SIMULATOR = ROOT / "main"
FUZZER = ROOT / "build" / "fuzz"

CPU_SECONDS = 20  # that each process can use


class Failure(Exception):
    """What a check found wrong."""


@dataclass(frozen=True)
class Check:
    name: str
    run: Callable[[], str | None]  # raises Failure, or returns anything worth printing
    slow: bool = False


@dataclass(frozen=True)
class Result:
    status: int
    stdout: str
    stderr: str

    @property
    def ending(self) -> str:
        if self.status >= 0:
            return f"exit status {self.status}"
        return f"stopped by {signal.Signals(-self.status).name}"

    def fail(self, reason: str):
        """Raises a Failure that shows the start of the output."""
        lines = (self.stderr + self.stdout).splitlines()[:8]
        raise Failure("\n      ".join([f"{reason} ({self.ending})", *lines]))


def execute(program: Path, *arguments, folder: Path | None = None) -> Result:
    done = subprocess.run([program, *arguments], cwd=folder, stdin=subprocess.DEVNULL, capture_output=True,
                          text=True, errors="replace")
    return Result(done.returncode, done.stdout, done.stderr)


def simulate(program: Path, *options, folder: Path | None = None) -> Result:
    return execute(SIMULATOR, program, *options, folder=folder)


def simulate_contents(contents: str | bytes, *options) -> Result:
    """Runs a program that isn't in a file: assembly text, or the bytes of an ELF file."""
    with tempfile.TemporaryDirectory() as folder:
        program = Path(folder) / "program"
        program.write_bytes(contents.encode() if isinstance(contents, str) else contents)
        return simulate(program, *options)


def expect(result: Result, status: int, text: str, output: str):
    """`output` is the part of the result that must contain the text."""
    if result.status != status:
        result.fail(f"expected exit status {status}")
    if text not in output:
        result.fail(f"expected '{text}'")


def cycles_of(result: Result) -> int | None:
    found = re.search(r"^===.*\(CYCLE (\d+)\) ===$", result.stdout, re.M)
    return int(found[1]) if found else None
