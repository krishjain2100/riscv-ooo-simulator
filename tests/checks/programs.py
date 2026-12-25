"""The programs in programs/ give the right answer, in the expected number of cycles."""
from functools import partial

from checks.harness import FUZZER, ROOT, Check, Failure, cycles_of, execute, simulate

MAX_CYCLES = 30_000_000

# Program, a line it must print, and cycles. The cycle counts are this simulator's own, recorded so
# that a change in timing never goes unnoticed.
PROGRAMS = [
    ("bin/hello.elf", "Hello from RISC-V!", 261),
    ("bin/quicksort.elf", "sorted, from -4995 to 4999", 165573),
    ("bin/matmul.elf", "matrix checksum -754094080", 353089),
    ("bin/primes.elf", "2262 primes below 20000", 1088074),
    ("bin/queens.elf", "40 ways to place 7 queens", 30297),
    ("bin/crc32.elf", "crc 1177296417", 197501),
    ("bin/nbody.elf", "energy -0.191106 became -0.191102", 844608),
    ("bin/coremark.elf", "Correct operation validated. See README.md for run and reporting rules.", 18120908),
    ("sum.s", "S: 100", 69),
]


def check_program(name, line, cycles):
    result = simulate(ROOT / "programs" / name, "-cycles", str(MAX_CYCLES))
    if result.status != 0 or line not in result.stdout.splitlines():
        result.fail(f"expected the line '{line}'")
    if cycles_of(result) != cycles:
        raise Failure(f"took {cycles_of(result)} cycles, not {cycles}")


def check_reference():
    folder = ROOT / "programs"
    result = execute(FUZZER, *sorted(folder.glob("bin/*.elf")), *sorted(folder.glob("*.s")))
    if result.status != 0:
        result.fail("a program differs from the reference")


CHECKS = [
    *(Check(name, partial(check_program, name, line, cycles), slow="coremark" in name)
      for name, line, cycles in PROGRAMS),
    Check("every program matches the reference", check_reference, slow=True),
]
