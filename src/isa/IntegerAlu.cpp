#include "isa/IntegerAlu.h"

// Arithmetic is done unsigned or in 64 bits, so that overflow wraps
int32_t calculateInteger(const Instruction &inst, int32_t a, int32_t b) {
	uint32_t ua = (uint32_t)a, ub = (uint32_t)b, imm = (uint32_t)inst.imm;
	switch (inst.op) {
		case OpCode::LUI: return inst.imm;
		case OpCode::AUIPC: return (int32_t)(inst.pc + imm);
		case OpCode::JAL:
		case OpCode::JALR: return (int32_t)(inst.pc + 4);

		case OpCode::ADDI: return (int32_t)(ua + imm);
		case OpCode::SLTI: return a < inst.imm;
		case OpCode::SLTIU: return ua < imm;
		case OpCode::XORI: return a ^ inst.imm;
		case OpCode::ORI: return a | inst.imm;
		case OpCode::ANDI: return a & inst.imm;
		case OpCode::SLLI: return (int32_t)(ua << imm);
		case OpCode::SRLI: return (int32_t)(ua >> imm);
		case OpCode::SRAI: return a >> imm;

		case OpCode::ADD: return (int32_t)(ua + ub);
		case OpCode::SUB: return (int32_t)(ua - ub);
		case OpCode::SLL: return (int32_t)(ua << (ub & 31));
		case OpCode::SLT: return a < b;
		case OpCode::SLTU: return ua < ub;
		case OpCode::XOR: return a ^ b;
		case OpCode::SRL: return (int32_t)(ua >> (ub & 31));
		case OpCode::SRA: return a >> (ub & 31);
		case OpCode::OR: return a | b;
		case OpCode::AND: return a & b;

		case OpCode::MUL: return (int32_t)(ua * ub);
		case OpCode::MULH: return (int32_t)(((int64_t)a * b) >> 32);
		case OpCode::MULHSU: return (int32_t)(((int64_t)a * (int64_t)ub) >> 32);
		case OpCode::MULHU: return (int32_t)(((uint64_t)ua * ub) >> 32);
		// Division by zero is not an error: it has a defined result
		case OpCode::DIV: return b == 0 ? -1 : (int32_t)((int64_t)a / b);
		case OpCode::DIVU: return b == 0 ? -1 : (int32_t)(ua / ub);
		case OpCode::REM: return b == 0 ? a : (int32_t)((int64_t)a % b);
		case OpCode::REMU: return b == 0 ? a : (int32_t)(ua % ub);
		default: return 0;
	}
}

static bool branchTaken(OpCode op, int32_t a, int32_t b) {
	switch (op) {
		case OpCode::BEQ: return a == b;
		case OpCode::BNE: return a != b;
		case OpCode::BLT: return a < b;
		case OpCode::BGE: return a >= b;
		case OpCode::BLTU: return (uint32_t)a < (uint32_t)b;
		case OpCode::BGEU: return (uint32_t)a >= (uint32_t)b;
		default: return false;
	}
}

uint32_t nextPc(const Instruction &inst, int32_t a, int32_t b) {
	if (inst.op == OpCode::JALR) return ((uint32_t)a + inst.imm) & ~1u;
	bool taken = inst.op == OpCode::JAL || branchTaken(inst.op, a, b);
	return taken ? inst.pc + inst.imm : inst.pc + 4;
}

int32_t extendLoaded(OpCode op, uint32_t raw) {
	switch (op) {
		case OpCode::LB: return (int8_t)raw;
		case OpCode::LH: return (int16_t)raw;
		case OpCode::LBU: return (uint8_t)raw;
		case OpCode::LHU: return (uint16_t)raw;
		default: return (int32_t)raw;
	}
}
