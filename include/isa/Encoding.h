#pragma once
#include <cstdint>
#include "isa/Instruction.h"

// Machine code
Instruction decode(uint32_t word, uint32_t pc);
uint32_t encode(const Instruction &inst);
