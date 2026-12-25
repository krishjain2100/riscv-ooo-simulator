#pragma once
#include <cstdint>

// The RV32IMF instruction set: 32-bit integers, multiplication and division, and single precision
// floating point.
enum class OpCode {
	LUI,
	AUIPC,
	JAL,
	JALR,
	BEQ,
	BNE,
	BLT,
	BGE,
	BLTU,
	BGEU,
	LB,
	LH,
	LW,
	LBU,
	LHU,
	FLW,
	SB,
	SH,
	SW,
	FSW,
	ADDI,
	SLTI,
	SLTIU,
	XORI,
	ORI,
	ANDI,
	SLLI,
	SRLI,
	SRAI,
	ADD,
	SUB,
	SLL,
	SLT,
	SLTU,
	XOR,
	SRL,
	SRA,
	OR,
	AND,
	MUL,
	MULH,
	MULHSU,
	MULHU,
	DIV,
	DIVU,
	REM,
	REMU,
	FENCE,
	ECALL,
	EBREAK,
	CSRRW,
	CSRRS,
	CSRRC,
	CSRRWI,
	CSRRSI,
	CSRRCI,
	FMADD_S,
	FMSUB_S,
	FNMSUB_S,
	FNMADD_S,
	FADD_S,
	FSUB_S,
	FMUL_S,
	FDIV_S,
	FSQRT_S,
	FSGNJ_S,
	FSGNJN_S,
	FSGNJX_S,
	FMIN_S,
	FMAX_S,
	FEQ_S,
	FLT_S,
	FLE_S,
	FCLASS_S,
	FCVT_W_S,
	FCVT_WU_S,
	FCVT_S_W,
	FCVT_S_WU,
	FMV_X_W,
	FMV_W_X,
	ILLEGAL
};

// How a floating point result is rounded, if it isn't exact
enum Rounding {
	ROUND_EVEN, // to the nearest, or if it is halfway, to the one whose last bit is 0
	ROUND_TO_ZERO,
	ROUND_DOWN,
	ROUND_UP,
	ROUND_AWAY,       // to the nearest, or if it is halfway, away from zero
	ROUND_DYNAMIC = 7 // whichever of these is in the frm register
};

// Registers 0 to 31 are x0 to x31, and 32 to 63 are f0 to f31
constexpr int REGISTER_COUNT = 64;
constexpr int FIRST_FLOAT_REGISTER = 32;

struct Instruction {
	OpCode op = OpCode::ILLEGAL;
	int dest = -1; // registers that are not used are -1
	int src1 = -1;
	int src2 = -1;
	int src3 = -1;
	int32_t imm = 0;
	int csr = 0;
	int rounding = 0;
	uint32_t pc = 0;
};
