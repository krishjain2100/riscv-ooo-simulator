#pragma once
#include <cstdint>
#include <vector>
#include "common/ProcessorConfig.h"
#include "fuzz/Random.h"
#include "isa/Instruction.h"
#include "program/Program.h"

constexpr int GENERATED_MEMORY = 16384; // bytes that the programs need

const std::vector<OpCode> &floatOps(); // every floating point calculation
ProcessorConfig randomConfig(Random &random);

// Writes a program made of a loop of random instructions, which calls two random functions.
// x0-x7 are used at random, except that functions keep their return address (x1 or x5).
// f0-f7 are used at random too. The other registers have the uses listed in Generator.cpp.
class Generator {
public:
	explicit Generator(Random &random) : random_(random) {}
	Program generate();

private:
	// What a random instruction can use
	struct Choice {
		int dest, a, b;
		int base; // address register
		int left; // instructions to the end of the block: jumps only go forward in it
	};
	struct Kind {
		int weight;
		void (Generator::*add)(const Choice &);
	};
	static const std::vector<Kind> KINDS;

	Random &random_;
	std::vector<uint32_t> code_;

	void add(const Instruction &inst);
	void add(OpCode op, int dest, int src1, int src2, int32_t imm);
	void addCsr(OpCode op, int dest, int csr, int src1, int32_t imm);
	int32_t distanceTo(int index) const { return 4 * (index - (int)code_.size()); }

	// The parts of a program. The functions return the index of their first instruction.
	int addInnerFunction();
	int addOuterFunction(int inner);
	void addSetup(int outer);
	void addLoop(int inner, int outer);
	void addPrint();
	void addEnding();
	Program finish();

	void addBlock(int length, int link);
	void addRandom(int left, int link);
	void addRegisterOp(const Choice &c);
	void addImmediateOp(const Choice &c);
	void addShift(const Choice &c);
	void addUpperImmediate(const Choice &c);
	void addMultiply(const Choice &c);
	void addDivide(const Choice &c);
	void addLoad(const Choice &c);
	void addStore(const Choice &c);
	void addBranch(const Choice &c);
	void addJump(const Choice &c);
	void addFence(const Choice &c);
	void addCounterRead(const Choice &c);
	void addWildJump(const Choice &c);
	void addWildInstruction(const Choice &c);
	void addFloatLoad(const Choice &c);
	void addFloatStore(const Choice &c);
	void addFloatState(const Choice &c);
	void addFloatOp(const Choice &c);

	int32_t randomOffset(int size);
	int32_t randomForward(int most);
};
