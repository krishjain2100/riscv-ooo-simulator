#include "frontend/FrontEnd.h"
#include "isa/Encoding.h"
#include "isa/OpInfo.h"

FrontEnd::FrontEnd(const ProcessorConfig &config, MemorySystem &memory, Stats &stats, Tracer &tracer)
	: width_(config.width), line_size_(config.line_size), memory_(memory), stats_(stats), tracer_(tracer),
	  predictor_(config) {}

void FrontEnd::startAt(uint32_t pc) {
	next_pc_ = pc;
}

void FrontEnd::startCycle() {
	redirected_ = false;
}

// Fetches instructions that follow each other in one cache line, up to a branch predicted to be taken
void FrontEnd::fetch(int rounding_mode) {
	if (isFull() || redirected_ || stopped_) return;
	if (trapAt(next_pc_) == Trap::NONE && !lineIsReady()) return;

	const uint32_t line = next_pc_ / line_size_;
	uint32_t pc;
	do {
		pc = next_pc_;
		queue_.push_back(fetchOne(pc, rounding_mode));
	} while (!isFull() && !stopped_ && next_pc_ == pc + 4 && next_pc_ / line_size_ == line);
}

Trap FrontEnd::trapAt(uint32_t pc) const {
	if (pc % 4 != 0) return Trap::MISALIGNED_JUMP; // the jump itself raises this first
	return pc > memory_.size() - 4 ? Trap::FETCH_OUTSIDE_MEMORY : Trap::NONE;
}

// Asks for the line if the next instruction is not in the cache
bool FrontEnd::lineIsReady() {
	bool hit = memory_.icache().contains(next_pc_);
	if (!missed_) {
		stats_.icache_lookups++;
		if (!hit) stats_.icache_misses++;
	}
	missed_ = !hit;
	if (!hit) {
		stats_.icache_wait++;
		memory_.icache().request(next_pc_);
	}
	return hit;
}

FetchedInstruction FrontEnd::fetchOne(uint32_t pc, int rounding_mode) {
	FetchedInstruction fetched;
	fetched.inst.pc = pc;
	fetched.trap = trapAt(pc);
	if (fetched.trap != Trap::NONE) {
		stopped_ = true;
	} else {
		fetched.inst = decode(memory_.icache().read(pc, 4), pc);
		// Nothing is fetched after a write to frm until it is done, so the mode is already known
		if (fetched.inst.rounding == ROUND_DYNAMIC && rounding_mode > ROUND_AWAY) {
			fetched.inst = Instruction();
			fetched.inst.pc = pc;
		}
		fetched.in_btb = predictor_.hasTarget(pc);
		next_pc_ = predictor_.predictFetch(pc);
	}
	fetched.next_pc = next_pc_;
	UnitType unit = unitFor(fetched.inst.op);
	if (unit == UnitType::BRANCH || unit == UnitType::NONE) fetched.return_stack = predictor_.returnStack();
	fetched.trace_id = tracer_.fetched(fetched.inst);
	return fetched;
}

void FrontEnd::checkTargets() {
	for (size_t i = 0; i < queue_.size(); i++) {
		if (queue_[i].checked) continue;
		queue_[i].checked = true;
		if (!continuesCorrectly(queue_[i], i + 1 == queue_.size())) {
			discardAfter(i + 1);
			return;
		}
	}
}

// Whether what was fetched after this instruction should be kept. If not, stops or redirects fetch.
//
// Fetch only follows branches that are in the BTB. For the others, the target is first known here,
// so following them costs the cycle that fetch spent on the wrong instructions.
bool FrontEnd::continuesCorrectly(FetchedInstruction &fetched, bool is_newest) {
	const OpCode op = fetched.inst.op;
	if (fetched.trap != Trap::NONE || op == OpCode::ILLEGAL || op == OpCode::EBREAK || isSerializing(op)) {
		predictor_.restoreReturnStack(fetched.return_stack);
		stopped_ = true;
		return false;
	}
	if (fetched.in_btb || !(isBranch(op) || isJump(op))) return true;

	// Go back to when this was fetched, because later calls and returns have changed the stack
	const ReturnStack latest = predictor_.returnStack();
	predictor_.restoreReturnStack(fetched.return_stack);
	const uint32_t predicted = predictor_.predictDecode(fetched.inst);
	fetched.return_stack = predictor_.returnStack();
	if (predicted == fetched.next_pc) {
		if (!is_newest) predictor_.restoreReturnStack(latest);
		return true;
	}
	fetched.next_pc = predicted;
	redirect(predicted);
	stats_.decode_redirects++;
	return false;
}

void FrontEnd::discardFetched() {
	discardAfter(0);
}

// Keeps only the oldest `kept` instructions
void FrontEnd::discardAfter(size_t kept) {
	while (queue_.size() > kept) {
		tracer_.squashed(queue_.back().trace_id);
		queue_.pop_back();
	}
}

void FrontEnd::redirect(uint32_t pc) {
	next_pc_ = pc;
	redirected_ = true;
	stopped_ = false;
	missed_ = false;
}

void FrontEnd::train(const Instruction &inst, uint32_t next_pc, bool was_correct) {
	if (isBranch(inst.op)) {
		stats_.branches++;
		stats_.branches_predicted += was_correct;
	} else if (inst.op == OpCode::JALR) {
		stats_.indirect_jumps++;
		stats_.indirect_jumps_predicted += was_correct;
	}
	predictor_.update(inst, next_pc);
}
