#include "isa/Disassembler.h"
#include <sstream>
#include "isa/Csr.h"
#include "isa/OpInfo.h"

std::string disassemble(const Instruction &inst) {
	const OpInfo *info = findOp(inst.op);
	if (!info) return "(illegal)";
	auto reg = [](int number) { return (number < 32 ? "x" : "f") + std::to_string(number % 32); };
	std::ostringstream out;
	out << info->name;
	switch (info->format) {
		case Format::R:
			out << " " << reg(inst.dest) << ", " << reg(inst.src1) << ", " << reg(inst.src2);
			break;
		case Format::R2: out << " " << reg(inst.dest) << ", " << reg(inst.src1); break;
		case Format::R4:
			out << " " << reg(inst.dest) << ", " << reg(inst.src1) << ", " << reg(inst.src2) << ", "
				<< reg(inst.src3);
			break;
		case Format::I:
		case Format::SHIFT: out << " " << reg(inst.dest) << ", " << reg(inst.src1) << ", " << inst.imm; break;
		case Format::LOAD:
			out << " " << reg(inst.dest) << ", " << inst.imm << "(" << reg(inst.src1) << ")";
			break;
		case Format::S:
			out << " " << reg(inst.src2) << ", " << inst.imm << "(" << reg(inst.src1) << ")";
			break;
		case Format::B:
			out << " " << reg(inst.src1) << ", " << reg(inst.src2) << ", 0x" << std::hex
				<< inst.pc + inst.imm;
			break;
		case Format::U:
			out << " " << reg(inst.dest) << ", 0x" << std::hex << ((uint32_t)inst.imm >> 12);
			break;
		case Format::J: out << " " << reg(inst.dest) << ", 0x" << std::hex << inst.pc + inst.imm; break;
		case Format::SYSTEM: break;
		case Format::CSR:
			out << " " << reg(inst.dest) << ", " << csr::nameOf(inst.csr) << ", " << reg(inst.src1);
			break;
		case Format::CSRI:
			out << " " << reg(inst.dest) << ", " << csr::nameOf(inst.csr) << ", " << inst.imm;
			break;
	}
	static const char *const modes[] = {", rne", ", rtz", ", rdn", ", rup", ", rmm", "", "", ""};
	if (info->funct3 == HAS_ROUNDING) out << modes[inst.rounding];
	return out.str();
}
