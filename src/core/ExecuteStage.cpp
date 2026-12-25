#include "core/ExecuteStage.h"
#include "isa/IntegerAlu.h"

void ExecuteStage::run() {
	core_.units.dispatch();
	core_.lsq.dispatch();
	if (core_.tracer.enabled()) traceStages();

	core_.lsq.finishAddress();
	core_.memory.tick();
	core_.lsq.accessCache();

	broadcastResults();
	resolveBranch();

	core_.units.advance();
	core_.lsq.advance();
}

void ExecuteStage::traceStages() {
	auto trace = [&](int rob_tag, char stage) {
		core_.tracer.executing(core_.rob[rob_tag].trace_id, rob_tag, stage);
	};
	for (const auto &[type, unit] : core_.units) unit.forEachStage(trace);
	core_.lsq.forEachStage(trace);
}

void ExecuteStage::broadcastResults() {
	for (auto &[type, unit] : core_.units) {
		if (type == UnitType::BRANCH) continue; // has no results
		for (int copy = 0; copy < unit.copies(); copy++) {
			if (unit.finished(copy) == nullptr) continue;
			core_.bus.request(unit.result(copy), [&unit = unit, copy] { unit.release(copy); });
		}
	}
	core_.lsq.requestBus(core_.bus);

	for (const Result &result : core_.bus.grant(core_.rob)) {
		core_.tracer.broadcast(result.rob_tag, result.value);
		core_.units.receive(result);
		core_.lsq.receive(result);
		core_.rob.complete(result);
	}
}

// Checks the branch or indirect jump that has just executed, if there is one. If it was
// mispredicted, discards everything younger than it and refetches.
void ExecuteStage::resolveBranch() {
	ExecutionUnit &unit = core_.units[UnitType::BRANCH];
	const RSEntry *executed = unit.finished(0);
	if (executed == nullptr) return;

	// It has no result to broadcast, so it goes to the ROB without using the bus
	const int rob_tag = executed->rob_tag;
	ROBEntry &branch = core_.rob[rob_tag];
	branch.actual_pc = nextPc(executed->inst, executed->operands[0].value, executed->operands[1].value);
	branch.busy = false;
	if (branch.actual_pc % 4 != 0) branch.trap = Trap::MISALIGNED_JUMP;
	unit.release(0);

	if (branch.predicted_pc == branch.actual_pc || branch.trap != Trap::NONE) {
		core_.register_map.dropCheckpoint(rob_tag);
		return;
	}
	core_.squashYoungerThan(rob_tag);
	core_.front_end.redirect(branch.actual_pc);
}
