#include "program/InstructionParser.h"
#include <map>
#include <stdexcept>
#include "isa/Csr.h"
#include "isa/Encoding.h"
#include "isa/OpInfo.h"
#include "program/Operands.h"
#include "common/Text.h"

namespace {

bool isNumber(const std::string &s) {
	return !s.empty() && (std::isdigit((unsigned char)s[0]) || s[0] == '-' || s[0] == '+');
}

class InstructionParser {
public:
	InstructionParser(const std::string &name, const std::string &operands)
		: name_(name), operands_(splitList(operands)) {}

	std::vector<ParsedInstruction> parse() {
		bool is_shorthand = readBranchShorthand() || readJumpShorthand() || readConstantShorthand()
			|| readIntegerShorthand() || readCsrShorthand() || readFloatShorthand();
		if (!is_shorthand) readInstruction();
		return std::move(parsed_);
	}

private:
	std::string name_;
	std::vector<std::string> operands_;
	std::vector<ParsedInstruction> parsed_;

	int reg(int i) const { return parseRegister(operands_[i]); }
	int floatReg(int i) const { return parseFloatRegister(operands_[i]); }
	void expectOperands(size_t count) const;

	void add(OpCode op, int dest, int src1, int src2, int32_t imm);
	void addLabelled(OpCode op, int dest, int src1, LabelUse use, const std::string &label);
	void addJump(OpCode op, int dest, int src1, int src2, const std::string &target);
	void addMemory(OpCode op, int value_reg, const std::string &operand);
	void addCsr(OpCode op, int dest, int number, int src1, int32_t imm = 0);

	// Names that stand for other instructions. Each returns false if this isn't one of its names.
	bool readBranchShorthand();
	bool readJumpShorthand();
	bool readConstantShorthand();
	bool readIntegerShorthand();
	bool readCsrShorthand();
	bool readFloatShorthand();

	void readInstruction();
	int takeRounding();
};

void InstructionParser::expectOperands(size_t count) const {
	if (operands_.size() == count) return;
	throw std::runtime_error(
		"expected " + std::to_string(count) + " operands, got " + std::to_string(operands_.size()));
}

void InstructionParser::add(OpCode op, int dest, int src1, int src2, int32_t imm) {
	Instruction inst;
	inst.op = op;
	inst.dest = dest;
	inst.src1 = src1;
	inst.src2 = src2;
	inst.imm = imm;
	parsed_.push_back({inst, LabelUse::NONE, ""});
}

void InstructionParser::addLabelled(OpCode op, int dest, int src1, LabelUse use, const std::string &label) {
	add(op, dest, src1, -1, 0);
	parsed_.back().use = use;
	parsed_.back().label = label;
}

// The target is a label, or a distance in bytes
void InstructionParser::addJump(OpCode op, int dest, int src1, int src2, const std::string &target) {
	add(op, dest, src1, src2, isNumber(target) ? parseInt(target) : 0);
	if (isNumber(target)) return;
	parsed_.back().use = LabelUse::RELATIVE;
	parsed_.back().label = target;
}

// "4(x2)", "A(x2)" or "(x2)"
void InstructionParser::addMemory(OpCode op, int value_reg, const std::string &operand) {
	size_t open = operand.find('('), close = operand.find(')');
	if (open == std::string::npos || close != operand.size() - 1 || close < open) {
		throw std::runtime_error("expected offset(register), got '" + operand + "'");
	}
	std::string offset = operand.substr(0, open);
	int base = parseRegister(operand.substr(open + 1, close - open - 1));
	bool is_number = offset.empty() || isNumber(offset);
	int32_t imm = isNumber(offset) ? parseInt(offset) : 0;
	add(op, isStore(op) ? -1 : value_reg, base, isStore(op) ? value_reg : -1, imm);
	if (is_number) return;
	parsed_.back().use = LabelUse::ABSOLUTE_LOW;
	parsed_.back().label = offset;
}

void InstructionParser::addCsr(OpCode op, int dest, int number, int src1, int32_t imm) {
	add(op, dest, src1, -1, imm);
	Instruction &inst = parsed_.back().inst;
	inst.csr = number;
	if (decode(encode(inst), 0).op == OpCode::ILLEGAL)
		throw std::runtime_error("the counters can only be read");
}

bool InstructionParser::readBranchShorthand() {
	struct Compare {
		OpCode op;
		bool swapped;
	};
	static const std::map<std::string, Compare> with_zero = {
		{"beqz", {OpCode::BEQ, false}},
		{"bnez", {OpCode::BNE, false}},
		{"bltz", {OpCode::BLT, false}},
		{"bgez", {OpCode::BGE, false}},
		{"blez", {OpCode::BGE, true}},
		{"bgtz", {OpCode::BLT, true}},
	};
	static const std::map<std::string, OpCode> swapped = {
		{"bgt", OpCode::BLT},
		{"ble", OpCode::BGE},
		{"bgtu", OpCode::BLTU},
		{"bleu", OpCode::BGEU},
	};

	if (auto found = with_zero.find(name_); found != with_zero.end()) {
		expectOperands(2);
		auto [op, zero_first] = found->second;
		addJump(op, -1, zero_first ? 0 : reg(0), zero_first ? reg(0) : 0, operands_[1]);
	} else if (auto found = swapped.find(name_); found != swapped.end()) {
		expectOperands(3);
		addJump(found->second, -1, reg(1), reg(0), operands_[2]);
	} else {
		return false;
	}
	return true;
}

bool InstructionParser::readJumpShorthand() {
	size_t count = operands_.size();
	if (name_ == "j" || name_ == "call" || (name_ == "jal" && count == 1)) {
		expectOperands(1);
		addJump(OpCode::JAL, name_ == "j" ? 0 : 1, -1, -1, operands_[0]);
	} else if (name_ == "jr" || (name_ == "jalr" && count == 1)) {
		expectOperands(1);
		add(OpCode::JALR, name_ == "jr" ? 0 : 1, reg(0), -1, 0);
	} else if (name_ == "jalr" && count == 3) {
		add(OpCode::JALR, reg(0), reg(1), -1, parseInt(operands_[2]));
	} else if (name_ == "ret") {
		expectOperands(0);
		add(OpCode::JALR, 0, 1, -1, 0);
	} else {
		return false;
	}
	return true;
}

bool InstructionParser::readConstantShorthand() {
	if (name_ == "la") {
		expectOperands(2);
		addLabelled(OpCode::AUIPC, reg(0), -1, LabelUse::ADDRESS_HIGH, operands_[1]);
		addLabelled(OpCode::ADDI, reg(0), reg(0), LabelUse::ADDRESS_LOW, operands_[1]);
		return true;
	}
	if (name_ != "li") return false;

	expectOperands(2);
	int dest = reg(0);
	int32_t value = parseInt(operands_[1]);
	if (value >= -2048 && value <= 2047) {
		add(OpCode::ADDI, dest, 0, -1, value);
		return true;
	}
	// addi adds a signed value, so the upper part is rounded to make up for a negative one
	uint32_t upper = ((uint32_t)value + 0x800) & 0xfffff000;
	int32_t lower = (int32_t)((uint32_t)value - upper);
	add(OpCode::LUI, dest, -1, -1, (int32_t)upper);
	if (lower != 0) add(OpCode::ADDI, dest, dest, -1, lower);
	return true;
}

bool InstructionParser::readIntegerShorthand() {
	static const std::map<std::string, size_t> operand_counts = {
		{"nop", 0},
		{"mv", 2},
		{"not", 2},
		{"neg", 2},
		{"seqz", 2},
		{"snez", 2},
		{"sltz", 2},
		{"sgtz", 2},
	};
	auto found = operand_counts.find(name_);
	if (found == operand_counts.end()) return false;
	expectOperands(found->second);

	if (name_ == "nop") add(OpCode::ADDI, 0, 0, -1, 0);
	else if (name_ == "mv") add(OpCode::ADDI, reg(0), reg(1), -1, 0);
	else if (name_ == "not") add(OpCode::XORI, reg(0), reg(1), -1, -1);
	else if (name_ == "neg") add(OpCode::SUB, reg(0), 0, reg(1), 0);
	else if (name_ == "seqz") add(OpCode::SLTIU, reg(0), reg(1), -1, 1);
	else if (name_ == "snez") add(OpCode::SLTU, reg(0), 0, reg(1), 0);
	else if (name_ == "sltz") add(OpCode::SLT, reg(0), reg(1), 0, 0);
	else add(OpCode::SLT, reg(0), 0, reg(1), 0); // sgtz
	return true;
}

bool InstructionParser::readCsrShorthand() {
	// The part of the control register that names such as frflags and fsrm end with
	static const std::map<std::string, int> float_state = {
		{"flags", csr::FFLAGS},
		{"rm", csr::FRM},
		{"csr", csr::FCSR},
	};
	std::string prefix = name_.substr(0, 2), suffix = name_.size() > 2 ? name_.substr(2) : "";
	auto counter = csr::numbers().find(suffix);

	if (prefix == "rd" && counter != csr::numbers().end()
		&& csr::isCounter(counter->second)) { // rdcycle and so on
		expectOperands(1);
		addCsr(OpCode::CSRRS, reg(0), counter->second, 0);
	} else if (name_ == "csrr") {
		expectOperands(2);
		addCsr(OpCode::CSRRS, reg(0), parseCsr(operands_[1]), 0);
	} else if (name_ == "csrw") {
		expectOperands(2);
		addCsr(OpCode::CSRRW, 0, parseCsr(operands_[0]), reg(1));
	} else if (prefix == "fr" && float_state.count(suffix)) { // read
		expectOperands(1);
		addCsr(OpCode::CSRRS, reg(0), float_state.at(suffix), 0);
	} else if (prefix == "fs"
		&& float_state.count(suffix)) { // write. The first of two operands gets the old value
		bool wants_old = operands_.size() == 2;
		expectOperands(wants_old ? 2 : 1);
		addCsr(OpCode::CSRRW, wants_old ? reg(0) : 0, float_state.at(suffix), reg(wants_old ? 1 : 0));
	} else {
		return false;
	}
	return true;
}

bool InstructionParser::readFloatShorthand() {
	static const std::map<std::string, OpCode> sign_changes = {
		{"fmv.s", OpCode::FSGNJ_S},
		{"fneg.s", OpCode::FSGNJN_S},
		{"fabs.s", OpCode::FSGNJX_S},
	};
	static const std::map<std::string, OpCode> swapped = {{"fgt.s", OpCode::FLT_S}, {"fge.s", OpCode::FLE_S}};

	if (auto found = sign_changes.find(name_); found != sign_changes.end()) {
		expectOperands(2);
		int from = floatReg(1);
		add(found->second, floatReg(0), from, from, 0);
	} else if (auto found = swapped.find(name_); found != swapped.end()) {
		expectOperands(3);
		add(found->second, reg(0), floatReg(2), floatReg(1), 0);
	} else {
		return false;
	}
	return true;
}

// Removes the rounding mode from the end of the operands, if there is one
int InstructionParser::takeRounding() {
	static const std::map<std::string, int> modes = {
		{"rne", ROUND_EVEN},
		{"rtz", ROUND_TO_ZERO},
		{"rdn", ROUND_DOWN},
		{"rup", ROUND_UP},
		{"rmm", ROUND_AWAY},
		{"dyn", ROUND_DYNAMIC},
	};
	auto found = operands_.empty() ? modes.end() : modes.find(operands_.back());
	if (found == modes.end()) return ROUND_DYNAMIC;
	operands_.pop_back();
	return found->second;
}

void InstructionParser::readInstruction() {
	const OpInfo *info = findOp(name_);
	if (!info) throw std::runtime_error("unknown instruction '" + name_ + "'");
	const OpCode op = info->op;
	// Operand 0 is the destination, except in stores and branches, which don't have one
	auto reg = [&](int i, int operand) {
		return info->registers[operand] == 'f' ? floatReg(i) : this->reg(i);
	};
	const bool rounds = info->funct3 == HAS_ROUNDING;
	const int rounding = rounds ? takeRounding() : 0;

	switch (info->format) {
		case Format::R:
			expectOperands(3);
			add(op, reg(0, 0), reg(1, 1), reg(2, 2), 0);
			break;
		case Format::R2:
			expectOperands(2);
			add(op, reg(0, 0), reg(1, 1), -1, 0);
			break;
		case Format::R4:
			expectOperands(4);
			add(op, reg(0, 0), reg(1, 1), reg(2, 2), 0);
			parsed_.back().inst.src3 = reg(3, 3);
			break;
		case Format::I:
		case Format::SHIFT:
			expectOperands(3);
			add(op, reg(0, 0), reg(1, 1), -1, parseInt(operands_[2]));
			break;
		case Format::LOAD:
			expectOperands(2);
			addMemory(op, reg(0, 0), operands_[1]);
			break;
		case Format::S:
			expectOperands(2);
			addMemory(op, reg(0, 2), operands_[1]);
			break;
		case Format::B:
			expectOperands(3);
			addJump(op, -1, reg(0, 1), reg(1, 2), operands_[2]);
			break;
		case Format::J:
			expectOperands(2);
			addJump(op, reg(0, 0), -1, -1, operands_[1]);
			break;
		case Format::U: {
			expectOperands(2);
			int value = parseInt(operands_[1]);
			if (value < 0 || value > 0xfffff) {
				throw std::runtime_error("immediate " + std::to_string(value) + " is outside 0 to 1048575");
			}
			add(op, reg(0, 0), -1, -1, (int32_t)((uint32_t)value << 12));
			break;
		}
		case Format::SYSTEM:
			expectOperands(0);
			add(op, -1, -1, -1, 0);
			break;
		case Format::CSR:
			expectOperands(3);
			addCsr(op, reg(0, 0), parseCsr(operands_[1]), reg(2, 1));
			break;
		case Format::CSRI:
			expectOperands(3);
			addCsr(op, reg(0, 0), parseCsr(operands_[1]), -1, parseInt(operands_[2]));
			break;
	}
	if (rounds) parsed_.back().inst.rounding = rounding;
}

} // namespace

std::vector<ParsedInstruction> parseInstruction(const std::string &name, const std::string &operands) {
	return InstructionParser(name, operands).parse();
}
