#pragma once
#include <cstdint>
#include <optional>

struct HostResult {
	uint32_t value = 0;
	uint32_t flags = 0;
	bool to_integer = false; // the value goes to an integer register
};

// Floating point for the reference, done by this computer's own hardware. The simulator calculates
// with integers instead.
//
// Runs one instruction, given its machine code, integer operand, the bits of the floating point
// registers, and the rounding mode in frm. Returns nothing if there is no such instruction.
std::optional<HostResult> runOnHost(
	uint32_t word, uint32_t integer, const uint32_t (&registers)[32], uint32_t frm);
