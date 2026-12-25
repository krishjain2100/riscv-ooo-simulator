#include "isa/Encoding.h"
#include "isa/Csr.h"
#include "isa/OpInfo.h"

static uint32_t bits(uint32_t word, int high, int low) {
	return (word >> low) & ((1u << (high - low + 1)) - 1);
}

static int32_t signExtend(uint32_t value, int width) {
	uint32_t sign = 1u << (width - 1);
	return (int32_t)((value ^ sign) - sign);
}

static bool matches(const OpInfo &info, uint32_t word) {
	if (bits(word, 6, 0) != info.opcode) return false;
	if (info.format == Format::U || info.format == Format::J) return true;
	uint32_t funct3 = bits(word, 14, 12);
	if (info.funct3 == HAS_ROUNDING ? funct3 == 5 || funct3 == 6 : funct3 != info.funct3) return false;
	switch (info.format) {
		case Format::R:
		case Format::SHIFT: return bits(word, 31, 25) == info.funct7;
		case Format::R2: return bits(word, 31, 25) == info.funct7 && bits(word, 24, 20) == info.rs2;
		case Format::R4: return bits(word, 26, 25) == 0; // single precision
		case Format::SYSTEM: return info.op == OpCode::FENCE || word == encode({info.op});
		case Format::CSR:
		case Format::CSRI: {
			int number = bits(word, 31, 20);
			bool writes = info.op == OpCode::CSRRW || info.op == OpCode::CSRRWI || bits(word, 19, 15) != 0;
			return !csr::nameOf(number).empty() && !(csr::isCounter(number) && writes);
		}
		default: return true;
	}
}

Instruction decode(uint32_t word, uint32_t pc) {
	Instruction inst;
	inst.pc = pc;
	const OpInfo *found = nullptr;
	for (const OpInfo &info : allOps()) {
		if (matches(info, word)) {
			found = &info;
			break;
		}
	}
	if (!found) return inst;

	inst.op = found->op;
	auto reg = [&](int low, int operand) {
		return (int)bits(word, low + 4, low) + (found->registers[operand] == 'f' ? 32 : 0);
	};
	auto rd = [&] { return reg(7, 0); };
	auto rs1 = [&] { return reg(15, 1); };
	auto rs2 = [&] { return reg(20, 2); };
	if (found->funct3 == HAS_ROUNDING) inst.rounding = bits(word, 14, 12);
	switch (found->format) {
		case Format::R:
			inst.dest = rd();
			inst.src1 = rs1();
			inst.src2 = rs2();
			break;
		case Format::R2:
			inst.dest = rd();
			inst.src1 = rs1();
			break;
		case Format::R4:
			inst.dest = rd();
			inst.src1 = rs1();
			inst.src2 = rs2();
			inst.src3 = reg(27, 3);
			break;
		case Format::I:
		case Format::LOAD:
			inst.dest = rd();
			inst.src1 = rs1();
			inst.imm = signExtend(bits(word, 31, 20), 12);
			break;
		case Format::SHIFT:
			inst.dest = rd();
			inst.src1 = rs1();
			inst.imm = bits(word, 24, 20);
			break;
		case Format::S:
			inst.src1 = rs1();
			inst.src2 = rs2();
			inst.imm = signExtend(bits(word, 31, 25) << 5 | bits(word, 11, 7), 12);
			break;
		case Format::B:
			inst.src1 = rs1();
			inst.src2 = rs2();
			inst.imm = signExtend(bits(word, 31, 31) << 12 | bits(word, 7, 7) << 11 | bits(word, 30, 25) << 5
					| bits(word, 11, 8) << 1,
				13);
			break;
		case Format::U:
			inst.dest = rd();
			inst.imm = (int32_t)(word & 0xfffff000);
			break;
		case Format::J:
			inst.dest = rd();
			inst.imm = signExtend(bits(word, 31, 31) << 20 | bits(word, 19, 12) << 12
					| bits(word, 20, 20) << 11 | bits(word, 30, 21) << 1,
				21);
			break;
		case Format::SYSTEM: break;
		case Format::CSR:
			inst.dest = rd();
			inst.csr = bits(word, 31, 20);
			inst.src1 = rs1();
			break;
		case Format::CSRI:
			inst.dest = rd();
			inst.csr = bits(word, 31, 20);
			inst.imm = bits(word, 19, 15);
			break;
	}
	return inst;
}

uint32_t encode(const Instruction &inst) {
	const OpInfo *info = findOp(inst.op);
	if (!info) return 0; // all zeros is defined to be illegal
	uint32_t rd = inst.dest & 31, rs1 = inst.src1 & 31, rs2 = inst.src2 & 31, imm = (uint32_t)inst.imm;
	uint32_t word = info->opcode;
	if (info->funct3 == HAS_ROUNDING) word |= inst.rounding << 12;
	else if (info->format != Format::U && info->format != Format::J) word |= info->funct3 << 12;

	switch (info->format) {
		case Format::R: return word | rd << 7 | rs1 << 15 | rs2 << 20 | info->funct7 << 25;
		case Format::R2: return word | rd << 7 | rs1 << 15 | info->rs2 << 20 | info->funct7 << 25;
		case Format::R4: return word | rd << 7 | rs1 << 15 | rs2 << 20 | (uint32_t)(inst.src3 & 31) << 27;
		case Format::I:
		case Format::LOAD: return word | rd << 7 | rs1 << 15 | imm << 20;
		case Format::SHIFT: return word | rd << 7 | rs1 << 15 | bits(imm, 4, 0) << 20 | info->funct7 << 25;
		case Format::S: return word | bits(imm, 4, 0) << 7 | rs1 << 15 | rs2 << 20 | bits(imm, 11, 5) << 25;
		case Format::B:
			return word | bits(imm, 11, 11) << 7 | bits(imm, 4, 1) << 8 | rs1 << 15 | rs2 << 20
				| bits(imm, 10, 5) << 25 | bits(imm, 12, 12) << 31;
		case Format::U: return word | rd << 7 | (imm & 0xfffff000);
		case Format::J:
			return word | rd << 7 | bits(imm, 19, 12) << 12 | bits(imm, 11, 11) << 20 | bits(imm, 10, 1) << 21
				| bits(imm, 20, 20) << 31;
		case Format::SYSTEM: return word | info->funct7 << 20;
		case Format::CSR: return word | rd << 7 | rs1 << 15 | (uint32_t)inst.csr << 20;
		case Format::CSRI: return word | rd << 7 | bits(imm, 4, 0) << 15 | (uint32_t)inst.csr << 20;
	}
	return 0;
}
