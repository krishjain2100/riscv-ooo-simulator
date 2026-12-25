// Runs random RV32IMF programs on the simulator and on a simple reference interpreter, and checks
// that both do exactly the same.
// Usage: fuzz [programs] [first seed]
//        fuzz <program file>...
#include <cctype>
#include <climits>
#include <iostream>
#include <string>
#include "fuzz/ArithmeticCheck.h"
#include "fuzz/Comparison.h"
#include "fuzz/Generator.h"
#include "fuzz/Random.h"
#include "fuzz/Reference.h"
#include "fuzz/TimelineChecker.h"
#include "program/Loader.h"

namespace {

constexpr int MAX_FAILURES = 5;
constexpr int CALCULATIONS_PER_PROGRAM = 100;

// Far more than any random program needs
constexpr int MAX_CYCLES = 200000;
constexpr int MAX_INSTRUCTIONS = 2000;
// The same, for program files
constexpr int MAX_FILE_CYCLES = 100000000;

struct Totals {
	int failures = 0;
	int skipped = 0;
	int traps = 0;
	long long instructions = 0;
	long long mispredictions = 0;
	long long counter_reads = 0;
};

bool cannotCompare(const Reference &reference) {
	return reference.end == Reference::End::TOO_LONG || reference.end == Reference::End::CHANGED_CODE;
}

// Returns null if there is no problem
const char *findProblem(const SimulatorRun &run, const Reference &reference, const ProcessorConfig &config) {
	if (run.cpu().stats().cycles >= MAX_CYCLES) return "did not finish";
	if (!sameResult(run, reference)) return "wrong result";
	if (!statsAddUp(run.cpu().stats(), config.width)) return "statistics do not add up";
	if (!TimelineChecker(config).isLegal(run.cpu())) return "impossible timeline";
	return nullptr;
}

void checkRandomProgram(int seed, Totals &totals) {
	Random random(seed);
	const Program program = Generator(random).generate();
	ProcessorConfig config = seed % 2 ? randomConfig(random) : ProcessorConfig();
	config.memory_size = GENERATED_MEMORY;

	Reference reference(program, GENERATED_MEMORY);
	reference.run(MAX_INSTRUCTIONS);
	if (cannotCompare(reference)) {
		totals.skipped++;
		return;
	}
	TraceOptions trace;
	trace.timeline_cycles = INT_MAX;
	const SimulatorRun run(program, config, trace, MAX_CYCLES);
	if (reference.counter_reads > 0) { // again, now that the values it reads are known
		reference = Reference(program, GENERATED_MEMORY, run.clock());
		reference.run(MAX_INSTRUCTIONS);
		if (cannotCompare(reference)) {
			totals.skipped++;
			return;
		}
	}

	if (const char *problem = findProblem(run, reference, config)) {
		totals.failures++;
		std::cout << "FAIL  seed " << seed << " (" << problem << "); rerun with: build/fuzz 1 " << seed
				  << "\n";
	}
	totals.traps += reference.end == Reference::End::TRAPPED;
	totals.instructions += reference.executed;
	totals.counter_reads += reference.counter_reads;
	totals.mispredictions += mispredictions(run.cpu().stats());
}

int checkRandomPrograms(int programs, int first_seed) {
	Totals totals;
	for (int seed = first_seed; seed < first_seed + programs && totals.failures < MAX_FAILURES; seed++) {
		checkRandomProgram(seed, totals);
	}
	Random random(first_seed);
	const int calculations = CALCULATIONS_PER_PROGRAM * programs;
	if (!checkArithmetic(random, calculations)) return 1;
	if (totals.failures > 0) {
		std::cout << "Stopped after " << totals.failures << " failures\n";
		return 1;
	}
	std::cout << "ok    " << programs - totals.skipped << " random programs match (" << totals.instructions
			  << " instructions, " << totals.traps << " exceptions, " << totals.mispredictions
			  << " mispredictions, " << totals.counter_reads << " counter reads, " << totals.skipped
			  << " skipped), and " << calculations << " floating point calculations\n";
	return 0;
}

bool checkFile(const std::string &filename) {
	const Program program = loadProgram(filename);
	const ProcessorConfig config;
	const SimulatorRun run(program, config, TraceOptions(), MAX_FILE_CYCLES);
	Reference reference(program, config.memory_size, run.clock());
	reference.run(MAX_FILE_CYCLES);
	const bool same = sameResult(run, reference) && statsAddUp(run.cpu().stats(), config.width);
	std::cout << (same ? "ok    " : "FAIL  ") << filename.substr(filename.rfind('/') + 1)
			  << " matches the reference (" << reference.executed << " instructions)\n";
	return same;
}

} // namespace

int main(int argc, char *argv[]) {
	if (argc > 1 && !std::isdigit((unsigned char)argv[1][0])) {
		bool all_same = true;
		for (int i = 1; i < argc; i++) all_same = checkFile(argv[i]) && all_same;
		return all_same ? 0 : 1;
	}
	const int programs = argc > 1 ? std::stoi(argv[1]) : 20000;
	const int first_seed = argc > 2 ? std::stoi(argv[2]) : 1;
	return checkRandomPrograms(programs, first_seed);
}
