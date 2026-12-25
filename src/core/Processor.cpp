#include "core/Processor.h"

Processor::Processor(const ProcessorConfig &config, const TraceOptions &trace, std::ostream &output)
	: core_(config, trace), commit_(core_, output), execute_(core_), decode_(core_) {}

void Processor::load(const Program &program) {
	core_.memory.load(program);
	core_.front_end.startAt(program.entry);
}

// The stages run from last to first, so that each one sees the others as they were in the last cycle
bool Processor::step() {
	if (hasEnded()) return false;
	core_.stats.cycles++;
	core_.tracer.startCycle(core_.stats.cycles);
	core_.front_end.startCycle();
	decode_.startCycle();

	commit_.run();
	execute_.run();
	decode_.run();
	if (outcome().status == Status::RUNNING) core_.front_end.fetch(core_.control.roundingMode());
	return !hasEnded();
}

bool Processor::hasEnded() const {
	return outcome().status != Status::RUNNING && core_.lsq.storeBufferEmpty();
}
