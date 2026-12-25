#pragma once
#include "isa/OpInfo.h"

struct UnitConfig {
	int latency;
	int stations; // reservation stations, which the copies share
	int copies = 1;
	bool pipelined = true; // if false, each copy works on one instruction at a time
};

// The hardware to simulate
struct ProcessorConfig {
	int width = 1; // instructions that can be fetched, decoded and committed per cycle
	int rob_size = 64;
	int checkpoints = 4; // unresolved branches and indirect jumps allowed at once
	int cdb_width = 1;   // results that can be broadcast per cycle

	UnitConfig adder = {2, 4};
	UnitConfig multiplier = {4, 2};
	UnitConfig divider = {5, 2, 1, false};
	UnitConfig branch = {2, 2};
	UnitConfig logic = {1, 4};
	UnitConfig fp_adder = {4, 4};
	UnitConfig fp_multiplier = {5, 4};
	UnitConfig fp_divider = {12, 2, 1, false};

	int lsq_size = 32;
	int store_buffer_size = 4; // committed stores waiting to be written to memory

	int predictor_size = 256; // 2-bit counters
	int btb_size = 64;        // branch target buffer entries
	int ras_size = 8;         // return addresses remembered

	int memory_size = 1 << 20; // bytes
	int icache_size = 4096;
	int dcache_size = 4096;
	int line_size = 32;
	int cache_ways = 2;
	int hit_latency = 2;         // data cache access, after one cycle to calculate the address
	int memory_latency = 20;     // moving one cache line to or from main memory
	bool perfect_caches = false; // every access hits
};
