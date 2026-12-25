#pragma once
#include <string>
#include "isa/Instruction.h"

// What one fetched instruction did in each cycle, from the cycle in which it was fetched:
//   F fetch      E execute    A calculate address         C commit
//   D decode     M data cache S take value from a store   x squashed
//   W finished or ready to move on, but held up           ! exception
//   . waiting    m waiting for main memory after a cache miss
struct TimelineEntry {
	Instruction inst;
	int fetched = 0;
	std::string stages;
};
