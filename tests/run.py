"""Runs every test. Use `make test`, which first builds the two programs that this runs."""
import os
import resource
import sys
from concurrent.futures import ThreadPoolExecutor

from checks import edge_cases, invalid_programs, options, programs, random_programs, riscv, timelines
from checks.harness import CPU_SECONDS, Failure

GROUPS = {
    "Programs": programs.CHECKS,
    "Official RISC-V tests": riscv.CHECKS,
    "Invalid programs": invalid_programs.CHECKS,
    "Edge cases": edge_cases.CHECKS,
    "Options": options.CHECKS,
    "Hardware timing": timelines.CHECKS,
    "Random programs": random_programs.CHECKS,
}


def outcome(check):
    """Returns whether the check passed, and what to print about it."""
    try:
        detail = check.run()
    except Failure as failure:
        return False, f"FAIL  {check.name}: {failure}"
    return True, f"ok    {check.name}" + (f": {detail}" if detail else "")


def main():
    # The programs started here inherit this, so one that hangs is stopped and fails its test
    _, hard_limit = resource.getrlimit(resource.RLIMIT_CPU)
    resource.setrlimit(resource.RLIMIT_CPU, (CPU_SECONDS, hard_limit))

    failures = 0
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        # Slow ones start first, and the results are printed in order
        checks = [check for group in GROUPS.values() for check in group]
        running = {check: pool.submit(outcome, check) for check in sorted(checks, key=lambda check: not check.slow)}
        for title, group in GROUPS.items():
            print(f"== {title}")
            for check in group:
                passed, text = running[check].result()
                print(text, flush=True)
                failures += not passed

    print(f"\n{failures} failed" if failures else "\nAll tests passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
