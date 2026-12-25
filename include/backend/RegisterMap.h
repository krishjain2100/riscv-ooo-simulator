#pragma once
#include <vector>
#include "backend/RSEntry.h"
#include "frontend/ReturnStack.h"
#include "isa/Instruction.h"

// Which instruction in the reorder buffer will write each register last. Each unresolved branch
// has a checkpoint: the map and the return stack as they were after it was decoded.
class RegisterMap {
public:
	int writerOf(int reg) const { return writers_[reg]; } // NO_TAG if the register file is up to date
	void rename(int reg, int rob_tag) { writers_[reg] = rob_tag; }
	void committed(int reg, int rob_tag); // the register file now has this instruction's result
	void clear();

	int checkpoints() const { return (int)checkpoints_.size(); }
	void saveCheckpoint(int rob_tag, const ReturnStack &return_stack);
	void dropCheckpoint(int rob_tag);
	ReturnStack restoreCheckpoint(int rob_tag); // also drops it, and the ones of younger branches

private:
	struct Checkpoint {
		int rob_tag;
		std::vector<int> writers;
		ReturnStack return_stack;
	};

	std::vector<int> writers_ = std::vector<int>(REGISTER_COUNT, NO_TAG);
	std::vector<Checkpoint> checkpoints_; // oldest first

	std::vector<Checkpoint>::iterator find(int rob_tag);
};
