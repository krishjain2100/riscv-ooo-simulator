#pragma once
#include <cstdint>
#include <vector>
#include "program/Program.h"

// Throws std::runtime_error if the file is not a program that the processor can run
Program loadElf(const std::vector<uint8_t> &file);
