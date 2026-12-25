#pragma once
#include <vector>
#include "backend/Pipeline.h"
#include "backend/ReservationStations.h"
#include "common/ProcessorConfig.h"

// One or more copies of a functional unit, which share their reservation stations. Each has one
// stage per cycle of latency. A finished instruction stays in the last stage until it is released,
// and holds up the ones behind it.
class ExecutionUnit {
public:
	explicit ExecutionUnit(const UnitConfig &config);

	int freeSpace() const { return stations_.freeSpace(); }
	void insert(const RSEntry &entry) { stations_.insert(entry); }
	void receive(const Result &result) { stations_.receive(result); }
	void flush();
	void squash(const std::vector<bool> &squashed); // indexed by ROB tag

	void dispatch(); // each copy that has room starts the oldest instruction that is ready
	void advance();  // end of cycle

	int copies() const { return (int)pipelines_.size(); }
	const RSEntry *finished(int copy) const; // the instruction in the last stage, or null
	Result result(int copy) const;           // what that instruction calculated
	void release(int copy);                  // it has been delivered

	// Calls visit(ROB tag, timeline letter) for every instruction that is executing
	template <typename Visit>
	void forEachStage(Visit visit) const {
		for (const auto &pipeline : pipelines_) {
			for (const PipelineStage &stage : pipeline) {
				if (stage.valid) visit(stage.entry->rob_tag, stage.stalled ? 'W' : 'E');
			}
		}
	}

private:
	using Pipeline = std::vector<PipelineStage>;

	ReservationStations stations_;
	std::vector<Pipeline> pipelines_; // one per copy
	bool pipelined_;

	bool canStart(const Pipeline &pipeline) const;
};
