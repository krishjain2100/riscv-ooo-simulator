#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include "program/Program.h"

// Runs one instruction at a time, straight from the machine code. It deliberately shares no code
// with the simulator: only the layout of a program.
class Reference {
public:
	enum class End { RUNNING, STOPPED, EXITED, TRAPPED, TOO_LONG, CHANGED_CODE };

	// `clock` has the cycle of each counter read, which only the simulator can know
	Reference(const Program &program, int memory_size, std::vector<int> clock = {});

	void run(long long limit); // in instructions
	bool step();               // returns false if the instruction raises an exception

	uint32_t x[32] = {};
	uint32_t f[32] = {}; // bits
	uint32_t fflags = 0;
	uint32_t frm = 0;
	uint32_t pc = 0;
	std::vector<uint8_t> memory;

	long long executed = 0;
	int counter_reads = 0;
	std::string output;
	int exit_code = 0;
	End end = End::RUNNING;

private:
	struct Fields {
		explicit Fields(uint32_t word);
		uint32_t word, opcode, rd, funct3, rs1, rs2, funct7;
		uint32_t imm_i, imm_s, imm_b, imm_j;
	};
	struct Effect {
		uint32_t next_pc;
		std::optional<uint32_t> result; // for rd
	};

	std::vector<int> clock_;
	std::vector<bool> stored_; // bytes that the program changed: running them would need fence.i

	bool runsChangedCode() const;
	bool accessible(uint32_t address, int size) const;
	uint32_t load(uint32_t address, int size) const;
	void store(uint32_t address, uint32_t value, int size);

	// These return false if the instruction raises an exception
	bool execute(const Fields &in, Effect &effect);
	bool branch(const Fields &in, Effect &effect) const;
	bool loadInteger(const Fields &in, Effect &effect) const;
	bool storeInteger(const Fields &in);
	bool loadFloat(const Fields &in);
	bool storeFloat(const Fields &in);
	bool withImmediate(const Fields &in, Effect &effect) const;
	bool withRegisters(const Fields &in, Effect &effect) const;
	bool floatingPoint(const Fields &in, Effect &effect);
	bool system(const Fields &in, Effect &effect);
	uint32_t accessFloatState(const Fields &in);
	bool readCounter(const Fields &in, Effect &effect);
	bool systemCall();
};
