#pragma once
#include <cstdint>
#include "common/Stats.h"
#include "isa/Instruction.h"

// The floating point state, and the counters that programs can read
class ControlRegisters {
public:
	uint32_t fcsr() const { return fcsr_; }
	int roundingMode() const { return (int)(fcsr_ >> 5); }
	void addFloatFlags(int flags) { fcsr_ |= flags; }

	// Carries out a CSR instruction, and returns the old value
	int32_t access(const Instruction &inst, uint32_t operand, Stats &stats);

private:
	uint32_t fcsr_ = 0; // rounding mode (bits 5-7) and floating point exceptions (0-4)
};
