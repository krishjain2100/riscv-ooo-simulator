#pragma once
#include <string>
#include "program/Program.h"

// Reads an ELF or assembly file, whichever it is. Throws std::runtime_error if it is not valid.
Program loadProgram(const std::string &filename);
