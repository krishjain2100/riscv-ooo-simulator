"""Each program in tests/timelines/programs/ must produce exactly the timeline in expected/.

A program starts with a comment that says what it shows, and can have a second one with the options
it needs, such as "# options: --width 2".
"""
import difflib
from functools import partial

from checks.harness import ROOT, Check, Failure, simulate

FOLDER = ROOT / "tests" / "timelines"
OPTIONS = "# options: "
LAST_LEGEND_LINE = "S value from"


def options_of(lines):
    options = lines[1][len(OPTIONS):].split() if lines[1].startswith(OPTIONS) else []
    return options if "--timeline" in options else [*options, "--timeline", "1-60"]


def drawing_in(output):
    """The timeline itself, which starts after its legend and a blank line."""
    lines = output.splitlines(keepends=True)
    legend = next((i for i, line in enumerate(lines) if line.startswith(LAST_LEGEND_LINE)), len(lines))
    return lines[legend + 2:]


def check_timeline(program, options):
    expected = FOLDER / "expected" / f"{program.stem}.txt"
    if not expected.exists():
        raise Failure(f"there is no {expected.relative_to(ROOT)}")
    wanted = expected.read_text().splitlines(keepends=True)
    drawn = drawing_in(simulate(program, *options).stdout)
    if drawn != wanted:
        raise Failure("\n" + "".join(difflib.unified_diff(wanted, drawn, "expected", "drawn")).rstrip())


def checks():
    for program in sorted((FOLDER / "programs").glob("*.s")):
        lines = program.read_text().splitlines()
        yield Check(lines[0].lstrip("# "), partial(check_timeline, program, options_of(lines)))


CHECKS = list(checks())
