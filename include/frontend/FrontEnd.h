#pragma once
#include <cstdint>
#include <deque>
#include "common/ProcessorConfig.h"
#include "common/Stats.h"
#include "common/Trap.h"
#include "frontend/BranchPredictor.h"
#include "isa/Instruction.h"
#include "memory/MemorySystem.h"
#include "trace/Tracer.h"

// An instruction between fetch and decode
struct FetchedInstruction {
	Instruction inst;
	Trap trap = Trap::NONE;
	bool in_btb = false;      // fetch knew that this was a branch
	bool checked = false;     // decode has checked where fetch went next
	uint32_t next_pc = 0;     // which is here
	ReturnStack return_stack; // as it was then. Only kept if fetch might be sent back to here
	int trace_id = -1;
};

// Fetches along the predicted path, and holds what was fetched until decode takes it
class FrontEnd {
public:
	FrontEnd(const ProcessorConfig &config, MemorySystem &memory, Stats &stats, Tracer &tracer);

	void startAt(uint32_t pc);
	void startCycle();
	void fetch(int rounding_mode); // the mode that instructions with ROUND_DYNAMIC will use

	void checkTargets(); // decode's first look at what was fetched, which can redirect fetch
	const FetchedInstruction *next() const { return queue_.empty() ? nullptr : &queue_.front(); }
	void pop() { queue_.pop_front(); }

	void discardFetched();
	void redirect(uint32_t pc); // takes effect in the next cycle
	void restoreReturnStack(const ReturnStack &saved) { predictor_.restoreReturnStack(saved); }

	// Called when a branch or jump commits, so that ones on a wrong path never affect the predictor
	void train(const Instruction &inst, uint32_t next_pc, bool was_correct);

private:
	const int width_;
	const uint32_t line_size_;
	MemorySystem &memory_;
	Stats &stats_;
	Tracer &tracer_;
	BranchPredictor predictor_;

	uint32_t next_pc_ = 0;
	bool redirected_ = false;              // in this cycle
	bool stopped_ = false;                 // nothing after this can run, until fetch is redirected
	bool missed_ = false;                  // waiting for the line that holds next_pc_
	std::deque<FetchedInstruction> queue_; // oldest first, and at most one cycle's worth

	bool isFull() const { return (int)queue_.size() >= width_; }
	Trap trapAt(uint32_t pc) const;
	bool lineIsReady();
	FetchedInstruction fetchOne(uint32_t pc, int rounding_mode);
	bool continuesCorrectly(FetchedInstruction &fetched, bool is_newest);
	void discardAfter(size_t kept);
};
