#include "fuzz/TimelineChecker.h"
#include <algorithm>
#include "isa/OpInfo.h"

// One instruction's timeline. The positions are indexes into its stages, or NONE.
struct TimelineChecker::Row {
	static constexpr size_t NONE = std::string::npos;

	explicit Row(const TimelineEntry &entry)
		: entry(entry), inst(entry.inst), unit(unitFor(inst.op)), decode(entry.stages.find('D')),
		  first(entry.stages.find_first_of("EAMmSW")), last(entry.stages.find_last_of("EAMmSW")),
		  end(entry.stages.size() - 1), outcome(entry.stages.back()) {}

	const TimelineEntry &entry;
	const Instruction &inst;
	const UnitType unit;
	const size_t decode;
	const size_t first, last; // of execution
	const size_t end;
	const char outcome;

	int count(char stage) const { return (int)std::count(entry.stages.begin(), entry.stages.end(), stage); }
	int cycleOf(size_t index) const { return entry.fetched + (int)index; }
	bool failedLoad() const { return isLoad(inst.op) && outcome == '!'; }
};

static const UnitConfig *findUnit(UnitType unit, const ProcessorConfig &config) {
	switch (unit) {
		case UnitType::ADDER: return &config.adder;
		case UnitType::MULTIPLIER: return &config.multiplier;
		case UnitType::DIVIDER: return &config.divider;
		case UnitType::BRANCH: return &config.branch;
		case UnitType::LOGIC: return &config.logic;
		case UnitType::FP_ADDER: return &config.fp_adder;
		case UnitType::FP_MULTIPLIER: return &config.fp_multiplier;
		case UnitType::FP_DIVIDER: return &config.fp_divider;
		case UnitType::LOADSTORE:
		case UnitType::NONE: break;
	}
	return nullptr;
}

bool TimelineChecker::isLegal(const Processor &cpu) {
	for (const TimelineEntry &entry : cpu.timeline()) {
		if (!instructionIsLegal(Row(entry))) return false;
	}
	return decoded_ == cpu.stats().issued && committed_ == cpu.stats().committed
		&& trapped_ == (cpu.outcome().status == Status::TRAPPED);
}

bool TimelineChecker::instructionIsLegal(const Row &row) {
	if (!fetchIsLegal(row) || !decodeIsLegal(row) || !executionIsLegal(row) || !checkpointIsLegal(row))
		return false;
	if (row.outcome == 'x') return true;
	return commitIsLegal(row) && latencyIsExact(row) && resultIsLegal(row);
}

// Instructions are fetched, decoded and committed in program order, and each cycle has a limit
bool TimelineChecker::fetchIsLegal(const Row &row) {
	const TimelineEntry *previous = std::exchange(last_fetched_, &row.entry);
	const int cycle = row.entry.fetched;
	if (row.entry.stages[0] != 'F' || row.count('F') != 1 || !fetches_.use(cycle, config_.width))
		return false;
	if (row.count('C') + row.count('x') + row.count('!') != 1) return false;
	if (std::string("Cx!").find(row.outcome) == std::string::npos) return false;
	if (previous == nullptr || cycle > previous->fetched) return true;
	if (cycle < previous->fetched) return false;

	// Those fetched together must be next to each other in a cache line
	const uint32_t pc = row.inst.pc, line_size = config_.line_size;
	return pc == previous->inst.pc + 4 && pc / line_size == previous->inst.pc / line_size;
}

bool TimelineChecker::decodeIsLegal(const Row &row) {
	if (row.decode == Row::NONE) return true;
	const int cycle = row.cycleOf(row.decode);
	const bool in_order = cycle >= last_decode_;
	last_decode_ = cycle;
	decoded_++;
	return in_order && row.count('D') == 1 && decodes_.use(cycle, config_.width);
}

bool TimelineChecker::executionIsLegal(const Row &row) {
	if (row.first == Row::NONE) return true;
	const int start = row.cycleOf(row.first);
	if (row.decode == Row::NONE || row.first <= row.decode) return false;

	// Operands must have been known before the instruction started
	for (int src : {row.inst.src1, row.inst.src2, row.inst.src3}) {
		if (row.outcome != 'x' && src > 0 && start <= ready_[src]) return false;
	}
	// Each copy of a unit starts one instruction per cycle
	const UnitConfig *unit = findUnit(row.unit, config_);
	if (!started_[row.unit].use(start, unit ? unit->copies : 1)) return false;
	// The dividers hold one instruction at a time
	if (row.unit == UnitType::DIVIDER || row.unit == UnitType::FP_DIVIDER) {
		for (size_t i = row.first; i <= row.last; i++) {
			if (!dividing_[row.unit].use(row.cycleOf(i), 1)) return false;
		}
	}
	const size_t cache_access = row.entry.stages.find('M');
	return cache_access == Row::NONE || loads_started_.use(row.cycleOf(cache_access), 1);
}

// A branch keeps its checkpoint from decode until it has executed, or is discarded
bool TimelineChecker::checkpointIsLegal(const Row &row) {
	if (row.unit != UnitType::BRANCH || row.decode == Row::NONE) return true;
	const size_t end = row.count('E') == config_.branch.latency ? row.last : row.end;
	for (size_t i = row.decode; i <= end; i++) {
		if (!checkpoints_.use(row.cycleOf(i), config_.checkpoints)) return false;
	}
	return true;
}

bool TimelineChecker::commitIsLegal(const Row &row) {
	const int cycle = row.cycleOf(row.end);
	const bool in_order = cycle >= last_commit_;
	last_commit_ = cycle;
	(row.outcome == 'C' ? committed_ : trapped_)++;
	return in_order && row.decode != Row::NONE && commits_.use(cycle, config_.width);
}

// Each unit takes exactly its latency, not counting cycles in which it was held up
bool TimelineChecker::latencyIsExact(const Row &row) const {
	const int execute = row.count('E'), address = row.count('A'), forward = row.count('S');
	const int cache = row.count('M'), miss = row.count('m');
	if (isStore(row.inst.op) || row.failedLoad()) {
		return address == 1 && execute + cache + miss + forward + row.count('W') == 0;
	}
	if (isLoad(row.inst.op)) {
		const bool from_memory = cache == config_.hit_latency && forward == 0;
		const bool from_store = cache + miss == 0 && forward == 1;
		return address == 1 && execute == 0 && (from_memory || from_store);
	}
	const UnitConfig *unit = findUnit(row.unit, config_);
	return execute == (unit ? unit->latency : 0);
}

bool TimelineChecker::resultIsLegal(const Row &row) {
	const int dest = row.inst.dest;
	if (dest < 0 || row.failedLoad()) return true;

	const bool on_bus = !accessesCsr(row.inst.op) && !isJump(row.inst.op);
	const size_t known = on_bus ? row.last   // results leave their unit on the bus
		: isJump(row.inst.op)   ? row.decode // return addresses are known at decode
								: row.end;   // control registers are read at commit
	const int cycle = row.cycleOf(known);
	if (dest > 0) ready_[dest] = cycle;
	return !on_bus || results_.use(cycle, config_.cdb_width);
}
