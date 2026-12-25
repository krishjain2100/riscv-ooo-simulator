#pragma once
#include <cstdint>
#include <fstream>
#include <vector>
#include "isa/Instruction.h"
#include "trace/Timeline.h"

struct TraceOptions {
	int timeline_cycles = 0; // record when each instruction reaches each stage, up to this cycle
	bool log = false;        // write a cycle-by-cycle log to logs/
};

// Records what every instruction does, for the timeline and the log
class Tracer {
public:
	explicit Tracer(const TraceOptions &options);
	void startCycle(int cycle);

	// Returns the number that identifies the instruction in the calls below
	int fetched(const Instruction &inst);
	void decoded(int id, const Instruction &inst, int rob_tag);
	void executing(int id, int rob_tag, char stage); // the stage is one of the letters in Timeline.h
	void broadcast(int rob_tag, int32_t value);
	void committed(int id, int rob_tag);
	void squashed(int id);
	void trapped(int id);

	bool enabled() const { return recordingTimeline() || log_.is_open(); }
	const std::vector<TimelineEntry> &timeline() const { return timeline_; } // in fetch order

private:
	int timeline_cycles_;
	int cycle_ = 0;
	std::vector<TimelineEntry> timeline_;
	std::ofstream log_;

	bool recordingTimeline() const { return cycle_ <= timeline_cycles_; }
	void mark(int id, char stage);
	std::ostream &logLine();
	void openLog();
};
