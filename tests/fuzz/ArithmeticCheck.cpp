#include "fuzz/ArithmeticCheck.h"
#include <iostream>
#include "fuzz/Generator.h"
#include "fuzz/Reference.h"
#include "isa/Encoding.h"
#include "isa/FloatingPoint.h"
#include "isa/OpInfo.h"

namespace {

struct Calculation {
	Instruction inst;
	uint32_t a, b, c;
};

Calculation randomCalculation(Random &random) {
	Calculation calculation;
	Instruction &inst = calculation.inst;
	inst.op = random.pick(floatOps());
	inst.dest = inst.src1 = 1;
	inst.src2 = 2;
	inst.src3 = 3;
	if (findOp(inst.op)->funct3 == HAS_ROUNDING) inst.rounding = random.range(0, 4);
	calculation.a = random.floatBits();
	calculation.b = random.floatBits();
	calculation.c = random.floatBits();
	return calculation;
}

FloatResult expectedResult(const Calculation &calculation, Reference &reference) {
	const uint32_t word = encode(calculation.inst);
	for (int i = 0; i < 4; i++) reference.memory[i] = (uint8_t)(word >> (8 * i));
	reference.x[1] = reference.f[1] = calculation.a;
	reference.f[2] = calculation.b;
	reference.f[3] = calculation.c;
	reference.fflags = reference.pc = 0;
	if (!reference.step()) return {0, -1};
	const bool to_float = findOp(calculation.inst.op)->registers[0] == 'f';
	return {(int32_t)(to_float ? reference.f[1] : reference.x[1]), (int)reference.fflags};
}

void printDifference(const Calculation &calculation, const FloatResult &result, const FloatResult &expected) {
	const Instruction &inst = calculation.inst;
	std::cout << "FAIL  " << findOp(inst.op)->name << " with rounding mode " << inst.rounding << std::hex
			  << " of " << calculation.a << ", " << calculation.b << ", " << calculation.c << " gave "
			  << result.value << " and flags " << result.flags << ", not " << expected.value << " and "
			  << expected.flags << std::dec << "\n";
}

} // namespace

bool checkArithmetic(Random &random, int count) {
	Reference reference(Program(), 4);
	for (int i = 0; i < count; i++) {
		const Calculation calculation = randomCalculation(random);
		const FloatResult result = calculateFloat(
			calculation.inst, (int32_t)calculation.a, (int32_t)calculation.b, (int32_t)calculation.c);
		const FloatResult expected = expectedResult(calculation, reference);
		if (result.value == expected.value && result.flags == expected.flags) continue;
		printDifference(calculation, result, expected);
		return false;
	}
	return true;
}
