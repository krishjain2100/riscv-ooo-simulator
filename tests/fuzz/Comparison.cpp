#include "fuzz/Comparison.h"
#include <numeric>

SimulatorRun::SimulatorRun(
	const Program &program, const ProcessorConfig &config, const TraceOptions &trace, int max_cycles)
	: cpu_(config, trace, output_) {
	cpu_.load(program);
	bool running = true;
	while (running && cpu_.stats().cycles < max_cycles) {
		running = cpu_.step();
		if (cpu_.stats().counter_reads > (int)clock_.size()) clock_.push_back(cpu_.stats().cycles);
	}
}

static bool sameRegisters(const Processor &cpu, const Reference &reference) {
	for (int i = 0; i < 32; i++) {
		if ((uint32_t)cpu.registers()[i] != reference.x[i]) return false;
		if ((uint32_t)cpu.registers()[FIRST_FLOAT_REGISTER + i] != reference.f[i]) return false;
	}
	return cpu.fcsr() == (reference.frm << 5 | reference.fflags);
}

static bool sameOutcome(const Outcome &outcome, const Reference &reference) {
	switch (reference.end) {
		case Reference::End::STOPPED: return outcome.status == Status::STOPPED;
		case Reference::End::EXITED:
			return outcome.status == Status::EXITED && outcome.exit_code == reference.exit_code;
		case Reference::End::TRAPPED:
			return outcome.status == Status::TRAPPED && outcome.trapped.pc == reference.pc;
		default: return false;
	}
}

bool sameResult(const SimulatorRun &run, const Reference &reference) {
	const Processor &cpu = run.cpu();
	return sameOutcome(cpu.outcome(), reference) && sameRegisters(cpu, reference)
		&& cpu.stats().committed == reference.executed && run.output() == reference.output
		&& cpu.memory().contents() == reference.memory;
}

int mispredictions(const Stats &stats) {
	return stats.branches - stats.branches_predicted + stats.indirect_jumps - stats.indirect_jumps_predicted;
}

bool statsAddUp(const Stats &stats, int width) {
	const int stalls = std::accumulate(stats.stations_full.begin(), stats.stations_full.end(),
		stats.no_instruction + stats.rob_full + stats.lsq_full + stats.no_checkpoint);
	return stats.issued + stalls == stats.cycles * width
		&& stats.issued == stats.committed + stats.squashed
		// More, because a wrong-path branch can be mispredicted too, and never commits
		&& stats.flushes > mispredictions(stats);
}
