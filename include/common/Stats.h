#pragma once
#include <array>
#include "isa/OpInfo.h"

// Every cycle, decode has one slot for each instruction of the processor's width. Each slot either
// issues an instruction or is counted under exactly one stall:
//   cycles * width = issued + no_instruction + rob_full + lsq_full + no_checkpoint + sum(stations_full)
// Once the program has ended, issued = committed + squashed.
struct Stats {
	int cycles = 0;
	int issued = 0;
	int committed = 0;
	int squashed = 0; // issued, then discarded by a flush
	int flushes = 0;

	int no_instruction = 0; // nothing fetched: after a flush or redirect, or program finishing
	int rob_full = 0;
	int lsq_full = 0;
	int no_checkpoint = 0;
	std::array<int, UNIT_TYPE_COUNT> stations_full = {}; // by UnitType

	int branches = 0; // conditional
	int branches_predicted = 0;
	int indirect_jumps = 0; // jalr, including returns
	int indirect_jumps_predicted = 0;
	int decode_redirects = 0; // taken branches and jumps that the BTB missed: one cycle lost each

	int bus_conflicts = 0;     // cycles in which a finished result could not get the bus
	int store_buffer_full = 0; // cycles in which a store could not commit
	int forwarded_loads = 0;
	int system_calls = 0;
	int counter_reads = 0;

	int icache_lookups = 0;
	int icache_misses = 0;
	int dcache_lookups = 0;
	int dcache_misses = 0;
	int icache_wait = 0; // cycles in which fetch was waiting for a line
	int dcache_wait = 0; // cycles in which a load or store was waiting for a line
};
