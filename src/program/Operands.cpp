#include "program/Operands.h"
#include <stdexcept>
#include <vector>
#include "isa/Csr.h"
#include "isa/Instruction.h"

int parseFloatRegister(const std::string &s) {
	static const std::vector<std::string> names = {"ft0", "ft1", "ft2", "ft3", "ft4", "ft5", "ft6", "ft7",
		"fs0", "fs1", "fa0", "fa1", "fa2", "fa3", "fa4", "fa5", "fa6", "fa7", "fs2", "fs3", "fs4", "fs5",
		"fs6", "fs7", "fs8", "fs9", "fs10", "fs11", "ft8", "ft9", "ft10", "ft11"};
	for (size_t i = 0; i < names.size(); i++) {
		if (s == names[i] || s == "f" + std::to_string(i)) return FIRST_FLOAT_REGISTER + (int)i;
	}
	throw std::runtime_error("invalid floating point register '" + s + "'");
}

int parseRegister(const std::string &s) {
	static const std::vector<std::string> names = {"zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "s0",
		"s1", "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9",
		"s10", "s11", "t3", "t4", "t5", "t6"};
	for (size_t i = 0; i < names.size(); i++) {
		if (s == names[i] || s == "x" + std::to_string(i)) return (int)i;
	}
	if (s == "fp") return 8;
	throw std::runtime_error("invalid register '" + s + "'");
}

int parseCsr(const std::string &s) {
	auto found = csr::numbers().find(s);
	if (found == csr::numbers().end()) throw std::runtime_error("unknown control register '" + s + "'");
	return found->second;
}
