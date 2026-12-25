#include "core/ControlRegisters.h"
#include "isa/Csr.h"

// Time passes at one tick per cycle, and instret doesn't count the instruction that reads it
static uint32_t readCounter(int number, const Stats &stats) {
	bool upper_half = number & csr::UPPER_HALF;
	uint64_t count = (number & ~csr::UPPER_HALF) == csr::INSTRET ? stats.committed : stats.cycles;
	return (uint32_t)(upper_half ? count >> 32 : count);
}

static uint32_t newValue(OpCode op, uint32_t old, uint32_t operand) {
	switch (op) {
		case OpCode::CSRRS:
		case OpCode::CSRRSI: return old | operand;
		case OpCode::CSRRC:
		case OpCode::CSRRCI: return old & ~operand;
		default: return operand;
	}
}

int32_t ControlRegisters::access(const Instruction &inst, uint32_t operand, Stats &stats) {
	if (csr::isCounter(inst.csr)) { // decoding has checked that this doesn't write
		stats.counter_reads++;
		return (int32_t)readCounter(inst.csr, stats);
	}

	// fflags and frm are parts of fcsr
	const int shift = inst.csr == csr::FRM ? 5 : 0;
	const uint32_t mask = inst.csr == csr::FFLAGS ? 31 : inst.csr == csr::FRM ? 7 : 255;
	const uint32_t old = fcsr_ >> shift & mask;
	const uint32_t value = newValue(inst.op, old, operand) & mask;
	fcsr_ = (fcsr_ & ~(mask << shift)) | value << shift;
	return (int32_t)old;
}
