"""Programs that can't be loaded are rejected with a clear message."""
from functools import partial

from checks.harness import ROOT, Check, Failure, expect, simulate, simulate_contents

# Name, message, assembly
ASSEMBLY = [
    ("unknown jump label", "line 3: unknown label 'dnoe'", "# comment\naddi x1, x0, 1\nj dnoe\n"),
    ("unknown branch label", "line 1: unknown label 'dnoe'", "beq x0, x0, dnoe\n"),
    ("unknown data label", "line 4: unknown label 'B'", ".data\nA: .word 1\n.text\nlw x1, B(x0)\n"),
    ("label defined twice", "line 2: label 'a' is already defined", "a: nop\na: nop\n"),
    ("register out of range", "line 1: invalid register 'x40'", "addi x40, x0, 1\n"),
    ("malformed register", "line 1: invalid register 'y1'", "addi y1, x0, 1\n"),
    ("unknown instruction", "line 1: unknown instruction 'foo'", "foo x1, x0, 1\n"),
    ("unknown directive", "line 2: unknown directive '.foo'", ".data\n.foo 1\n"),
    ("missing operand", "line 1: expected 3 operands, got 2", "add x1, x2\n"),
    ("malformed number", "line 1: expected a number, got '1x'", "addi x1, x0, 1x\n"),
    ("immediate too large", "line 1: immediate 2048 is outside -2048 to 2047", "addi x1, x0, 2048\n"),
    ("malformed address", "line 1: expected offset(register), got '4'", "lw x1, 4\n"),
    ("unknown control register", "line 1: unknown control register 'cycles'", "csrr x1, cycles\n"),
    ("write to a counter", "line 1: the counters can only be read", "csrw cycle, x1\n"),
    ("integer register for a float", "line 1: invalid floating point register 'x1'", "fadd.s f1, f2, x1\n"),
    ("malformed float", "line 2: expected a number, got '1.5x'", ".data\nA: .float 1.5x\n"),
    ("too much data", "the program does not fit in memory (1048576 bytes)", ".data\nA: .space 2000000\n"),
]

# Name, message, and the bytes of hello.elf to change: where, and to what
DAMAGE = [
    ("64-bit ELF", "not a 32-bit little-endian ELF file", 4, b"\x02"),
    ("ELF for another processor", "not a RISC-V program", 18, b"\x28"),
    ("ELF that is not linked", "not an executable", 16, b"\x01"),
    ("ELF with compressed instructions", "uses compressed instructions", 36, b"\x01"),
    ("ELF with double precision", "uses double precision", 36, b"\x04"),
    ("ELF with impossible offsets", "ELF file is cut short", 28, b"\xff\xff\xff\xff"),
]


def check_rejected(message, make_contents):
    result = simulate_contents(make_contents(), "-cycles", "1000")
    expect(result, 1, message, result.stderr)


def check_missing_file():
    result = simulate(ROOT / "tests" / "missing.s")
    expect(result, 1, "cannot open '", result.stderr)
    if "missing.s'" not in result.stderr or result.stdout:
        raise Failure("expected the file's name, and no other output")


def hello():
    return (ROOT / "programs" / "bin" / "hello.elf").read_bytes()


def damaged_hello(offset, replacement):
    original = hello()
    return original[:offset] + replacement + original[offset + len(replacement):]


CHECKS = [
    *(Check(name, partial(check_rejected, message, partial(str, text))) for name, message, text in ASSEMBLY),
    Check("missing file", check_missing_file),
    *(Check(name, partial(check_rejected, message, partial(damaged_hello, offset, replacement)))
      for name, message, offset, replacement in DAMAGE),
    Check("ELF cut short", partial(check_rejected, "ELF file is cut short", lambda: hello()[:60])),
]
