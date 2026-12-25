#include "common/Trap.h"

std::string describe(Trap trap) {
	switch (trap) {
		case Trap::NONE: return "none";
		case Trap::ILLEGAL_INSTRUCTION: return "illegal instruction";
		case Trap::FETCH_OUTSIDE_MEMORY: return "instruction outside memory";
		case Trap::MISALIGNED_JUMP: return "jump to a misaligned address";
		case Trap::MISALIGNED_ACCESS: return "misaligned load or store";
		case Trap::ACCESS_OUTSIDE_MEMORY: return "load or store outside memory";
		case Trap::UNKNOWN_SYSTEM_CALL: return "unknown system call";
	}
	return "";
}
