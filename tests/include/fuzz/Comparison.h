#pragma once
#include <sstream>
#include <vector>
#include "common/ProcessorConfig.h"
#include "core/Processor.h"
#include "fuzz/Reference.h"
#include "program/Program.h"

// Runs the simulator until the program ends or the limit
class SimulatorRun {
public:
	SimulatorRun(
		const Program &program, const ProcessorConfig &config, const TraceOptions &trace, int max_cycles);

	const Processor &cpu() const { return cpu_; }
	const std::vector<int> &clock() const { return clock_; } // the cycle of each counter read
	std::string output() const { return output_.str(); }

private:
	std::ostringstream output_;
	Processor cpu_;
	std::vector<int> clock_;
};

bool sameResult(const SimulatorRun &run, const Reference &reference); // exactly
bool statsAddUp(const Stats &stats, int width);                       // the processor's width
int mispredictions(const Stats &stats);
