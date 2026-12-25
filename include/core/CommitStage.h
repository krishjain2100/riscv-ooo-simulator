#pragma once
#include <ostream>
#include "common/Trap.h"
#include "core/Core.h"

enum class Status {
	RUNNING,
	STOPPED, // by ebreak, which the assembler puts at the end of a program
	EXITED,  // by the exit system call
	TRAPPED  // by an instruction that could not complete
};

// How the program ended
struct Outcome {
	Status status = Status::RUNNING;
	int exit_code = 0;
	Trap trap = Trap::NONE;
	Instruction trapped; // the instruction that raised it
};

// Makes the results of instructions permanent, in program order. This is where a program ends.
class CommitStage {
public:
	CommitStage(Core &core, std::ostream &output) : core_(core), output_(output) {}
	void run();
	const Outcome &outcome() const { return outcome_; }

private:
	Core &core_;
	std::ostream &output_;
	Outcome outcome_;

	bool commitNext();
	bool mustWaitForStores(OpCode op) const;
	void systemCall();
	void writeResults(int rob_tag);
	void finishAlone(const Instruction &inst);
	void raise(Trap trap);
};
