#include "isa/OpInfo.h"
#include <map>

// clang-format off
const std::vector<OpInfo> &allOps() {
	using U = UnitType;
	using F = Format;
	static const std::vector<OpInfo> ops = {
		{OpCode::LUI,    "lui",    F::U, U::ADDER,  0x37, 0, 0},
		{OpCode::AUIPC,  "auipc",  F::U, U::ADDER,  0x17, 0, 0},
		{OpCode::JAL,    "jal",    F::J, U::NONE,   0x6f, 0, 0},
		{OpCode::JALR,   "jalr",   F::LOAD, U::BRANCH, 0x67, 0, 0},

		{OpCode::BEQ,    "beq",    F::B, U::BRANCH, 0x63, 0, 0},
		{OpCode::BNE,    "bne",    F::B, U::BRANCH, 0x63, 1, 0},
		{OpCode::BLT,    "blt",    F::B, U::BRANCH, 0x63, 4, 0},
		{OpCode::BGE,    "bge",    F::B, U::BRANCH, 0x63, 5, 0},
		{OpCode::BLTU,   "bltu",   F::B, U::BRANCH, 0x63, 6, 0},
		{OpCode::BGEU,   "bgeu",   F::B, U::BRANCH, 0x63, 7, 0},

		{OpCode::LB,     "lb",     F::LOAD, U::LOADSTORE, 0x03, 0, 0},
		{OpCode::LH,     "lh",     F::LOAD, U::LOADSTORE, 0x03, 1, 0},
		{OpCode::LW,     "lw",     F::LOAD, U::LOADSTORE, 0x03, 2, 0},
		{OpCode::LBU,    "lbu",    F::LOAD, U::LOADSTORE, 0x03, 4, 0},
		{OpCode::LHU,    "lhu",    F::LOAD, U::LOADSTORE, 0x03, 5, 0},
		{OpCode::FLW,    "flw",    F::LOAD, U::LOADSTORE, 0x07, 2, 0, "fx"},
		{OpCode::SB,     "sb",     F::S, U::LOADSTORE, 0x23, 0, 0},
		{OpCode::SH,     "sh",     F::S, U::LOADSTORE, 0x23, 1, 0},
		{OpCode::SW,     "sw",     F::S, U::LOADSTORE, 0x23, 2, 0},
		{OpCode::FSW,    "fsw",    F::S, U::LOADSTORE, 0x27, 2, 0, "xxf"},

		{OpCode::ADDI,   "addi",   F::I, U::ADDER,  0x13, 0, 0},
		{OpCode::SLTI,   "slti",   F::I, U::ADDER,  0x13, 2, 0},
		{OpCode::SLTIU,  "sltiu",  F::I, U::ADDER,  0x13, 3, 0},
		{OpCode::XORI,   "xori",   F::I, U::LOGIC,  0x13, 4, 0},
		{OpCode::ORI,    "ori",    F::I, U::LOGIC,  0x13, 6, 0},
		{OpCode::ANDI,   "andi",   F::I, U::LOGIC,  0x13, 7, 0},
		{OpCode::SLLI,   "slli",   F::SHIFT, U::LOGIC, 0x13, 1, 0x00},
		{OpCode::SRLI,   "srli",   F::SHIFT, U::LOGIC, 0x13, 5, 0x00},
		{OpCode::SRAI,   "srai",   F::SHIFT, U::LOGIC, 0x13, 5, 0x20},

		{OpCode::ADD,    "add",    F::R, U::ADDER,  0x33, 0, 0x00},
		{OpCode::SUB,    "sub",    F::R, U::ADDER,  0x33, 0, 0x20},
		{OpCode::SLL,    "sll",    F::R, U::LOGIC,  0x33, 1, 0x00},
		{OpCode::SLT,    "slt",    F::R, U::ADDER,  0x33, 2, 0x00},
		{OpCode::SLTU,   "sltu",   F::R, U::ADDER,  0x33, 3, 0x00},
		{OpCode::XOR,    "xor",    F::R, U::LOGIC,  0x33, 4, 0x00},
		{OpCode::SRL,    "srl",    F::R, U::LOGIC,  0x33, 5, 0x00},
		{OpCode::SRA,    "sra",    F::R, U::LOGIC,  0x33, 5, 0x20},
		{OpCode::OR,     "or",     F::R, U::LOGIC,  0x33, 6, 0x00},
		{OpCode::AND,    "and",    F::R, U::LOGIC,  0x33, 7, 0x00},

		{OpCode::MUL,    "mul",    F::R, U::MULTIPLIER, 0x33, 0, 0x01},
		{OpCode::MULH,   "mulh",   F::R, U::MULTIPLIER, 0x33, 1, 0x01},
		{OpCode::MULHSU, "mulhsu", F::R, U::MULTIPLIER, 0x33, 2, 0x01},
		{OpCode::MULHU,  "mulhu",  F::R, U::MULTIPLIER, 0x33, 3, 0x01},
		{OpCode::DIV,    "div",    F::R, U::DIVIDER, 0x33, 4, 0x01},
		{OpCode::DIVU,   "divu",   F::R, U::DIVIDER, 0x33, 5, 0x01},
		{OpCode::REM,    "rem",    F::R, U::DIVIDER, 0x33, 6, 0x01},
		{OpCode::REMU,   "remu",   F::R, U::DIVIDER, 0x33, 7, 0x01},

		{OpCode::FENCE,  "fence",  F::SYSTEM, U::NONE, 0x0f, 0, 0},
		{OpCode::ECALL,  "ecall",  F::SYSTEM, U::NONE, 0x73, 0, 0},
		{OpCode::EBREAK, "ebreak", F::SYSTEM, U::NONE, 0x73, 0, 1},

		{OpCode::CSRRW,  "csrrw",  F::CSR,  U::NONE, 0x73, 1, 0},
		{OpCode::CSRRS,  "csrrs",  F::CSR,  U::NONE, 0x73, 2, 0},
		{OpCode::CSRRC,  "csrrc",  F::CSR,  U::NONE, 0x73, 3, 0},
		{OpCode::CSRRWI, "csrrwi", F::CSRI, U::NONE, 0x73, 5, 0},
		{OpCode::CSRRSI, "csrrsi", F::CSRI, U::NONE, 0x73, 6, 0},
		{OpCode::CSRRCI, "csrrci", F::CSRI, U::NONE, 0x73, 7, 0},

		{OpCode::FMADD_S,   "fmadd.s",   F::R4, U::FP_MULTIPLIER, 0x43, HAS_ROUNDING, 0, "ffff"},
		{OpCode::FMSUB_S,   "fmsub.s",   F::R4, U::FP_MULTIPLIER, 0x47, HAS_ROUNDING, 0, "ffff"},
		{OpCode::FNMSUB_S,  "fnmsub.s",  F::R4, U::FP_MULTIPLIER, 0x4b, HAS_ROUNDING, 0, "ffff"},
		{OpCode::FNMADD_S,  "fnmadd.s",  F::R4, U::FP_MULTIPLIER, 0x4f, HAS_ROUNDING, 0, "ffff"},

		{OpCode::FADD_S,    "fadd.s",    F::R,  U::FP_ADDER,      0x53, HAS_ROUNDING, 0x00, "fff"},
		{OpCode::FSUB_S,    "fsub.s",    F::R,  U::FP_ADDER,      0x53, HAS_ROUNDING, 0x04, "fff"},
		{OpCode::FMUL_S,    "fmul.s",    F::R,  U::FP_MULTIPLIER, 0x53, HAS_ROUNDING, 0x08, "fff"},
		{OpCode::FDIV_S,    "fdiv.s",    F::R,  U::FP_DIVIDER,    0x53, HAS_ROUNDING, 0x0c, "fff"},
		{OpCode::FSQRT_S,   "fsqrt.s",   F::R2, U::FP_DIVIDER,    0x53, HAS_ROUNDING, 0x2c, "ff"},

		{OpCode::FSGNJ_S,   "fsgnj.s",   F::R,  U::FP_ADDER, 0x53, 0, 0x10, "fff"},
		{OpCode::FSGNJN_S,  "fsgnjn.s",  F::R,  U::FP_ADDER, 0x53, 1, 0x10, "fff"},
		{OpCode::FSGNJX_S,  "fsgnjx.s",  F::R,  U::FP_ADDER, 0x53, 2, 0x10, "fff"},
		{OpCode::FMIN_S,    "fmin.s",    F::R,  U::FP_ADDER, 0x53, 0, 0x14, "fff"},
		{OpCode::FMAX_S,    "fmax.s",    F::R,  U::FP_ADDER, 0x53, 1, 0x14, "fff"},
		{OpCode::FEQ_S,     "feq.s",     F::R,  U::FP_ADDER, 0x53, 2, 0x50, "xff"},
		{OpCode::FLT_S,     "flt.s",     F::R,  U::FP_ADDER, 0x53, 1, 0x50, "xff"},
		{OpCode::FLE_S,     "fle.s",     F::R,  U::FP_ADDER, 0x53, 0, 0x50, "xff"},
		{OpCode::FCLASS_S,  "fclass.s",  F::R2, U::FP_ADDER, 0x53, 1, 0x70, "xf"},

		{OpCode::FCVT_W_S,  "fcvt.w.s",  F::R2, U::FP_ADDER, 0x53, HAS_ROUNDING, 0x60, "xf", 0},
		{OpCode::FCVT_WU_S, "fcvt.wu.s", F::R2, U::FP_ADDER, 0x53, HAS_ROUNDING, 0x60, "xf", 1},
		{OpCode::FCVT_S_W,  "fcvt.s.w",  F::R2, U::FP_ADDER, 0x53, HAS_ROUNDING, 0x68, "fx", 0},
		{OpCode::FCVT_S_WU, "fcvt.s.wu", F::R2, U::FP_ADDER, 0x53, HAS_ROUNDING, 0x68, "fx", 1},
		{OpCode::FMV_X_W,   "fmv.x.w",   F::R2, U::FP_ADDER, 0x53, 0, 0x70, "xf"},
		{OpCode::FMV_W_X,   "fmv.w.x",   F::R2, U::FP_ADDER, 0x53, 0, 0x78, "fx"},
	};
	return ops;
}
// clang-format on

const OpInfo *findOp(OpCode op) {
	return op == OpCode::ILLEGAL ? nullptr : &allOps()[(int)op]; // the table is in enum order
}

const OpInfo *findOp(const std::string &name) {
	static const std::map<std::string, const OpInfo *> by_name = [] {
		std::map<std::string, const OpInfo *> names;
		for (const OpInfo &info : allOps()) names[info.name] = &info;
		return names;
	}();
	auto it = by_name.find(name);
	return it == by_name.end() ? nullptr : it->second;
}

UnitType unitFor(OpCode op) {
	const OpInfo *info = findOp(op);
	return info ? info->unit : UnitType::NONE;
}

bool isBranch(OpCode op) {
	return op >= OpCode::BEQ && op <= OpCode::BGEU;
}

bool isJump(OpCode op) {
	return op == OpCode::JAL || op == OpCode::JALR;
}

bool isLoad(OpCode op) {
	return op >= OpCode::LB && op <= OpCode::FLW;
}

bool isStore(OpCode op) {
	return op >= OpCode::SB && op <= OpCode::FSW;
}

bool isFloat(OpCode op) {
	return op >= OpCode::FMADD_S && op <= OpCode::FMV_W_X;
}

bool accessesCsr(OpCode op) {
	return op >= OpCode::CSRRW && op <= OpCode::CSRRCI;
}

int accessSize(OpCode op) {
	switch (op) {
		case OpCode::LB:
		case OpCode::LBU:
		case OpCode::SB: return 1;
		case OpCode::LH:
		case OpCode::LHU:
		case OpCode::SH: return 2;
		case OpCode::LW:
		case OpCode::SW:
		case OpCode::FLW:
		case OpCode::FSW: return 4;
		default: return 0;
	}
}

bool isSerializing(OpCode op) {
	return op == OpCode::ECALL || accessesCsr(op);
}
