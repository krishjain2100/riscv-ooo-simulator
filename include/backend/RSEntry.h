#pragma once
#include <array>
#include <cstdint>
#include "isa/Instruction.h"

constexpr int NO_TAG = -1; // tags are positions in the reorder buffer

// What an instruction calculated, on its way to the instructions that wait for it
struct Result {
	int rob_tag;
	int32_t value;
	int float_flags = 0; // floating point exceptions, as in fflags
};

struct Operand {
	int tag = NO_TAG; // the instruction that will produce it, until the value is known
	int32_t value = 0;

	bool ready() const { return tag == NO_TAG; }
};

// An instruction that waits for its operands in a reservation station or the load/store queue. It
// stays there until it has finished.
struct RSEntry {
	Instruction inst;
	std::array<Operand, 3> operands; // only fused multiply-adds have a third one
	int order = 0;                   // lower is older
	int rob_tag = NO_TAG;
	uint32_t address = 0; // of a load, once calculated
	bool valid = false;
	bool executing = false;

	bool ready() const { return operands[0].ready() && operands[1].ready() && operands[2].ready(); }

	void receive(const Result &result) {
		for (Operand &operand : operands) {
			if (operand.tag == result.rob_tag) operand = {NO_TAG, result.value};
		}
	}
};
