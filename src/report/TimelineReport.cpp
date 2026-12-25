#include "report/TimelineReport.h"
#include <algorithm>
#include <iomanip>
#include "isa/Disassembler.h"

namespace {

struct Row {
	const TimelineEntry *entry;
	int last_cycle;
	std::string text;
};

std::vector<Row> collectRows(
	const std::vector<TimelineEntry> &timeline, const Program &program, int first_cycle, int last_cycle) {
	std::vector<Row> rows;
	for (const TimelineEntry &entry : timeline) {
		int end = entry.fetched + (int)entry.stages.size() - 1;
		bool left_pipeline = std::string("Cx!").find(entry.stages.back()) != std::string::npos;
		if (!left_pipeline) end = std::max(end, last_cycle); // the simulation stopped first
		if (entry.fetched > last_cycle || end < first_cycle) continue;
		auto line = program.source.find(entry.inst.pc);
		rows.push_back({&entry, end, line != program.source.end() ? line->second : disassemble(entry.inst)});
	}
	return rows;
}

// Cycle numbers read downwards, so that each cycle takes exactly one column.
// Every column has its last digit; the leading digits appear at the start and every ten cycles.
void printRuler(std::ostream &out, int text_width, int first_cycle, int last_cycle) {
	int place = 1;
	while (last_cycle / place >= 10) place *= 10;
	for (; place >= 1; place /= 10) {
		std::string digits;
		for (int cycle = first_cycle; cycle <= last_cycle; cycle++) {
			bool shown = place == 1 || (cycle >= place && (cycle == first_cycle || cycle % 10 == 0));
			if (!shown) continue;
			digits.resize(2 * (size_t)(cycle - first_cycle), ' ');
			digits += (char)('0' + cycle / place % 10);
		}
		out << std::left << std::setw(text_width) << (place == 1 ? "cycle" : "") << "  " << digits << "\n";
	}
}

void printRow(std::ostream &out, const Row &row, int text_width, int first_cycle, int last_cycle) {
	const TimelineEntry &entry = *row.entry;
	const int start = std::max(entry.fetched, first_cycle);
	const int end = std::min(row.last_cycle, last_cycle);
	out << std::setw(text_width) << row.text << "  " << std::string(2 * (start - first_cycle), ' ');
	for (int cycle = start; cycle <= end; cycle++) {
		if (cycle != start) out << ' ';
		size_t index = cycle - entry.fetched;
		out << (index < entry.stages.size() ? entry.stages[index] : '.');
	}
	out << "\n";
}

} // namespace

void printTimeline(std::ostream &out, const std::vector<TimelineEntry> &timeline, const Program &program,
	int first_cycle, int last_cycle) {
	const std::vector<Row> rows = collectRows(timeline, program, first_cycle, last_cycle);
	size_t text_width = std::string("cycle").size();
	for (const Row &row : rows) text_width = std::max(text_width, row.text.size());

	out << "\n=== TIMELINE (CYCLES " << first_cycle << "-" << last_cycle << ") ===\n"
		<< "F fetch, D decode, E execute, A address, M data cache, m cache miss,\n"
		<< "S value from an earlier store, W result waiting, C commit, . waiting, x squashed, ! "
		   "exception\n\n";
	printRuler(out, (int)text_width, first_cycle, last_cycle);
	for (const Row &row : rows) printRow(out, row, (int)text_width, first_cycle, last_cycle);
	out << std::right;
}
