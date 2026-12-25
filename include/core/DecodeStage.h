#pragma once
#include <array>
#include "core/Core.h"

// Renames the registers of fetched instructions, and sends them to the back end in program order
class DecodeStage {
public:
	explicit DecodeStage(Core &core) : core_(core) {}
	void startCycle();
	void run();

private:
	// Decode only uses space that was free when the cycle began
	struct FreeSpace {
		int rob = 0;
		int lsq = 0;
		int checkpoints = 0;
		std::array<int, UNIT_TYPE_COUNT> stations = {}; // by UnitType
	};

	Core &core_;
	FreeSpace free_;

	int *findStall();
	void issue(const FetchedInstruction &fetched);
	void sendToUnit(const Instruction &inst, UnitType unit, int rob_tag);
	Operand readOperand(int reg) const;
};
