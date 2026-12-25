#include "frontend/BranchPredictor.h"
#include <algorithm>
#include "isa/OpInfo.h"

BranchPredictor::BranchPredictor(const ProcessorConfig &config)
	: counters_(config.predictor_size, 0), targets_(config.btb_size), return_stack_(config.ras_size) {}

// By convention x1 holds the return address
BranchPredictor::Kind BranchPredictor::kindOf(const Instruction &inst) {
	if (isBranch(inst.op)) return Kind::BRANCH;
	if (!isJump(inst.op)) return Kind::NONE;
	if (inst.dest == 1) return Kind::CALL;
	if (inst.op == OpCode::JALR && inst.src1 == 1) return Kind::RETURN;
	return Kind::JUMP;
}

bool BranchPredictor::hasTarget(uint32_t pc) const {
	const Target &entry = targetFor(pc);
	return entry.kind != Kind::NONE && entry.pc == pc;
}

uint32_t BranchPredictor::follow(Kind kind, uint32_t pc, uint32_t target) {
	switch (kind) {
		case Kind::NONE: return pc + 4;
		case Kind::BRANCH: return counterFor(pc) >= 2 ? pc + 4 : target;
		case Kind::JUMP: return target;
		case Kind::CALL: return_stack_.push(pc + 4); return target;
		case Kind::RETURN: return return_stack_.empty() ? target : return_stack_.pop();
	}
	return pc + 4;
}

uint32_t BranchPredictor::predictFetch(uint32_t pc) {
	if (!hasTarget(pc)) return pc + 4;
	const Target &entry = targetFor(pc);
	return follow(entry.kind, pc, entry.target);
}

uint32_t BranchPredictor::predictDecode(const Instruction &inst) {
	// The target of an indirect jump is not in the instruction, so there is nothing better to guess
	uint32_t target = inst.op == OpCode::JALR ? inst.pc + 4 : inst.pc + inst.imm;
	return follow(kindOf(inst), inst.pc, target);
}

void BranchPredictor::update(const Instruction &inst, uint32_t next_pc) {
	Kind kind = kindOf(inst);
	bool taken = next_pc != inst.pc + 4;
	if (kind == Kind::BRANCH) {
		int &counter = counterFor(inst.pc);
		counter = taken ? std::max(counter - 1, 0) : std::min(counter + 1, 3);
	}
	if (taken || kind != Kind::BRANCH) targetFor(inst.pc) = {kind, inst.pc, next_pc};
}
