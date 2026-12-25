#include <algorithm>
#include <iostream>
#include "cli/Options.h"
#include "core/Processor.h"
#include "program/Loader.h"
#include "report/StateReport.h"
#include "report/StatsReport.h"
#include "report/TimelineReport.h"

static void run(Processor &cpu, int max_cycles) {
	while (cpu.step()) {
		if (cpu.stats().cycles == max_cycles) return;
	}
}

static void printReports(const Processor &cpu, const Program &program, const Options &options) {
	const int cycles = cpu.stats().cycles;
	printOutcome(std::cout, cpu, program);
	printRegisters(std::cout, cpu.registers());
	printData(std::cout, cpu.memory(), program);
	if (options.timeline && options.timeline_first > cycles) {
		std::cout << "\nNo timeline: the simulation ended at cycle " << cycles << "\n";
	} else if (options.timeline) {
		printTimeline(std::cout, cpu.timeline(), program, options.timeline_first,
			std::min(options.timeline_last, cycles));
	}
	if (options.stats) printStats(std::cout, cpu.stats(), options.config.width);
}

static int exitStatus(const Outcome &outcome) {
	if (outcome.status == Status::TRAPPED) return 1;
	return outcome.status == Status::EXITED ? outcome.exit_code : 0;
}

int main(int argc, char *argv[]) {
	Options options;
	try {
		options = parseOptions(argc, argv);
	} catch (const std::exception &e) {
		std::cerr << "Error: " << e.what() << "\n";
		printUsage(std::cerr);
		return 1;
	}

	TraceOptions trace;
	trace.timeline_cycles = options.timeline ? options.timeline_last : 0;
	trace.log = options.log;
	Processor cpu(options.config, trace, std::cout);
	Program program;
	try {
		program = loadProgram(options.filename);
		cpu.load(program);
	} catch (const std::exception &e) {
		std::cerr << "Failed to load program: " << e.what() << "\n";
		return 1;
	}

	run(cpu, options.max_cycles);
	printReports(cpu, program, options);
	return exitStatus(cpu.outcome());
}
