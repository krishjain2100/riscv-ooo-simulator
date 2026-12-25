#include "report/StatsReport.h"
#include <iomanip>
#include <string>
#include <utility>

static double percent(int count, int total) {
	return total ? 100.0 * count / total : 0.0;
}

static void printShare(std::ostream &out, const std::string &name, int count, int total) {
	out << "  " << std::left << std::setw(26) << name << std::right << std::setw(10) << count << std::setw(7)
		<< percent(count, total) << "%\n";
}

static void printRatio(std::ostream &out, const std::string &name, int count, int total) {
	out << name << ": " << count << " of " << total << " (" << percent(count, total) << "%)\n";
}

static void printSummary(std::ostream &out, const Stats &stats) {
	out << std::fixed << std::setprecision(3);
	out << "\n=== PERFORMANCE ===\n";
	out << "Cycles: " << stats.cycles << "\n";
	out << "Instructions committed: " << stats.committed << "\n";
	out << "IPC: " << (stats.cycles ? (double)stats.committed / stats.cycles : 0.0) << "\n";
	out << "Flushes: " << stats.flushes << " (" << stats.squashed << " instructions squashed)\n";
	out << "Loads served by an earlier store: " << stats.forwarded_loads << "\n";

	out << std::setprecision(1);
	printRatio(out, "Branches predicted", stats.branches_predicted, stats.branches);
	printRatio(out, "Indirect jumps predicted", stats.indirect_jumps_predicted, stats.indirect_jumps);
	printRatio(out, "Instruction cache misses", stats.icache_misses, stats.icache_lookups);
	printRatio(out, "Data cache misses", stats.dcache_misses, stats.dcache_lookups);
}

static void printDecode(std::ostream &out, const Stats &stats, int width) {
	static const std::pair<UnitType, const char *> units[] = {
		{UnitType::ADDER, "adder"},
		{UnitType::MULTIPLIER, "multiplier"},
		{UnitType::DIVIDER, "divider"},
		{UnitType::BRANCH, "branch"},
		{UnitType::LOGIC, "logic"},
		{UnitType::FP_ADDER, "FP adder"},
		{UnitType::FP_MULTIPLIER, "FP multiplier"},
		{UnitType::FP_DIVIDER, "FP divider"},
	};
	const int slots = stats.cycles * width;

	if (width == 1) out << "Decode, by cycle:\n";
	else out << "Decode, by slot (" << width << " per cycle):\n";
	printShare(out, "issued", stats.issued, slots);
	printShare(out, "no instruction", stats.no_instruction, slots);
	printShare(out, "ROB full", stats.rob_full, slots);
	printShare(out, "load/store queue full", stats.lsq_full, slots);
	printShare(out, "no free checkpoint", stats.no_checkpoint, slots);
	for (const auto &[unit, name] : units) {
		printShare(out, std::string(name) + " RS full", stats.stations_full[(int)unit], slots);
	}
}

static void printWaits(std::ostream &out, const Stats &stats) {
	out << "Cycles with:\n";
	printShare(out, "fetch waiting for memory", stats.icache_wait, stats.cycles);
	printShare(out, "data waiting for memory", stats.dcache_wait, stats.cycles);
	printShare(out, "a result waiting for bus", stats.bus_conflicts, stats.cycles);
	printShare(out, "a store waiting to commit", stats.store_buffer_full, stats.cycles);
	printShare(out, "a branch missing from BTB", stats.decode_redirects, stats.cycles);
}

void printStats(std::ostream &out, const Stats &stats, int width) {
	printSummary(out, stats);
	printDecode(out, stats, width);
	printWaits(out, stats);
}
