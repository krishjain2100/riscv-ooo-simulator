#include "report/StateReport.h"
#include <algorithm>
#include <iomanip>
#include "isa/Disassembler.h"
#include "isa/FloatingPoint.h"

static std::string describe(const Outcome &outcome) {
	switch (outcome.status) {
		case Status::RUNNING: return "RUNNING";
		case Status::STOPPED: return "FINISHED";
		case Status::EXITED: return "EXITED WITH CODE " + std::to_string(outcome.exit_code);
		case Status::TRAPPED: return "EXCEPTION";
	}
	return "";
}

void printOutcome(std::ostream &out, const Processor &cpu, const Program &program) {
	const Outcome &outcome = cpu.outcome();
	out << "\n=== " << (cpu.hasEnded() ? describe(outcome) : "HALTED AT CYCLE LIMIT") << " (CYCLE "
		<< cpu.stats().cycles << ") ===\n";
	if (outcome.status != Status::TRAPPED) return;

	const Instruction &inst = outcome.trapped;
	auto line = program.source.find(inst.pc);
	out << describe(outcome.trap) << " at 0x" << std::hex << inst.pc << std::dec << ": "
		<< (line != program.source.end() ? line->second : disassemble(inst)) << "\n";
}

template <typename Convert>
static void printBank(std::ostream &out, char prefix, const int32_t *values, Convert convert) {
	for (int i = 0; i < 32; i++) {
		out << prefix << i << ": " << std::setw(4) << convert(values[i]) << " | ";
		if ((i + 1) % 8 == 0) out << "\n";
	}
}

void printRegisters(std::ostream &out, const std::vector<int32_t> &registers) {
	const int32_t *floats = &registers[FIRST_FLOAT_REGISTER];
	printBank(out, 'x', registers.data(), [](int32_t value) { return value; });
	// Most programs don't use these
	bool unused = std::all_of(floats, floats + 32, [](int32_t bits) { return bits == 0; });
	if (!unused) printBank(out, 'f', floats, asFloat);
}

void printData(std::ostream &out, const MemorySystem &memory, const Program &program) {
	for (const DataLabel &label : program.data) {
		out << label.name << ":";
		for (int i = 0; i < label.words; i++) {
			int32_t word = memory.wordAt(label.address + 4 * i);
			if (label.is_float) out << " " << asFloat(word);
			else out << " " << word;
		}
		out << "\n";
	}
}
