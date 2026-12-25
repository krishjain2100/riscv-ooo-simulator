#include "fuzz/Generator.h"
#include <algorithm>
#include "isa/Csr.h"
#include "isa/Encoding.h"
#include "isa/OpInfo.h"

namespace {

constexpr uint32_t DATA = 0x400, CODE = 0x1000;

constexpr int INNER_LINK = 5, OUTER_LINK = 1; // return addresses of the two functions
constexpr int LOOP_COUNT = 8;
constexpr int NOT_ZERO = 9;
constexpr int A0 = 10, A1 = 11, A2 = 12, A7 = 17; // for system calls
constexpr int DATA_POINTER = 18;
constexpr int FUNCTION_POINTER = 19; // to the outer function

void append(std::vector<uint8_t> &bytes, uint32_t word) {
	for (int i = 0; i < 4; i++) bytes.push_back((uint8_t)(word >> (8 * i)));
}

} // namespace

const std::vector<Generator::Kind> Generator::KINDS = {
	{230, &Generator::addRegisterOp},
	{150, &Generator::addImmediateOp},
	{50, &Generator::addShift},
	{30, &Generator::addUpperImmediate},
	{50, &Generator::addMultiply},
	{30, &Generator::addDivide},
	{150, &Generator::addLoad},
	{140, &Generator::addStore},
	{110, &Generator::addBranch},
	{50, &Generator::addJump},
	{2, &Generator::addFence},
	{4, &Generator::addCounterRead},
	{2, &Generator::addWildJump},
	{2, &Generator::addWildInstruction},
	{50, &Generator::addFloatLoad},
	{35, &Generator::addFloatStore},
	{20, &Generator::addFloatState},
	{145, &Generator::addFloatOp},
};

const std::vector<OpCode> &floatOps() {
	static const std::vector<OpCode> ops = [] {
		std::vector<OpCode> found;
		for (const OpInfo &info : allOps()) {
			if (isFloat(info.op)) found.push_back(info.op);
		}
		return found;
	}();
	return ops;
}

Program Generator::generate() {
	add(OpCode::JAL, 0, -1, -1, 0); // to the main program, once it is known where that is
	const int inner = addInnerFunction();
	const int outer = addOuterFunction(inner);

	Instruction jump;
	jump.op = OpCode::JAL;
	jump.dest = 0;
	jump.imm = 4 * (int32_t)code_.size();
	code_[0] = encode(jump);

	addSetup(outer);
	addLoop(inner, outer);
	addEnding();
	return finish();
}

int Generator::addInnerFunction() {
	const int start = (int)code_.size();
	addBlock(random_.range(1, 8), INNER_LINK);
	add(OpCode::JALR, 0, INNER_LINK, -1, 0);
	return start;
}

int Generator::addOuterFunction(int inner) {
	const int start = (int)code_.size();
	addBlock(random_.range(1, 6), OUTER_LINK);
	if (random_.chance(2)) add(OpCode::JAL, INNER_LINK, -1, -1, distanceTo(inner));
	addBlock(random_.range(1, 6), OUTER_LINK);
	add(OpCode::JALR, 0, OUTER_LINK, -1, 0);
	return start;
}

void Generator::addSetup(int outer) {
	add(OpCode::ADDI, LOOP_COUNT, 0, -1, random_.range(1, 6));
	add(OpCode::ADDI, NOT_ZERO, 0, -1, random_.pick<int>({3, -1, 7}));
	add(OpCode::ADDI, DATA_POINTER, 0, -1, DATA);
	const int32_t distance = distanceTo(outer); // from the auipc
	add(OpCode::AUIPC, FUNCTION_POINTER, -1, -1, 0);
	add(OpCode::ADDI, FUNCTION_POINTER, FUNCTION_POINTER, -1, distance);
	for (int i = 1; i <= 4; i++) add(OpCode::LW, i, DATA_POINTER, -1, 4 * i);
	for (int i = 0; i <= 5; i++) add(OpCode::FLW, i, DATA_POINTER, -1, 4 * i - 8);
}

void Generator::addLoop(int inner, int outer) {
	const int start = (int)code_.size();
	const int blocks = random_.range(1, 4);
	for (int block = 0; block < blocks; block++) {
		addBlock(random_.range(1, 15), 0);
		switch (random_.range(0, 5)) {
			case 0: add(OpCode::JAL, OUTER_LINK, -1, -1, distanceTo(outer)); break;
			case 1: add(OpCode::JAL, INNER_LINK, -1, -1, distanceTo(inner)); break;
			case 2: add(OpCode::JALR, OUTER_LINK, FUNCTION_POINTER, -1, 0); break;
			case 3: addPrint(); break;
			default: break;
		}
	}
	add(OpCode::ADDI, LOOP_COUNT, LOOP_COUNT, -1, -1);
	add(OpCode::BNE, -1, LOOP_COUNT, 0, distanceTo(start));
}

// Writes some of the data, or rarely makes a system call that doesn't exist
void Generator::addPrint() {
	add(OpCode::ADDI, A7, 0, -1, random_.chance(40) ? 5 : 64);
	add(OpCode::ADDI, A0, 0, -1, 1);
	add(OpCode::ADDI, A1, DATA_POINTER, -1, random_.range(-8, 8));
	add(OpCode::ADDI, A2, 0, -1, random_.range(0, 12));
	add(OpCode::ECALL, -1, -1, -1, 0);
}

void Generator::addEnding() {
	if (random_.chance(2)) {
		add(OpCode::ADDI, A7, 0, -1, random_.pick<int>({93, 94}));
		add(OpCode::ADDI, A0, 2, -1, 0);
		add(OpCode::ECALL, -1, -1, -1, 0);
	}
	add(OpCode::EBREAK, -1, -1, -1, 0);
}

Program Generator::finish() {
	Segment text = {CODE, {}}, data = {0, {}};
	for (uint32_t word : code_) append(text.bytes, word);
	for (uint32_t i = 0; i < 2 * DATA; i += 4)
		append(data.bytes, random_.chance(2) ? random_.bits() : random_.floatBits());

	Program program;
	program.entry = CODE;
	program.end = CODE + text.bytes.size();
	program.segments = {text, data};
	return program;
}

void Generator::add(const Instruction &inst) {
	code_.push_back(encode(inst));
}

void Generator::add(OpCode op, int dest, int src1, int src2, int32_t imm) {
	Instruction inst;
	inst.op = op;
	inst.dest = dest;
	inst.src1 = src1;
	inst.src2 = src2;
	inst.imm = imm;
	add(inst);
}

void Generator::addCsr(OpCode op, int dest, int csr, int src1, int32_t imm) {
	Instruction inst;
	inst.op = op;
	inst.dest = dest;
	inst.csr = csr;
	inst.src1 = src1;
	inst.imm = imm;
	add(inst);
}

// Never changes `link`, a register that must be kept, unless it is 0
void Generator::addBlock(int length, int link) {
	for (int left = length; left > 0; left--) addRandom(left, link);
}

void Generator::addRandom(int left, int link) {
	Choice choice;
	choice.dest = random_.range(0, 7);
	choice.a = random_.range(0, 7);
	choice.b = random_.range(0, 7);
	choice.left = left;
	if (choice.dest == link) choice.dest = 0;

	int total = 0;
	for (const Kind &kind : KINDS) total += kind.weight;
	int which = random_.range(0, total - 1);
	choice.base = random_.chance(60) ? choice.a : DATA_POINTER; // rarely any address at all
	for (const Kind &kind : KINDS) {
		if (which < kind.weight) {
			(this->*kind.add)(choice);
			return;
		}
		which -= kind.weight;
	}
}

void Generator::addRegisterOp(const Choice &c) {
	OpCode op = random_.pick<OpCode>({OpCode::ADD, OpCode::SUB, OpCode::SLL, OpCode::SLT, OpCode::SLTU,
		OpCode::XOR, OpCode::SRL, OpCode::SRA, OpCode::OR, OpCode::AND});
	add(op, c.dest, c.a, c.b, 0);
}

void Generator::addImmediateOp(const Choice &c) {
	OpCode op = random_.pick<OpCode>(
		{OpCode::ADDI, OpCode::SLTI, OpCode::SLTIU, OpCode::XORI, OpCode::ORI, OpCode::ANDI});
	add(op, c.dest, c.a, -1, random_.chance(4) ? random_.range(-2048, 2047) : random_.range(-20, 20));
}

void Generator::addShift(const Choice &c) {
	OpCode op = random_.pick<OpCode>({OpCode::SLLI, OpCode::SRLI, OpCode::SRAI});
	add(op, c.dest, c.a, -1, random_.range(0, 31));
}

void Generator::addUpperImmediate(const Choice &c) {
	OpCode op = random_.pick<OpCode>({OpCode::LUI, OpCode::AUIPC});
	add(op, c.dest, -1, -1, (int32_t)(random_.bits() & 0xfffff000));
}

void Generator::addMultiply(const Choice &c) {
	OpCode op = random_.pick<OpCode>({OpCode::MUL, OpCode::MULH, OpCode::MULHSU, OpCode::MULHU});
	add(op, c.dest, c.a, c.b, 0);
}

void Generator::addDivide(const Choice &c) {
	OpCode op = random_.pick<OpCode>({OpCode::DIV, OpCode::DIVU, OpCode::REM, OpCode::REMU});
	add(op, c.dest, c.a, random_.chance(2) ? NOT_ZERO : c.b, 0);
}

// Few addresses, so that overlaps between loads and stores are common. Sometimes ones that
// compete for the same cache set, and rarely a misaligned one.
int32_t Generator::randomOffset(int size) {
	int offset;
	if (random_.range(0, 2) != 0) {
		offset = random_.range(-8, 15);
	} else {
		offset = 128 * random_.range(-4, 4);
		offset += random_.range(0, 7);
	}
	return random_.chance(150) ? offset : offset & -size;
}

void Generator::addLoad(const Choice &c) {
	OpCode op =
		random_.pick<OpCode>({OpCode::LB, OpCode::LH, OpCode::LW, OpCode::LW, OpCode::LBU, OpCode::LHU});
	add(op, c.dest, c.base, -1, randomOffset(accessSize(op)));
}

void Generator::addStore(const Choice &c) {
	OpCode op = random_.pick<OpCode>({OpCode::SB, OpCode::SH, OpCode::SW, OpCode::SW});
	add(op, -1, c.base, c.b, randomOffset(accessSize(op)));
}

// Rarely a misaligned one
int32_t Generator::randomForward(int most) {
	int32_t distance = 4 * random_.range(1, most);
	return random_.chance(100) ? distance - 2 : distance;
}

void Generator::addBranch(const Choice &c) {
	OpCode op = random_.pick<OpCode>(
		{OpCode::BEQ, OpCode::BNE, OpCode::BLT, OpCode::BGE, OpCode::BLTU, OpCode::BGEU});
	add(op, -1, c.a, c.b, randomForward(std::min(6, c.left)));
}

void Generator::addJump(const Choice &c) {
	add(OpCode::JAL, c.dest, -1, -1, randomForward(std::min(4, c.left)));
}

void Generator::addFence(const Choice &) {
	add(OpCode::FENCE, -1, -1, -1, 0);
}

void Generator::addCounterRead(const Choice &c) {
	addCsr(OpCode::CSRRS, c.dest, random_.pick<int>({0xc00, 0xc01, 0xc02, 0xc80, 0xc81, 0xc82}), 0, 0);
}

// Almost certainly goes somewhere invalid
void Generator::addWildJump(const Choice &c) {
	add(OpCode::JALR, c.dest, c.a, -1, random_.range(-8, 8));
}

// May not even be an instruction
void Generator::addWildInstruction(const Choice &) {
	code_.push_back(random_.bits());
}

void Generator::addFloatLoad(const Choice &c) {
	add(OpCode::FLW, c.dest, DATA_POINTER, -1, randomOffset(4));
}

void Generator::addFloatStore(const Choice &c) {
	add(OpCode::FSW, -1, DATA_POINTER, c.b, randomOffset(4));
}

void Generator::addFloatState(const Choice &c) {
	const int number = random_.pick<int>({csr::FFLAGS, csr::FRM, csr::FCSR});
	if (random_.chance(20)) { // may set an invalid rounding mode
		OpCode op = random_.pick<OpCode>({OpCode::CSRRW, OpCode::CSRRS, OpCode::CSRRC});
		addCsr(op, c.dest, number, c.a, 0);
	} else if (random_.chance(2)) {
		addCsr(OpCode::CSRRS, c.dest, number, 0, 0);
	} else if (number == csr::FRM) {
		addCsr(OpCode::CSRRWI, c.dest, number, -1, random_.range(0, 4));
	} else {
		OpCode op = random_.pick<OpCode>({OpCode::CSRRWI, OpCode::CSRRSI, OpCode::CSRRCI});
		addCsr(op, c.dest, number, -1, random_.range(0, 31));
	}
}

void Generator::addFloatOp(const Choice &c) {
	Instruction inst;
	inst.op = random_.pick(floatOps());
	inst.src3 = random_.range(0, 7);
	inst.dest = c.dest;
	inst.src1 = c.a;
	inst.src2 = c.b;
	if (findOp(inst.op)->funct3 == HAS_ROUNDING)
		inst.rounding = random_.chance(2) ? ROUND_DYNAMIC : random_.range(0, 4);
	add(inst);
}

ProcessorConfig randomConfig(Random &random) {
	auto upTo = [&](int most) { return random.range(1, most); };
	ProcessorConfig c;
	c.width = upTo(4);
	c.adder.copies = upTo(3);
	c.logic.copies = upTo(3);
	c.rob_size = random.chance(3) ? random.range(13, 64) : upTo(12);
	c.logic.stations = upTo(4);
	c.adder.stations = upTo(4);
	c.multiplier.stations = upTo(3);
	c.divider.stations = upTo(3);
	c.branch.stations = upTo(3);
	c.lsq_size = upTo(5);
	c.logic.latency = upTo(3);
	c.adder.latency = upTo(4);
	c.multiplier.latency = upTo(6);
	c.divider.latency = upTo(7);
	c.branch.latency = upTo(5);
	c.fp_adder.stations = upTo(4);
	c.fp_multiplier.stations = upTo(4);
	c.fp_divider.stations = upTo(3);
	c.fp_adder.latency = upTo(6);
	c.fp_multiplier.latency = upTo(7);
	c.fp_divider.latency = upTo(15);
	c.hit_latency = upTo(4);
	c.memory_latency = upTo(12);
	c.line_size = 4 << random.range(0, 3);
	c.cache_ways = upTo(3);
	c.icache_size = c.line_size * c.cache_ways * upTo(4);
	c.dcache_size = c.line_size * c.cache_ways * upTo(4);
	c.perfect_caches = random.chance(8);
	c.cdb_width = upTo(3);
	c.store_buffer_size = upTo(4);
	c.predictor_size = upTo(16);
	c.btb_size = upTo(16);
	c.ras_size = upTo(4);
	c.checkpoints = upTo(4);
	return c;
}
