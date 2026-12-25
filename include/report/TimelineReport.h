#pragma once
#include <ostream>
#include <vector>
#include "program/Program.h"
#include "trace/Timeline.h"

// Draws one row per instruction that was in the pipeline between the two cycles. Instructions are
// shown as in the program's source, or disassembled if it has none.
void printTimeline(std::ostream &out, const std::vector<TimelineEntry> &timeline, const Program &program,
	int first_cycle, int last_cycle);
