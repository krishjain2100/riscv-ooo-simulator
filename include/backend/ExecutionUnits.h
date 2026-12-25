#pragma once
#include <map>
#include <vector>
#include "backend/ExecutionUnit.h"
#include "common/ProcessorConfig.h"

// Every unit but the load/store queue
class ExecutionUnits {
public:
	explicit ExecutionUnits(const ProcessorConfig &config);

	ExecutionUnit &operator[](UnitType type) { return units_.at(type); }
	auto begin() { return units_.begin(); }
	auto end() { return units_.end(); }

	void receive(const Result &result);
	void flush();
	void squash(const std::vector<bool> &squashed); // indexed by ROB tag
	void dispatch();
	void advance(); // end of cycle

private:
	std::map<UnitType, ExecutionUnit> units_;
};
