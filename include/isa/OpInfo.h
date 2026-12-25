#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "isa/Instruction.h"

// What is known about each kind of instruction, in one table

enum class UnitType {
	ADDER,
	MULTIPLIER,
	DIVIDER,
	LOADSTORE,
	BRANCH,
	LOGIC,
	FP_ADDER,
	FP_MULTIPLIER,
	FP_DIVIDER,
	NONE
};
constexpr int UNIT_TYPE_COUNT = (int)UnitType::NONE;

// How the operands are laid out, in machine code and in assembly
enum class Format {
	R,      // op rd, rs1, rs2
	R2,     // op rd, rs1
	R4,     // op rd, rs1, rs2, rs3
	I,      // op rd, rs1, imm
	SHIFT,  // op rd, rs1, amount
	LOAD,   // op rd, imm(rs1)
	S,      // op rs2, imm(rs1)
	B,      // op rs1, rs2, target
	U,      // op rd, imm
	J,      // op rd, target
	SYSTEM, // op
	CSR,    // op rd, csr, rs1
	CSRI    // op rd, csr, imm
};

constexpr uint32_t HAS_ROUNDING = 8; // instead of a funct3: those bits hold the rounding mode

struct OpInfo {
	OpCode op;
	const char *name;
	Format format;
	UnitType unit;
	uint32_t opcode;                // bits 0-6
	uint32_t funct3;                // bits 12-14
	uint32_t funct7;                // bits 25-31 (R, R2 and SHIFT), or the whole immediate (SYSTEM)
	const char *registers = "xxxx"; // x or f for each of rd, rs1, rs2 and rs3
	uint32_t rs2 = 0;               // bits 20-24 (R2)
};

const std::vector<OpInfo> &allOps();
const OpInfo *findOp(OpCode op); // null for ILLEGAL
const OpInfo *findOp(const std::string &name);

UnitType unitFor(OpCode op);
bool isBranch(OpCode op); // conditional branches only
bool isJump(OpCode op);
bool isLoad(OpCode op);
bool isStore(OpCode op);
bool isFloat(OpCode op); // calculated in a floating point unit
bool accessesCsr(OpCode op);
bool isSerializing(
	OpCode op);            // runs alone: after everything before it, and before anything after it is fetched
int accessSize(OpCode op); // bytes moved by a load or store
