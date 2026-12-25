#pragma once
#include <string>

// Reads the operands of an instruction. These throw std::runtime_error if the text is not valid.
int parseRegister(const std::string &s);      // "x5", or its name in the calling convention, such as "t0"
int parseFloatRegister(const std::string &s); // "f5" or "ft5". Returns 32 to 63
int parseCsr(const std::string &s);           // "cycle"
