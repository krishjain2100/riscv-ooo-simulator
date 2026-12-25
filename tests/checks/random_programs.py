"""Random programs must behave exactly as they do on the fuzzer's reference interpreter."""
from functools import partial

from checks.harness import FUZZER, Check, execute

PARTS = 4  # that can run at the same time
PROGRAMS = 5000  # in each


def check_seeds(first):
    result = execute(FUZZER, str(PROGRAMS), str(first))
    if result.status != 0:
        result.fail("the simulator and the reference differ")
    return result.stdout.replace("ok", "", 1).strip()


CHECKS = [
    Check(f"seeds {first} to {first + PROGRAMS - 1}", partial(check_seeds, first), slow=True)
    for first in range(1, PARTS * PROGRAMS, PROGRAMS)
]
