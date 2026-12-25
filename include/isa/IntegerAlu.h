#pragma once
#include <cstdint>
#include "isa/Instruction.h"

// What each integer instruction calculates. FloatingPoint.h does the same for floating point.
int32_t calculateInteger(const Instruction &inst, int32_t a, int32_t b);
uint32_t nextPc(const Instruction &inst, int32_t a, int32_t b); // where a branch or jump goes
int32_t extendLoaded(OpCode op, uint32_t raw);                  // sign- or zero-extends a loaded value
