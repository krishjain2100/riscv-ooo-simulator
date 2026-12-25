#include "core/Core.h"

Core::Core(const ProcessorConfig &config, const TraceOptions &trace)
	: config(config), tracer(trace), memory(config), front_end(config, memory, stats, tracer),
	  registers(REGISTER_COUNT, 0), rob(config.rob_size), units(config), lsq(config, memory, rob, stats),
	  bus(config.cdb_width, stats) {}

void Core::squashYoungerThan(int rob_tag) {
	recordSquash(rob.position(rob_tag) + 1);
	const std::vector<bool> squashed = rob.youngerThan(rob_tag);
	units.squash(squashed);
	lsq.squash(squashed);
	rob.removeYoungerThan(rob_tag);
	front_end.discardFetched();
	front_end.restoreReturnStack(register_map.restoreCheckpoint(rob_tag));
}

void Core::squashAll() {
	recordSquash(0);
	units.flush();
	lsq.flush();
	rob.clear();
	front_end.discardFetched();
	register_map.clear();
}

// Everything but the oldest `kept` instructions is about to be squashed
void Core::recordSquash(int kept) {
	stats.flushes++;
	stats.squashed += rob.size() - kept;
	for (int i = kept; i < rob.size(); i++) tracer.squashed(rob[rob.tagAt(i)].trace_id);
}
