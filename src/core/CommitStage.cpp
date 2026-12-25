#include "core/CommitStage.h"
#include "core/SystemCalls.h"
#include "isa/OpInfo.h"

void CommitStage::run() {
	for (int count = 0; count < core_.config.width; count++) {
		if (!commitNext()) return;
	}
}

// Returns false if nothing more can commit in this cycle
bool CommitStage::commitNext() {
	if (core_.rob.empty()) return false;
	const int rob_tag = core_.rob.tagAt(0);
	ROBEntry &entry = core_.rob[rob_tag];
	const Instruction inst = entry.inst;
	if (entry.busy) return false;
	if (entry.trap != Trap::NONE) {
		raise(entry.trap);
		return false;
	}
	if (mustWaitForStores(inst.op)) {
		core_.stats.store_buffer_full++;
		return false;
	}

	if (inst.op == OpCode::ECALL) systemCall();
	if (outcome_.status == Status::TRAPPED) return false;
	if (accessesCsr(inst.op)) {
		uint32_t operand = inst.src1 >= 0 ? core_.registers[inst.src1] : inst.imm;
		entry.value = core_.control.access(inst, operand, core_.stats);
	}
	core_.stats.committed++;
	core_.tracer.committed(entry.trace_id, rob_tag);
	writeResults(rob_tag);
	core_.rob.popOldest();

	if (inst.op != OpCode::EBREAK && !isSerializing(inst.op)) return true;
	finishAlone(inst);
	return false;
}

bool CommitStage::mustWaitForStores(OpCode op) const {
	// A system call must see everything that was stored before it
	if (op == OpCode::ECALL) return !core_.lsq.storeBufferEmpty();
	return isStore(op) && core_.lsq.storeBufferFull();
}

void CommitStage::systemCall() {
	core_.stats.system_calls++;
	const SystemCallResult result = runSystemCall(core_.registers, core_.memory, output_);
	switch (result.kind) {
		case SystemCallResult::Kind::RETURNED: core_.registers[RESULT_REGISTER] = result.value; break;
		case SystemCallResult::Kind::EXITED:
			outcome_.status = Status::EXITED;
			outcome_.exit_code = result.value;
			break;
		case SystemCallResult::Kind::UNKNOWN: raise(Trap::UNKNOWN_SYSTEM_CALL); break;
	}
}

void CommitStage::writeResults(int rob_tag) {
	const ROBEntry &entry = core_.rob[rob_tag];
	const Instruction &inst = entry.inst;
	core_.control.addFloatFlags(entry.float_flags);
	if (isBranch(inst.op) || isJump(inst.op)) {
		core_.front_end.train(inst, entry.actual_pc, entry.predicted_pc == entry.actual_pc);
	}
	if (inst.dest > 0) {
		core_.registers[inst.dest] = entry.value;
		core_.register_map.committed(inst.dest, rob_tag);
	}
	if (isStore(inst.op)) core_.lsq.commitStore(entry.store);
}

// After an instruction that nothing can run alongside. Whatever was fetched after it is discarded.
void CommitStage::finishAlone(const Instruction &inst) {
	core_.squashAll();
	if (inst.op == OpCode::EBREAK) outcome_.status = Status::STOPPED;
	else core_.front_end.redirect(inst.pc + 4);
}

// Ends the program because of the oldest instruction
void CommitStage::raise(Trap trap) {
	const ROBEntry &oldest = core_.rob[core_.rob.tagAt(0)];
	const int trace_id = oldest.trace_id;
	outcome_.status = Status::TRAPPED;
	outcome_.trap = trap;
	outcome_.trapped = oldest.inst;
	core_.squashAll();
	core_.tracer.trapped(trace_id);
}
