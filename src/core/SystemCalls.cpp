#include "core/SystemCalls.h"

// Linux's numbers
constexpr int WRITE = 64, EXIT = 93, EXIT_GROUP = 94;

// The registers that hold the call's number and arguments
constexpr int A0 = 10, A1 = 11, A2 = 12, A7 = 17;

SystemCallResult runSystemCall(
	const std::vector<int32_t> &registers, const MemorySystem &memory, std::ostream &output) {
	using Kind = SystemCallResult::Kind;
	const int number = registers[A7];
	if (number == EXIT || number == EXIT_GROUP) return {Kind::EXITED, registers[A0]};

	const uint32_t address = (uint32_t)registers[A1], count = (uint32_t)registers[A2];
	const bool in_memory = address <= memory.size() && count <= memory.size() - address;
	if (number != WRITE || !in_memory) return {Kind::UNKNOWN};
	for (uint32_t i = 0; i < count; i++) output << (char)memory.byteAt(address + i);
	return {Kind::RETURNED, (int32_t)count};
}
