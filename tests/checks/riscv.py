"""The official RISC-V tests. Each exits with 0, or with the number of the case that failed."""
from checks.harness import ROOT, Check, Failure, simulate

COUNT = 60


def check_all():
    tests = sorted((ROOT / "tests" / "riscv").glob("*.elf"))
    if len(tests) != COUNT:
        raise Failure(f"found {len(tests)} tests, not {COUNT}")
    failed = []
    for test in tests:
        result = simulate(test, "-cycles", "100000")
        if result.status != 0 or "\n=== EXITED WITH CODE 0 " not in result.stdout:
            failed.append(f"{test.stem} ({result.ending})")
    if failed:
        raise Failure(", ".join(failed))


CHECKS = [Check(f"all {COUNT} pass", check_all)]
