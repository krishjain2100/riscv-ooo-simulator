#pragma once
#include <map>
#include <utility>
#include <vector>
#include "common/ProcessorConfig.h"
#include "core/Processor.h"
#include "trace/Timeline.h"

// Checks what every instruction did in every cycle against the limits of the hardware
class TimelineChecker {
public:
	explicit TimelineChecker(const ProcessorConfig &config) : config_(config) {}
	bool isLegal(const Processor &cpu); // the program must have ended

private:
	// Counts how often something is used in each cycle
	class Usage {
	public:
		bool use(int cycle, int limit) { return ++used_[cycle] <= limit; } // false if that is too often

	private:
		std::map<int, int> used_;
	};
	struct Row;

	const ProcessorConfig &config_;
	const TimelineEntry *last_fetched_ = nullptr;
	int last_decode_ = 0, last_commit_ = 0;
	int decoded_ = 0, committed_ = 0, trapped_ = 0;
	std::vector<int> ready_ = std::vector<int>(REGISTER_COUNT, 0); // when the newest value was known

	Usage fetches_, decodes_, commits_, results_, loads_started_, checkpoints_;
	std::map<UnitType, Usage> started_, dividing_;

	bool instructionIsLegal(const Row &row);
	bool fetchIsLegal(const Row &row);
	bool decodeIsLegal(const Row &row);
	bool executionIsLegal(const Row &row);
	bool checkpointIsLegal(const Row &row);
	bool commitIsLegal(const Row &row);
	bool latencyIsExact(const Row &row) const;
	bool resultIsLegal(const Row &row);
};
