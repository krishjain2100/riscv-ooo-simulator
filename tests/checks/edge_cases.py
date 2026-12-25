"""Small assembly programs, each for one thing that is easy to get wrong."""
from functools import partial

from checks.harness import Check, expect, simulate_contents

# Name, exit status, text that must be printed, assembly
CASES = [
    ("labels", 0, "x2:    7", "j end\nstart: addi x2, x0, 7\nj done\nend:\nj start\ndone:\n"),
    ("empty program", 0, "FINISHED", ""),
    ("strings and bytes", 0, "hi # there",
     '.data\ns: .asciz "hi # there\\n"\n.text\nli a0, 1\nla a1, s\nli a2, 11\nli a7, 64\necall\n'),
    ("exit code", 7, "EXITED WITH CODE 7", "li a0, 7\nli a7, 93\necall\n"),
    ("overflow wraps around", 0, "x3: -2147483648", "li x1, 0x7fffffff\nli x2, 1\nadd x3, x1, x2\n"),
    ("division by zero", 0, "x3:   -1 | x4:    5", "li x1, 5\ndiv x3, x1, x0\nrem x4, x1, x0\n"),
    ("INT_MIN / -1", 0, "x3: -2147483648 | x4:    0",
     "li x1, -2147483648\nli x2, -1\ndiv x3, x1, x2\nli x4, 5\nrem x4, x1, x2\n"),

    ("load outside memory", 1, "load or store outside memory at 0x1004: lw x2, 0(x1)",
     "lui x1, 0x80000\nlw x2, 0(x1)\n"),
    ("misaligned load", 1, "misaligned load or store at 0x1000: lw x2, 2(x0)", "lw x2, 2(x0)\n"),
    ("misaligned jump", 1, "jump to a misaligned address at 0x1000: jalr x0, 0x102(x0)", "jalr x0, 0x102(x0)\n"),
    ("jump outside memory", 1, "instruction outside memory at 0x80000000", "lui x1, 0x80000\njr x1\n"),
    ("illegal instruction", 1, "illegal instruction at 0x0", ".data\nA: .word 0\n.text\njr x0\n"),
    ("unknown system call", 1, "unknown system call at 0x1004: ecall", "li a7, 5\necall\n"),

    ("instruction counter", 0, "x1:    0 | x2:    2 | x3:    0",
     "rdinstret x1\nnop\ncsrr x2, instret\nrdinstreth x3\n"),
    ("writing to a counter", 1, "illegal instruction at 0x0", ".data\nA: .word 0xc00110f3\n.text\njr x0\n"),

    ("rounding modes", 0, "x3: 1051372203 | x4: 1051372202 | x5:    1",
     "li x1, 1\nli x2, 3\nfcvt.s.w f1, x1\nfcvt.s.w f2, x2\nfdiv.s f3, f1, f2, rup\nfsrm x1\n"
     "fdiv.s f4, f1, f2\nfmv.x.w x3, f3\nfmv.x.w x4, f4\nfrflags x5\n"),
    ("invalid rounding mode", 1, "illegal instruction at 0x1008", "li x1, 5\nfsrm x1\nfadd.s f1, f1, f1\n"),
    ("float data", 0, "B: 3.75",
     ".data\nA: .float 1.5, 2.25\nB: .float 0\n.text\nflw f1, A(x0)\nflw f2, 4(x0)\nfadd.s f3, f1, f2\n"
     "fsw f3, B(x0)\n"),
]


def check_case(status, text, assembly):
    result = simulate_contents(assembly, "-cycles", "1000")
    expect(result, status, text, result.stdout)


CHECKS = [Check(name, partial(check_case, *case)) for name, *case in CASES]
