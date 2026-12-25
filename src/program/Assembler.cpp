#include "program/Assembler.h"
#include <cstring>
#include <stdexcept>
#include "isa/Encoding.h"
#include "isa/OpInfo.h"
#include "program/InstructionParser.h"
#include "common/Text.h"

// Assembles in two passes: the first reads every line and finds the address of every label, the
// second fills in the labels and encodes. Data is placed at address 0, and code after it.

namespace {

constexpr uint32_t CODE_START = 0x1000; // or the next multiple of this, if there is more data

void checkRange(long long value, long long low, long long high, const std::string &what) {
	if (value >= low && value <= high) return;
	throw std::runtime_error(what + " " + std::to_string(value) + " is outside " + std::to_string(low)
		+ " to " + std::to_string(high));
}

void append(std::vector<uint8_t> &bytes, uint32_t value, int size) {
	for (int i = 0; i < size; i++) bytes.push_back((uint8_t)(value >> (8 * i)));
}

class Assembler {
public:
	Program run(std::istream &in);

private:
	struct PendingInstruction {
		ParsedInstruction parsed;
		int line;
		std::string source; // empty to show it disassembled
	};
	struct Label {
		bool is_code;
		uint32_t offset;
	};

	bool in_code_ = true;
	std::vector<PendingInstruction> code_;
	std::vector<uint8_t> data_;
	std::map<std::string, Label> labels_;
	std::vector<DataLabel> data_labels_;

	void readLine(const std::string &text, int number);
	std::string readLabels(std::string line);
	void readDirective(const std::string &name, const std::string &rest);
	void readNumbers(const std::string &directive, int size, const std::string &list);
	void extendDataLabel(bool is_float);

	uint32_t codeStart() const;
	std::vector<uint8_t> encodeAll(Program &program) const;
	Instruction resolve(const ParsedInstruction &parsed, uint32_t pc, uint32_t code_start) const;
	int32_t labelValue(const ParsedInstruction &parsed, uint32_t pc, uint32_t code_start) const;
};

std::runtime_error atLine(int line, const std::exception &e) {
	return std::runtime_error("line " + std::to_string(line) + ": " + e.what());
}

Program Assembler::run(std::istream &in) {
	int number = 0;
	for (std::string line; getline(in, line);) {
		number++;
		try {
			readLine(line, number);
		} catch (const std::exception &e) {
			throw atLine(number, e);
		}
	}
	// Running off the end stops the program
	code_.push_back({parseInstruction("ebreak", "")[0], number, "(end)"});

	Program program;
	std::vector<uint8_t> machine_code = encodeAll(program);
	program.entry = codeStart();
	program.end = program.entry + machine_code.size();
	program.segments = {{0, data_}, {program.entry, machine_code}};
	for (const DataLabel &label : data_labels_) {
		if (label.words > 0) program.data.push_back(label);
	}
	return program;
}

void Assembler::readLine(const std::string &text, int number) {
	std::string line = readLabels(stripComment(text));
	if (line.empty()) return;

	size_t end = line.find_first_of(" \t");
	std::string name = line.substr(0, end);
	std::string rest = end == std::string::npos ? "" : trim(line.substr(end));
	if (name[0] == '.') {
		readDirective(name, rest);
		return;
	}
	if (!in_code_) throw std::runtime_error("instruction in the .data section");
	std::vector<ParsedInstruction> parsed = parseInstruction(name, rest);
	// If it became two instructions, those are what a timeline should show
	std::string source = parsed.size() == 1 ? collapseSpaces(line) : "";
	for (ParsedInstruction &instruction : parsed) code_.push_back({std::move(instruction), number, source});
}

// Records any number of labels, and returns the rest of the line
std::string Assembler::readLabels(std::string line) {
	while (true) {
		size_t end = line.find_first_of(": \t\"");
		if (end == std::string::npos || line[end] != ':') return line;
		std::string label = line.substr(0, end);
		if (label.empty() || std::string("0123456789-+").find(label[0]) != std::string::npos) {
			throw std::runtime_error("invalid label '" + label + "'");
		}
		Label where = {in_code_, (uint32_t)(in_code_ ? code_.size() * 4 : data_.size())};
		if (!labels_.insert({label, where}).second)
			throw std::runtime_error("label '" + label + "' is already defined");
		if (!in_code_) data_labels_.push_back({label, where.offset, 0});
		line = trim(line.substr(end + 1));
	}
}

void Assembler::readDirective(const std::string &name, const std::string &rest) {
	static const std::map<std::string, int> sizes = {{".byte", 1}, {".half", 2}, {".word", 4}, {".float", 4}};

	if (name == ".text") in_code_ = true;
	else if (name == ".data") in_code_ = false;
	else if (name == ".globl" || name == ".global") return;
	else if (in_code_) throw std::runtime_error("'" + name + "' must be in the .data section");
	else if (sizes.count(name)) {
		readNumbers(name, sizes.at(name), rest);
	} else if (name == ".space" || name == ".zero") {
		int count = parseInt(rest);
		checkRange(count, 0, 1 << 28, "size");
		data_.resize(data_.size() + count);
		if (!data_labels_.empty()) extendDataLabel(data_labels_.back().is_float);
	} else if (name == ".align") {
		int power = parseInt(rest);
		checkRange(power, 0, 12, "alignment");
		while (data_.size() % (1u << power) != 0) data_.push_back(0);
	} else if (name == ".asciz" || name == ".string") {
		for (char c : parseString(rest)) data_.push_back((uint8_t)c);
		data_.push_back(0);
	} else {
		throw std::runtime_error("unknown directive '" + name + "'");
	}
}

void Assembler::readNumbers(const std::string &directive, int size, const std::string &list) {
	if (data_.size() % size != 0) throw std::runtime_error("data is not aligned: add .align before it");
	const bool is_float = directive == ".float";
	for (const std::string &item : splitList(list)) {
		uint32_t value;
		if (is_float) {
			float number = parseFloat(item);
			std::memcpy(&value, &number, sizeof value);
		} else {
			value = (uint32_t)parseInt(item);
		}
		append(data_, value, size);
	}
	if (size == 4) extendDataLabel(is_float);
}

// The words up to here belong to the last label
void Assembler::extendDataLabel(bool is_float) {
	if (data_labels_.empty()) return;
	DataLabel &label = data_labels_.back();
	label.words = (int)(data_.size() - label.address) / 4;
	label.is_float = is_float;
}

uint32_t Assembler::codeStart() const {
	uint32_t start = CODE_START;
	while (start < data_.size()) start += CODE_START;
	return start;
}

std::vector<uint8_t> Assembler::encodeAll(Program &program) const {
	const uint32_t start = codeStart();
	std::vector<uint8_t> machine_code;
	for (const PendingInstruction &pending : code_) {
		uint32_t pc = start + (uint32_t)machine_code.size();
		try {
			append(machine_code, encode(resolve(pending.parsed, pc, start)), 4);
		} catch (const std::exception &e) {
			throw atLine(pending.line, e);
		}
		if (!pending.source.empty()) program.source[pc] = pending.source;
	}
	return machine_code;
}

// Fills in the label, and checks that the immediate fits
Instruction Assembler::resolve(const ParsedInstruction &parsed, uint32_t pc, uint32_t code_start) const {
	Instruction inst = parsed.inst;
	inst.pc = pc;
	if (parsed.use != LabelUse::NONE) inst.imm = labelValue(parsed, pc, code_start);

	switch (findOp(inst.op)->format) {
		case Format::I:
		case Format::LOAD:
		case Format::S: checkRange(inst.imm, -2048, 2047, "immediate"); break;
		case Format::SHIFT: checkRange(inst.imm, 0, 31, "shift amount"); break;
		case Format::CSRI: checkRange(inst.imm, 0, 31, "immediate"); break;
		case Format::B: checkRange(inst.imm, -(1 << 12), (1 << 12) - 4, "branch distance"); break;
		case Format::J: checkRange(inst.imm, -(1 << 20), (1 << 20) - 4, "branch distance"); break;
		default: break;
	}
	if ((isBranch(inst.op) || inst.op == OpCode::JAL) && inst.imm % 4 != 0) {
		throw std::runtime_error("branch distance " + std::to_string(inst.imm) + " is not a multiple of 4");
	}
	return inst;
}

int32_t Assembler::labelValue(const ParsedInstruction &parsed, uint32_t pc, uint32_t code_start) const {
	auto label = labels_.find(parsed.label);
	if (label == labels_.end()) throw std::runtime_error("unknown label '" + parsed.label + "'");
	uint32_t address = label->second.offset + (label->second.is_code ? code_start : 0);
	auto roundedUpper = [](uint32_t distance) { return (distance + 0x800) & 0xfffff000; };

	switch (parsed.use) {
		case LabelUse::RELATIVE: return (int32_t)(address - pc);
		case LabelUse::ABSOLUTE_LOW:
			if (address > 2047) {
				throw std::runtime_error(
					"'" + parsed.label + "' is too far from address 0 to be an offset: use la");
			}
			return (int32_t)address;
		case LabelUse::ADDRESS_HIGH: return (int32_t)roundedUpper(address - pc);
		case LabelUse::ADDRESS_LOW: { // relative to the auipc before this
			uint32_t distance = address - (pc - 4);
			return (int32_t)(distance - roundedUpper(distance));
		}
		case LabelUse::NONE: break;
	}
	return 0;
}

} // namespace

Program assemble(std::istream &in) {
	return Assembler().run(in);
}
