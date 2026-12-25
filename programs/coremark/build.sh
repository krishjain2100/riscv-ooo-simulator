#!/usr/bin/env bash
# Rebuilds programs/bin/coremark.elf. Needs clang with RISC-V support, and lld.
# Usage: programs/coremark/build.sh <checkout of github.com/eembc/coremark>
set -eu
here="$(cd "$(dirname "$0")" && pwd)"
lib="$here/../lib"
flags="-O2 -march=rv32im -mabi=ilp32"

# CoreMark must run for 10 seconds, which is 10 million cycles at 1 MHz. 60 iterations take that long on
# any hardware that runs up to 1.5 instructions per cycle.
"${RISCV_CC:-clang}" --target=riscv32-unknown-elf $flags -mno-relax -ffreestanding -nostdlib \
	-fuse-ld=lld -Wl,-z,max-page-size=16,--strip-all -T "$lib/link.ld" \
	-DITERATIONS=60 -DPERFORMANCE_RUN=1 -DCOMPILER_FLAGS="\"$flags\"" -I"$here" -I"$1" \
	"$lib/start.s" "$lib/io.c" "$here/core_portme.c" "$1"/core_*.c -o "$here/../bin/coremark.elf"
cp "$1/LICENSE.md" "$here/LICENSE.md"
