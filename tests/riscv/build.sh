#!/usr/bin/env bash
# Rebuilds the official RISC-V tests in this directory. Needs clang with RISC-V support, and lld.
# Usage: tests/riscv/build.sh <checkout of github.com/riscv-software-src/riscv-tests>
#
# Left out: fence_i (changing code while it runs) and ma_data (misaligned loads and stores).
# The processor supports neither. It raises an exception for the second, which RISC-V allows.
set -eu
here="$(cd "$(dirname "$0")" && pwd)"
isa="$1/isa"

for source in "$isa"/rv32ui/*.S "$isa"/rv32um/*.S "$isa"/rv32uf/*.S; do
	name=$(basename "$source" .S)
	case $name in fence_i | ma_data) continue ;; esac
	"${RISCV_CC:-clang}" --target=riscv32-unknown-elf -march=rv32imf -mabi=ilp32 -mno-relax -nostdlib \
		-fuse-ld=lld -Wl,-z,max-page-size=16,--strip-all -T "$here/../../programs/lib/link.ld" \
		-I"$here" -I"$isa/macros/scalar" "$source" -o "$here/$(basename "$(dirname "$source")")-$name.elf"
done
cp "$1/LICENSE" "$here/LICENSE"
