#pragma once
#include <cstdint>
#include "isa/Instruction.h"

// Single-precision arithmetic, done exactly with integers and then rounded once. The host's
// floating point unit isn't used, because it doesn't have all of RISC-V's rounding modes and its
// flags depend on how the simulator was compiled.

enum FloatFlag {
	FLAG_INEXACT = 1,
	FLAG_UNDERFLOW = 2,
	FLAG_OVERFLOW = 4,
	FLAG_DIVIDE_BY_ZERO = 8,
	FLAG_INVALID = 16
};

struct FloatResult {
	int32_t value; // the bits of a float, or an integer
	int flags = 0;
};

// inst.rounding must not be ROUND_DYNAMIC. Operands that the instruction doesn't have are ignored.
FloatResult calculateFloat(const Instruction &inst, int32_t a, int32_t b, int32_t c);

float asFloat(int32_t bits); // for printing
