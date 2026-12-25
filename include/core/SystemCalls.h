#pragma once
#include <cstdint>
#include <ostream>
#include <vector>
#include "memory/MemorySystem.h"

constexpr int RESULT_REGISTER = 10; // a0

struct SystemCallResult {
	enum class Kind { RETURNED, EXITED, UNKNOWN } kind;
	int32_t value = 0; // returned to the program, or its exit code
};

// The simulator does the work of an operating system, in no time. What the program writes goes to
// `output`.
SystemCallResult runSystemCall(
	const std::vector<int32_t> &registers, const MemorySystem &memory, std::ostream &output);
