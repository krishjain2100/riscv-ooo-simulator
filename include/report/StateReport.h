#pragma once
#include <ostream>
#include "core/Processor.h"
#include "program/Program.h"

// What the program left behind
void printOutcome(std::ostream &out, const Processor &cpu, const Program &program);
void printRegisters(std::ostream &out, const std::vector<int32_t> &registers);
void printData(std::ostream &out, const MemorySystem &memory, const Program &program); // by label
