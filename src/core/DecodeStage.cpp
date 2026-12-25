#include "core/DecodeStage.h"
#include "isa/IntegerAlu.h"
#include "isa/OpInfo.h"

static UnitType unitNeededBy(const FetchedInstruction &fetched) {
	return fetched.trap == Trap::NONE ? unitFor(fetched.inst.op) : UnitType::NONE;
}

void DecodeStage::startCycle() {
	free_.rob = core_.rob.freeSpace();
	free_.lsq = core_.lsq.freeSpace();
	free_.checkpoints = core_.config.checkpoints - core_.register_map.checkpoints();
	for (const auto &[type, unit] : core_.units) free_.stations[(int)type] = unit.freeSpace();
}

void DecodeStage::run() {
	core_.front_end.checkTargets();
	for (int decoded = 0; decoded < core_.config.width; decoded++) {
		if (int *stall = findStall()) {
			*stall += core_.config.width - decoded;
			return;
		}
		issue(*core_.front_end.next());
		core_.front_end.pop();
	}
}

// Returns the counter of what keeps the next instruction from being decoded, or null if nothing does
int *DecodeStage::findStall() {
	Stats &stats = core_.stats;
	const FetchedInstruction *next = core_.front_end.next();
	if (next == nullptr) return &stats.no_instruction;
	if (free_.rob == 0) return &stats.rob_full;

	const UnitType unit = unitNeededBy(*next);
	if (unit == UnitType::NONE) return nullptr;
	if (unit == UnitType::LOADSTORE) return free_.lsq == 0 ? &stats.lsq_full : nullptr;
	if (free_.stations[(int)unit] == 0) return &stats.stations_full[(int)unit];
	if (unit == UnitType::BRANCH && free_.checkpoints == 0) return &stats.no_checkpoint;
	return nullptr;
}

static ROBEntry robEntryFor(const FetchedInstruction &fetched) {
	const Instruction &inst = fetched.inst;
	ROBEntry entry;
	entry.inst = inst;
	entry.busy = unitNeededBy(fetched) != UnitType::NONE;
	entry.trap = fetched.trap;
	entry.predicted_pc = fetched.next_pc;
	entry.trace_id = fetched.trace_id;
	if (fetched.trap == Trap::NONE && inst.op == OpCode::ILLEGAL) entry.trap = Trap::ILLEGAL_INSTRUCTION;
	if (isJump(inst.op)) { // the return address is already known
		entry.value = calculateInteger(inst, 0, 0);
		entry.value_ready = true;
	}
	if (inst.op == OpCode::JAL) {
		entry.actual_pc = nextPc(inst, 0, 0);
		if (entry.actual_pc % 4 != 0) entry.trap = Trap::MISALIGNED_JUMP;
	}
	return entry;
}

void DecodeStage::issue(const FetchedInstruction &fetched) {
	const Instruction &inst = fetched.inst;
	const UnitType unit = unitNeededBy(fetched);
	const int rob_tag = core_.rob.push(robEntryFor(fetched));
	free_.rob--;
	if (unit != UnitType::NONE) sendToUnit(inst, unit, rob_tag);
	core_.stats.issued++;
	core_.tracer.decoded(fetched.trace_id, inst, rob_tag);

	if (inst.dest > 0) core_.register_map.rename(inst.dest, rob_tag);
	if (unit == UnitType::BRANCH) {
		core_.register_map.saveCheckpoint(rob_tag, fetched.return_stack);
		free_.checkpoints--;
	}
}

void DecodeStage::sendToUnit(const Instruction &inst, UnitType unit, int rob_tag) {
	RSEntry entry;
	entry.inst = inst;
	if (inst.rounding == ROUND_DYNAMIC) entry.inst.rounding = core_.control.roundingMode();
	entry.operands = {readOperand(inst.src1), readOperand(inst.src2), readOperand(inst.src3)};
	entry.order = core_.stats.issued;
	entry.rob_tag = rob_tag;
	entry.valid = true;
	if (unit == UnitType::LOADSTORE) {
		core_.lsq.insert(entry);
		free_.lsq--;
	} else {
		core_.units[unit].insert(entry);
		free_.stations[(int)unit]--;
	}
}

// Gets a register's newest value, or the tag of the instruction that will produce it
Operand DecodeStage::readOperand(int reg) const {
	if (reg < 0) return {};
	const int writer = core_.register_map.writerOf(reg);
	if (writer == NO_TAG) return {NO_TAG, core_.registers[reg]};
	const ROBEntry &entry = core_.rob[writer];
	return entry.value_ready ? Operand{NO_TAG, entry.value} : Operand{writer, 0};
}
