#pragma once
#include <string>
#include <vector>
#include "isa/Instruction.h"

// How an operand that names a label becomes an immediate
enum class LabelUse { NONE, RELATIVE, ABSOLUTE_LOW, ADDRESS_HIGH, ADDRESS_LOW };

struct ParsedInstruction {
	Instruction inst;
	LabelUse use = LabelUse::NONE;
	std::string label;
};

// Reads one line of assembly, without its labels. Some names stand for two real instructions.
// Throws std::runtime_error if it is not valid.
std::vector<ParsedInstruction> parseInstruction(const std::string &name, const std::string &operands);
