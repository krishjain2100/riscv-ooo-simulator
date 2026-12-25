#pragma once
#include <string>

// Why an instruction could not complete
enum class Trap {
	NONE,
	ILLEGAL_INSTRUCTION,
	FETCH_OUTSIDE_MEMORY,
	MISALIGNED_JUMP,
	MISALIGNED_ACCESS,
	ACCESS_OUTSIDE_MEMORY,
	UNKNOWN_SYSTEM_CALL
};

std::string describe(Trap trap);
