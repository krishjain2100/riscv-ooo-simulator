# Out-of-Order RISC-V Processor Simulator

A cycle-by-cycle C++17 simulator of an out-of-order processor using Tomasulo's algorithm. It runs real RISC-V machine code (RV32IMF), such as C programs compiled with clang and the CoreMark benchmark.

- Superscalar, with any number of instructions per cycle
- Register renaming, with reservation stations for each execution unit
- Reorder buffer for in-order commit and precise exceptions
- Single-precision floating point, with fused multiply-add, every rounding mode and exception flags
- One common data bus that finished results compete for
- Load/store queue with store-to-load forwarding, a store buffer and a single memory port
- Instruction and data caches that share main memory
- 2-bit branch prediction, a branch target buffer and a return address stack, with register map checkpoints for recovering from mispredictions

## Run

```bash
make compile
./main programs/bin/quicksort.elf   # a compiled C program
./main programs/sum.s               # an assembly program
```

This needs `make` and a C++17 compiler. It is tested with Clang and GCC on macOS (ARM), and with GCC on Linux (ARM and x86-64).

The simulator prints what the program writes, then the final registers. For an assembly program it also prints the data. Its exit status is the program's exit code, or 1 after an exception.

### Options

| Option | Effect |
|---|---|
| `-cycles N` | Stop after N cycles |
| `--stats` | Print instructions per cycle, flushes and what stalled decode |
| `--timeline` | Draw when each instruction reached each stage, for cycles 1 to 40 |
| `--timeline A-B` | The same, for cycles A to B |
| `--perfect-caches` | Make every cache access hit, to see the pipeline without cache delays |
| `--log` | Write a cycle-by-cycle log to `logs/` |

These change the hardware. Each takes a whole number of at least 1:

| Option | Default | Sets |
|---|---|---|
| `--width` | 1 | Instructions fetched, decoded and committed per cycle |
| `--adders` | 1 | Adders, which share their reservation stations |
| `--logic-units` | 1 | Logic units, which share their reservation stations |
| `--rob-size` | 64 | Reorder buffer entries |
| `--lsq-size` | 32 | Load/store queue entries |
| `--mem-size` | 1048576 | Memory size, in bytes. The C programs need the default |
| `--icache-size` | 4096 | Instruction cache size, in bytes |
| `--dcache-size` | 4096 | Data cache size, in bytes |
| `--line-size` | 32 | Bytes per cache line |
| `--ways` | 2 | Lines per cache set |
| `--cdb-width` | 1 | Results broadcast per cycle |
| `--store-buffer` | 4 | Committed stores waiting to be written to memory |
| `--checkpoints` | 4 | Unresolved branches and indirect jumps allowed at once |
| `--predictor-size` | 256 | 2-bit branch predictor counters |
| `--btb-size` | 64 | Branch target buffer entries |
| `--ras-size` | 8 | Return addresses remembered |
| `--add-rs` | 4 | Adder reservation stations |
| `--mul-rs` | 2 | Multiplier reservation stations |
| `--div-rs` | 2 | Divider reservation stations |
| `--branch-rs` | 2 | Branch reservation stations |
| `--logic-rs` | 4 | Logic reservation stations |
| `--fp-add-rs` | 4 | Floating point adder reservation stations |
| `--fp-mul-rs` | 4 | Floating point multiplier reservation stations |
| `--fp-div-rs` | 2 | Floating point divider reservation stations |
| `--add-lat` | 2 | Adder latency, in cycles |
| `--mul-lat` | 4 | Multiplier latency |
| `--div-lat` | 5 | Divider latency |
| `--branch-lat` | 2 | Branch latency |
| `--logic-lat` | 1 | Logic latency |
| `--fp-add-lat` | 4 | Floating point adder latency |
| `--fp-mul-lat` | 5 | Floating point multiplier latency |
| `--fp-div-lat` | 12 | Floating point divider latency |
| `--hit-lat` | 2 | Data cache latency, after 1 cycle to calculate the address |
| `--mem-lat` | 20 | Cycles to move one cache line to or from main memory |

A cache size must be a multiple of the line size times the number of ways. The line and memory sizes must be multiples of 4.

For example:

```bash
./main programs/bin/matmul.elf --stats --dcache-size 16384 --mul-rs 4
```

### Timeline

`./main tests/timelines/programs/dependences.s --timeline --perfect-caches` shows instructions executing out of order and committing in order:

```
                                  1
cycle           1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6
li x1, 6        F D E E C
li x2, 7          F D E E C
mul x3, x1, x2      F D . E E E E C
addi x4, x3, 1        F D . . . . E E C
add x5, x1, x2          F D E E . . . . C
xor x6, x1, x2            F D E W W . . . C
sub x7, x4, x6              F D . . . E E . C
(end)                         F D . . . . . . C
```

Cycle numbers read downwards, so the last column is cycle 16. `(end)` is the instruction that stops the program. Compiled programs have no source text, so their instructions are shown disassembled.

| | | | |
|---|---|---|---|
| `F` | Fetch | `S` | Take the value from an earlier store |
| `D` | Decode | `W` | Held up, usually by a busy result bus |
| `E` | Execute | `.` | Waiting |
| `A` | Calculate address | `C` | Commit |
| `M` | Access data cache | `x` | Squashed by a misprediction or exception |
| `m` | Wait for main memory after a miss | `!` | Exception |

The `addi` needs `x3` from the multiply, so it waits. The `add` and `xor` after it don't, so they execute first. The `xor` finishes in the same cycle as the `add`, then competes with the multiply. Both are older and get the bus first, so its own result waits two cycles.

Without `--perfect-caches`, the first instruction is fetched in cycle 21, after its cache line arrives from main memory.

## How it works

Each cycle, the processor can fetch, decode and commit one instruction, or more with `--width`. With a width of 2, a dependent instruction waits, and whatever was fetched after a taken jump is thrown away (`./main tests/timelines/programs/superscalar.s --timeline --perfect-caches --width 2 --cdb-width 2 --adders 2`):

```
                                   1
cycle            1 2 3 4 5 6 7 8 9 0 1 2
add x1, x2, x3   F D E E C
add x4, x5, x6   F D E E C
add x7, x1, x4     F D . E E C
add x8, x7, x7     F D . . . E E C
j over               F D . . . . C
add x9, x9, x9       F x
add x10, x8, x8          F D . . E E C
add x11, x2, x2          F D E E . . C
(end)                      F D . . . . C
(illegal)                  F x
```

- **Fetch** reads instructions that follow each other in one cache line. It follows a branch or jump only if it is in the branch target buffer. Otherwise decode finds the target, which costs a cycle. Returns go to the address on top of the return stack.
- **Decode** renames registers and reserves a reorder buffer entry and a reservation station. A branch or indirect jump also needs a checkpoint, which saves the register map and the return stack. If anything is unavailable, decode stalls.
- **Execute** starts the oldest ready instruction in each unit, including each copy of the adder and the logic unit. Units are pipelined, except the two dividers, which do one division at a time.
- **Floating point** has three units. The adder also compares, converts and moves values. The multiplier also does fused multiply-adds, and the divider square roots. Exception flags are added to `fflags` when an instruction commits, so instructions on a wrong path never set them.
- **Results** go out on the common data bus, oldest first. A result that doesn't get the bus stays in its unit and can hold up the instructions behind it.
- **Loads and stores** calculate their addresses in program order. If an earlier store to the same bytes is still waiting, a load takes its value from it. If that store wrote only some of the bytes, the load waits until they reach the cache. Otherwise it reads the data cache. The cache has one port, which can start one access per cycle.
- **Branches** and indirect jumps are checked as soon as they execute. After a misprediction, only younger instructions are discarded, and the register map and return stack are restored from the checkpoint.
- **Commit** retires instructions in order. Stores move to the store buffer, which writes them to the data cache when its port is free.
- **Caches** replace the least recently used line in a set. The data cache writes a changed line back to main memory only when that line is replaced. Each cache handles one miss at a time, and a miss in the data cache holds up the accesses behind it. Main memory moves one line at a time and serves the data cache first.
- **System calls** wait until everything before them has finished, and everything after them is fetched again. The simulator then does the work of the operating system, in no time. Reading a counter or accessing the floating point state waits in the same way, so it sees exactly the instructions before it.

### Differences from a real processor

- The only control and status registers are the floating point state, and the cycle, time and instruction counters, which can't be written. `time` advances once per cycle.
- There are no interrupts or privilege levels.
- Floating point is single precision only. There is no `double`.
- A misaligned load or store raises an exception, which RISC-V allows.
- A program can't change its own code, because `fence.i` isn't supported.
- Loads and stores use physical addresses. There is no virtual memory.

## Compiling C programs

The programs in [`programs/`](programs/) are already compiled, in [`programs/bin/`](programs/bin/). To add your own, save it as `programs/name.c` and run:

```bash
make programs
./main programs/bin/name.elf
```

This needs clang with RISC-V support, and the lld linker. Apple's clang has neither, so on a Mac:

```bash
brew install llvm lld
make programs RISCV_CC="$(brew --prefix llvm)/bin/clang"
```

There is no standard library. [`programs/lib/io.h`](programs/lib/io.h) provides `print`, `print_int` and `print_float`. The value that `main` returns becomes the exit code.

Any other statically linked 32-bit RISC-V ELF file works too, if it was compiled with `-march=rv32im -mabi=ilp32` or `-march=rv32imf -mabi=ilp32f`, fits in memory, and only uses these Linux system calls:

| `a7` | Call | Effect |
|---|---|---|
| 64 | `write` | Prints `a2` bytes from address `a1`. Every file descriptor in `a0` goes to the terminal |
| 93, 94 | `exit`, `exit_group` | Ends the program with exit code `a0` |

## Writing assembly

A file that isn't ELF is read as assembly, in the standard syntax. This is [`programs/sum.s`](programs/sum.s):

```
# Adds up the four numbers in A and stores the total in S
.data
A:    .word 10, 20, 30, 40
S:    .word 0

.text
      li   x1, 4            # numbers left
loop: lw   x3, A(x2)
      add  x4, x4, x3
      addi x2, x2, 4
      addi x1, x1, -1
      bnez x1, loop
      sw   x4, S(x0)
```

| Type | Instructions |
|---|---|
| Arithmetic | `add` `sub` `addi` `lui` `auipc` |
| Multiply and divide | `mul` `mulh` `mulhsu` `mulhu` `div` `divu` `rem` `remu` |
| Comparison | `slt` `slti` `sltu` `sltiu` |
| Logic and shifts | `and` `or` `xor` `andi` `ori` `xori` `sll` `srl` `sra` `slli` `srli` `srai` |
| Memory | `lb` `lh` `lw` `lbu` `lhu` `sb` `sh` `sw` `fence` |
| Control flow | `beq` `bne` `blt` `bge` `bltu` `bgeu` `jal` `jalr` |
| Floating point | `fadd.s` `fsub.s` `fmul.s` `fdiv.s` `fsqrt.s` `fmadd.s` `fmsub.s` `fnmsub.s` `fnmadd.s` `fmin.s` `fmax.s` `fsgnj.s` `fsgnjn.s` `fsgnjx.s` `feq.s` `flt.s` `fle.s` `fclass.s` |
| Convert and move | `fcvt.w.s` `fcvt.wu.s` `fcvt.s.w` `fcvt.s.wu` `fmv.x.w` `fmv.w.x` `flw` `fsw` |
| System | `ecall` `ebreak` |
| Control registers | `csrrw` `csrrs` `csrrc` `csrrwi` `csrrsi` `csrrci`, with `fflags` `frm` `fcsr` or a counter |
| Counters | `rdcycle` `rdtime` `rdinstret`, and `rdcycleh` `rdtimeh` `rdinstreth` for the upper 32 bits. |
| Shorthands | `nop` `li` `la` `mv` `not` `neg` `seqz` `snez` `sltz` `sgtz` `beqz` `bnez` `bltz` `bgez` `blez` `bgtz` `bgt` `ble` `bgtu` `bleu` `j` `jr` `call` `ret` `csrr` `csrw` `fmv.s` `fneg.s` `fabs.s` `fgt.s` `fge.s` `frflags` `frrm` `frcsr` `fsflags` `fsrm` `fscsr` |
| Data | `.word` `.float` `.half` `.byte` `.asciz` `.string` `.space` `.zero` `.align` |

- Registers are `x0` to `x31` and `f0` to `f31`, or their standard names, such as `sp`, `a0` and `fa0`. All start at 0, and `x0` is always 0.
- Instructions that round can end with a rounding mode: `rne` `rtz` `rdn` `rup` `rmm`. Otherwise they use the one in `frm`, which starts as `rne`.
- Memory is addressed by byte, so consecutive words are 4 apart.
- Data goes at address 0, in order. Code goes at address 0x1000, or after the data if there is more.
- `NAME(register)` works for data in the first 2 KB. For the rest, load its address with `la`.
- Branches and jumps take a label, or a distance in bytes, such as `-12`.
- Numbers are decimal, or hexadecimal with `0x`. `#` starts a comment.
- A program ends after its last instruction, or at an `ebreak` or an exit system call.

As in all RISC-V processors, arithmetic wraps around on overflow, and dividing by zero gives -1. Illegal instructions, misaligned addresses, addresses outside memory and unknown system calls raise an exception, which stops the program at that instruction. Mistakes in an assembly program are reported with their line number.

## Experiments

`make experiments` (needs Python with matplotlib) runs six of the C programs and [CoreMark](#coremark), which takes about half a minute, and writes [`results.csv`](experiments/results.csv).

### What limits each program

Change in cycles when one part of the hardware is changed:

| Change | Quicksort | Matrix multiply | Prime sieve | Queens | Checksum | N-body | CoreMark |
|---|---|---|---|---|---|---|---|
| Default hardware, in cycles | 165,573 | 353,089 | 1,088,074 | 30,297 | 197,501 | 844,608 | 18,120,908 |
| Every cache access hits | -0.9% | -27.4% | -64.8% | -1.8% | -0.3% | -0.1% | -1.0% |
| Main memory takes 10 cycles, not 20 | -0.5% | -18.7% | -39.3% | -1.1% | -0.2% | -0.1% | -0.5% |
| Cache lines of 64 bytes, not 32 | -0.4% | +0.3% | -15.0% | -0.9% | -0.1% | -0.1% | -0.3% |
| Direct-mapped caches, not 2-way | +0.5% | +15.7% | -0.9% | 0% | 0% | 0% | +2.2% |
| 4 multiplier reservation stations, not 2 | -0.6% | -4.6% | 0% | 0% | 0% | 0% | -1.2% |
| 8 floating point multiplier stations, not 4 | 0% | 0% | 0% | 0% | 0% | -8.3% | 0% |
| Floating point division takes 6 cycles, not 12 | 0% | 0% | 0% | 0% | 0% | -11.8% | 0% |
| 2 results per cycle, not 1 | -2.7% | -0.2% | -0.7% | -0.5% | 0% | -2.5% | -1.5% |
| 1 branch checkpoint, not 4 | +5.0% | 0% | +5.7% | +9.1% | 0% | +0.5% | +12.6% |
| 1 branch predictor counter, not 256 | +6.5% | 0% | +7.7% | +14.3% | 0% | +1.2% | +21.8% |
| 1 return address remembered, not 8 | 0% | 0% | 0% | +2.9% | 0% | 0% | 0% |

- **Matrix multiply and the prime sieve** mostly wait for main memory, because their data doesn't fit in the cache.
- **N-body** is held back by the floating point multiplier and divider.
- **CoreMark, queens and quicksort** depend on how well branches are predicted.
- **The checksum** is limited only by the one instruction that can be decoded per cycle.

### Data cache size

![Instructions per cycle against data cache size](experiments/ipc-vs-dcache.svg)

The matrix multiply uses 12 KB of data and the prime sieve 20 KB. Each reaches full speed at the first size that holds all of it. The matrix multiply already gains most of that at 4 KB.

### Reorder buffer size

![Instructions per cycle against reorder buffer size](experiments/ipc-vs-rob.svg)

With the default width of 1, the processor can never exceed 1 instruction per cycle.

### Processor width

![Instructions per cycle against processor width](experiments/ipc-vs-width.svg)

| Width | Quicksort | Matrix multiply | Prime sieve | Queens | Checksum | N-body | CoreMark |
|---|---|---|---|---|---|---|---|
| 1 | 0.83 | 0.72 | 0.32 | 0.89 | 1.00 | 0.61 | 0.86 |
| 2 | 1.17 | 1.01 | 0.35 | 1.40 | 1.83 | 0.66 | 1.24 |
| 3 | 1.28 | 1.15 | 0.36 | 1.65 | 2.50 | 0.66 | 1.38 |
| 4 | 1.34 | 1.17 | 0.36 | 1.78 | 3.12 | 0.66 | 1.44 |

A processor that is N wide here also has N adders, N logic units, N results per cycle, and N times the checkpoints and the reservation stations for integers. The checksum gains the most, because it rarely mispredicts a branch or misses the cache. The prime sieve gains almost nothing, because it mostly waits for main memory. Neither does n-body, because there is still only one of each floating point unit.

## CoreMark

[CoreMark](https://github.com/eembc/coremark) is a standard benchmark for small processors. It takes about three seconds to simulate:

```bash
./main programs/bin/coremark.elf --stats
```

| Hardware | CoreMark/MHz | Instructions per cycle |
|---|---|---|
| Default | 3.316 | 0.864 |
| Every cache access hits | 3.347 | 0.872 |
| 2 wide, as in [Processor width](#processor-width) | 4.758 | 1.240 |
| 4 wide | 5.516 | 1.437 |

The default result in CoreMark's own format:

```
CoreMark/MHz 1.0 : 3.316 / Homebrew Clang 23.1.0 -O2 -march=rv32im -mabi=ilp32 / static data, 4 KB instruction and 4 KB data caches at core speed, 20 cycles per 32-byte line from main memory
```

This is the score of a simulated design, not of a chip. CoreMark's source is unchanged, and its checksums are correct. [`programs/coremark/`](programs/coremark/) holds the clock and printing code it needs, and [`build.sh`](programs/coremark/build.sh), which rebuilds it.

## Code layout

The code is in `src/`, and its headers are in the same folders of [`include/`](include/).

| Folder | Holds |
|---|---|
| [`src/isa/`](src/isa/) | The instruction set: a table of every instruction, encoding, decoding, and what each one calculates |
| [`src/program/`](src/program/) | The assembler and the ELF loader |
| [`src/memory/`](src/memory/) | Caches and main memory |
| [`src/frontend/`](src/frontend/) | Fetch and branch prediction |
| [`src/backend/`](src/backend/) | Register map, reorder buffer, reservation stations, execution units, load/store queue, result bus |
| [`src/core/`](src/core/) | The decode, execute and commit stages, and the processor that runs them |
| [`src/trace/`](src/trace/) | Records what each instruction does, for the timeline and the log |
| [`src/report/`](src/report/) | Prints the results, statistics and timeline |
| [`src/cli/`](src/cli/) | Command line options |
| [`src/common/`](src/common/) | The hardware configuration, the statistics, exceptions and text parsing |
| [`tests/fuzz/`](tests/fuzz/) | Random program generator, reference interpreter and timeline checker, with headers in [`tests/include/fuzz/`](tests/include/fuzz/) |
| [`tests/checks/`](tests/checks/) | Every other test, run by [`tests/run.py`](tests/run.py) |

To follow one cycle, start at `Processor::step` in [`Processor.cpp`](src/core/Processor.cpp). [`Core.h`](include/core/Core.h) lists the parts that the stages share.

`make compile` only recompiles what changed. `make format` applies the style in [`.clang-format`](.clang-format), and needs clang-format.

## Tests

```bash
make test
```

This needs Python 3.9 or newer.

- 60 of the [official RISC-V tests](https://github.com/riscv-software-src/riscv-tests) must pass. They cover every kind of calculation, load, store and jump, including floating point. Two are left out, because they test misaligned loads and stores, and changing code while it runs.
- About 20,000 random programs, half of them on random hardware up to 4 instructions wide, must match a reference interpreter that shares no code with the simulator. Every cycle is also checked against the hardware's limits, such as one result per bus and one division at a time. The data cache holds real data, so a caching mistake gives wrong results.
- Two million single floating point calculations, mostly with awkward numbers, must match this computer's own floating point hardware in both result and flags. The simulator itself calculates with integers.
- The programs in [`programs/`](programs/), including CoreMark, must match the same interpreter, and give the right answer.
- Small programs in [`tests/timelines/programs/`](tests/timelines/programs/) must produce exactly the timelines in [`tests/timelines/expected/`](tests/timelines/expected/), at least one for each hardware feature.
- Invalid programs must be rejected.

The official tests are included already compiled. [`tests/riscv/build.sh`](tests/riscv/build.sh) rebuilds them.

## Credits

Coursework for COL216, IIT Delhi. The course provided the original specification and class skeleton; I implemented the processor.

The official RISC-V tests are copyright the Regents of the University of California, under the licence in [`tests/riscv/LICENSE`](tests/riscv/LICENSE).

CoreMark is a registered trademark of EEMBC, used under the licence in [`programs/coremark/LICENSE.md`](programs/coremark/LICENSE.md).
