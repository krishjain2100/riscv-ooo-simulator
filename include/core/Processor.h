#pragma once
#include <cstdint>
#include <ostream>
#include <vector>
#include "common/ProcessorConfig.h"
#include "core/CommitStage.h"
#include "core/Core.h"
#include "core/DecodeStage.h"
#include "core/ExecuteStage.h"
#include "program/Program.h"

class Processor {
public:
	// The program's own output goes to `output`
	Processor(const ProcessorConfig &config, const TraceOptions &trace, std::ostream &output);

	void load(const Program &program); // throws std::runtime_error if it does not fit in memory
	bool step();                       // runs one cycle, and returns false once the program has ended

	const Outcome &outcome() const { return commit_.outcome(); }
	const std::vector<int32_t> &registers() const { return core_.registers; } // x0 to x31, then f0 to f31
	uint32_t fcsr() const { return core_.control.fcsr(); }
	const MemorySystem &memory() const { return core_.memory; }
	const Stats &stats() const { return core_.stats; }
	const std::vector<TimelineEntry> &timeline() const { return core_.tracer.timeline(); }

	// Once the program has ended nothing more is fetched, but its stores still have to be written
	bool hasEnded() const;

private:
	Core core_;
	CommitStage commit_;
	ExecuteStage execute_;
	DecodeStage decode_;
};
