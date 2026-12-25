#pragma once
#include <cstdint>
#include <vector>
#include "common/ProcessorConfig.h"
#include "frontend/ReturnStack.h"
#include "isa/Instruction.h"

// Direction: a table of 2-bit counters, indexed by PC. Branches can share a counter.
// Target: a direct-mapped branch target buffer (BTB) of branches and jumps that were taken before.
// It is what lets fetch follow one before decode has seen the instruction.
class BranchPredictor {
public:
	explicit BranchPredictor(const ProcessorConfig &config);

	bool hasTarget(uint32_t pc) const; // is this instruction in the BTB?

	// These return the next PC, and update the return stack as if the instruction had run
	uint32_t predictFetch(uint32_t pc);              // knowing only its address
	uint32_t predictDecode(const Instruction &inst); // for an instruction the BTB missed

	void update(const Instruction &inst, uint32_t next_pc); // at commit

	const ReturnStack &returnStack() const { return return_stack_; }
	void restoreReturnStack(const ReturnStack &saved) { return_stack_ = saved; }

private:
	enum class Kind { NONE, BRANCH, JUMP, CALL, RETURN };
	struct Target {
		Kind kind = Kind::NONE;
		uint32_t pc = 0;
		uint32_t target = 0;
	};

	std::vector<int> counters_; // 0-1 predict taken, 2-3 predict not taken
	std::vector<Target> targets_;
	ReturnStack return_stack_;

	static Kind kindOf(const Instruction &inst);
	int &counterFor(uint32_t pc) { return counters_[pc / 4 % counters_.size()]; }
	Target &targetFor(uint32_t pc) { return targets_[pc / 4 % targets_.size()]; }
	const Target &targetFor(uint32_t pc) const { return targets_[pc / 4 % targets_.size()]; }
	uint32_t follow(Kind kind, uint32_t pc, uint32_t target);
};
