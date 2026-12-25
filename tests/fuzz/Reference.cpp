#include "fuzz/Reference.h"
#include <algorithm>
#include "fuzz/HostFloat.h"

static uint32_t signExtend(uint32_t value, int bits) {
	return (uint32_t)((int32_t)(value << (32 - bits)) >> (32 - bits));
}

Reference::Fields::Fields(uint32_t w)
	: word(w), opcode(w & 127), rd(w >> 7 & 31), funct3(w >> 12 & 7), rs1(w >> 15 & 31), rs2(w >> 20 & 31),
	  funct7(w >> 25), imm_i(signExtend(w >> 20, 12)), imm_s(signExtend(funct7 << 5 | rd, 12)),
	  imm_b(signExtend((w >> 8 & 15) << 1 | (w >> 25 & 63) << 5 | (w >> 7 & 1) << 11 | (w >> 31) << 12, 13)),
	  imm_j(signExtend(
		  (w >> 21 & 0x3ff) << 1 | (w >> 20 & 1) << 11 | (w >> 12 & 0xff) << 12 | (w >> 31) << 20, 21)) {}

Reference::Reference(const Program &program, int memory_size, std::vector<int> clock)
	: pc(program.entry), memory(memory_size, 0), clock_(std::move(clock)), stored_(memory_size, false) {
	for (const Segment &segment : program.segments) {
		std::copy(segment.bytes.begin(), segment.bytes.end(), memory.begin() + segment.address);
	}
}

void Reference::run(long long limit) {
	while (end == End::RUNNING) {
		if (executed >= limit) end = End::TOO_LONG;
		else if (runsChangedCode()) end = End::CHANGED_CODE;
		else if (!step()) end = End::TRAPPED;
		else executed++;
	}
}

bool Reference::step() {
	if (pc % 4 != 0 || pc > memory.size() - 4) return false;
	const Fields in(load(pc, 4));
	Effect effect = {pc + 4, {}};
	if (!execute(in, effect)) return false;
	if (effect.next_pc % 4 != 0) return false; // the jump itself is at fault
	if (effect.result && in.rd != 0) x[in.rd] = *effect.result;
	pc = effect.next_pc;
	return true;
}

bool Reference::runsChangedCode() const {
	if (pc > memory.size() - 4) return false;
	return stored_[pc] || stored_[pc + 1] || stored_[pc + 2] || stored_[pc + 3];
}

bool Reference::accessible(uint32_t address, int size) const {
	return address % size == 0 && (uint64_t)address + size <= memory.size();
}

uint32_t Reference::load(uint32_t address, int size) const {
	uint32_t value = 0;
	for (int i = size - 1; i >= 0; i--) value = value << 8 | memory[address + i];
	return value;
}

void Reference::store(uint32_t address, uint32_t value, int size) {
	for (int i = 0; i < size; i++) {
		memory[address + i] = (uint8_t)(value >> (8 * i));
		stored_[address + i] = true;
	}
}

bool Reference::execute(const Fields &in, Effect &effect) {
	switch (in.opcode) {
		case 0x37: effect.result = in.word & 0xfffff000; return true;        // lui
		case 0x17: effect.result = pc + (in.word & 0xfffff000); return true; // auipc
		case 0x6f:                                                           // jal
			effect = {pc + in.imm_j, pc + 4};
			return true;
		case 0x67: // jalr
			effect = {(x[in.rs1] + in.imm_i) & 0xfffffffe, pc + 4};
			return in.funct3 == 0;
		case 0x63: return branch(in, effect);
		case 0x03: return loadInteger(in, effect);
		case 0x23: return storeInteger(in);
		case 0x07: return loadFloat(in);
		case 0x27: return storeFloat(in);
		case 0x13: return withImmediate(in, effect);
		case 0x33: return withRegisters(in, effect);
		case 0x0f: return in.funct3 == 0; // fence: nothing else shares this memory
		case 0x43:
		case 0x47:
		case 0x4b:
		case 0x4f:
		case 0x53: return floatingPoint(in, effect);
		case 0x73: return system(in, effect);
		default: return false;
	}
}

bool Reference::branch(const Fields &in, Effect &effect) const {
	const uint32_t a = x[in.rs1], b = x[in.rs2];
	bool taken;
	switch (in.funct3) {
		case 0: taken = a == b; break;
		case 1: taken = a != b; break;
		case 4: taken = (int32_t)a < (int32_t)b; break;
		case 5: taken = (int32_t)a >= (int32_t)b; break;
		case 6: taken = a < b; break;
		case 7: taken = a >= b; break;
		default: return false;
	}
	if (taken) effect.next_pc = pc + in.imm_b;
	return true;
}

bool Reference::loadInteger(const Fields &in, Effect &effect) const {
	if (in.funct3 == 3 || in.funct3 > 5) return false;
	const int size = 1 << (in.funct3 & 3);
	const uint32_t address = x[in.rs1] + in.imm_i;
	if (!accessible(address, size)) return false;
	const uint32_t value = load(address, size);
	const bool is_signed = in.funct3 < 4;
	effect.result = is_signed ? signExtend(value, 8 * size) : value;
	return true;
}

bool Reference::storeInteger(const Fields &in) {
	const int size = 1 << in.funct3;
	const uint32_t address = x[in.rs1] + in.imm_s;
	if (in.funct3 > 2 || !accessible(address, size)) return false;
	store(address, x[in.rs2], size);
	return true;
}

bool Reference::loadFloat(const Fields &in) {
	const uint32_t address = x[in.rs1] + in.imm_i;
	if (in.funct3 != 2 || !accessible(address, 4)) return false;
	f[in.rd] = load(address, 4);
	return true;
}

bool Reference::storeFloat(const Fields &in) {
	const uint32_t address = x[in.rs1] + in.imm_s;
	if (in.funct3 != 2 || !accessible(address, 4)) return false;
	store(address, f[in.rs2], 4);
	return true;
}

// The operations that work on both an immediate and a register. `alternate` picks sub and sra.
static uint32_t basic(uint32_t funct3, bool alternate, uint32_t a, uint32_t b) {
	switch (funct3) {
		case 0: return alternate ? a - b : a + b;
		case 1: return a << (b & 31);
		case 2: return (int32_t)a < (int32_t)b;
		case 3: return a < b;
		case 4: return a ^ b;
		case 5: return alternate ? (uint32_t)((int32_t)a >> (b & 31)) : a >> (b & 31);
		case 6: return a | b;
		default: return a & b;
	}
}

static uint32_t multiplyOrDivide(uint32_t funct3, uint32_t a, uint32_t b) {
	const int64_t sa = (int32_t)a, sb = (int32_t)b, ub = b;
	switch (funct3) {
		case 0: return a * b;
		case 1: return (uint32_t)((sa * sb) >> 32);
		case 2: return (uint32_t)((sa * ub) >> 32);
		case 3: return (uint32_t)(((uint64_t)a * b) >> 32);
		// 64 bits hold every result, so only division by zero is special
		case 4: return b ? (uint32_t)(sa / sb) : 0xffffffff;
		case 5: return b ? a / b : 0xffffffff;
		case 6: return b ? (uint32_t)(sa % sb) : a;
		default: return b ? a % b : a;
	}
}

bool Reference::withImmediate(const Fields &in, Effect &effect) const {
	const bool right_shift = in.funct3 == 5, shift = in.funct3 == 1 || right_shift;
	const bool alternate = right_shift && in.funct7 == 0x20;
	if (shift && in.funct7 != 0 && !alternate) return false;
	effect.result = basic(in.funct3, alternate, x[in.rs1], in.imm_i);
	return true;
}

bool Reference::withRegisters(const Fields &in, Effect &effect) const {
	const uint32_t a = x[in.rs1], b = x[in.rs2];
	const bool alternate = in.funct7 == 0x20 && (in.funct3 == 0 || in.funct3 == 5);
	if (in.funct7 == 1) effect.result = multiplyOrDivide(in.funct3, a, b);
	else if (in.funct7 == 0 || alternate) effect.result = basic(in.funct3, alternate, a, b);
	else return false;
	return true;
}

bool Reference::floatingPoint(const Fields &in, Effect &effect) {
	const std::optional<HostResult> host = runOnHost(in.word, x[in.rs1], f, frm);
	if (!host) return false;
	fflags |= host->flags;
	if (host->to_integer) effect.result = host->value;
	else f[in.rd] = host->value;
	return true;
}

bool Reference::system(const Fields &in, Effect &effect) {
	if (in.word == 0x00100073) { // ebreak
		end = End::STOPPED;
		return true;
	}
	if (in.word == 0x00000073) return systemCall();
	if ((in.funct3 & 3) == 0) return false;

	const uint32_t number = in.word >> 20;
	if (number < 1 || number > 3) return readCounter(in, effect);
	effect.result = accessFloatState(in);
	return true;
}

// Reads and writes fflags (1), frm (2) or both together (3)
uint32_t Reference::accessFloatState(const Fields &in) {
	const uint32_t number = in.word >> 20, operand = in.funct3 & 4 ? in.rs1 : x[in.rs1];
	const uint32_t old = number == 1 ? fflags : number == 2 ? frm : frm << 5 | fflags;
	uint32_t value;
	switch (in.funct3 & 3) {
		case 1: value = operand; break;
		case 2: value = old | operand; break;
		default: value = old & ~operand; break;
	}
	if (number != 2) fflags = value & 31;
	if (number != 1) frm = (number == 2 ? value : value >> 5) & 7;
	return old;
}

bool Reference::readCounter(const Fields &in, Effect &effect) {
	const uint32_t number = in.word >> 20, counter = number & 0xf7f;
	const bool writes = (in.funct3 & 3) == 1 || in.rs1 != 0;
	if (writes || counter < 0xc00 || counter > 0xc02) return false;
	const uint64_t cycle = counter_reads < (int)clock_.size() ? clock_[counter_reads] : 0;
	const uint64_t count = counter == 0xc02 ? (uint64_t)executed : cycle;
	counter_reads++;
	effect.result = (uint32_t)(number & 0x80 ? count >> 32 : count);
	return true;
}

bool Reference::systemCall() {
	const uint32_t number = x[17], a0 = x[10], a1 = x[11], a2 = x[12];
	if (number == 93 || number == 94) { // exit
		end = End::EXITED;
		exit_code = (int32_t)a0;
		return true;
	}
	if (number != 64 || (uint64_t)a1 + a2 > memory.size()) return false;
	output.append(memory.begin() + a1, memory.begin() + a1 + a2);
	x[10] = a2;
	return true;
}
