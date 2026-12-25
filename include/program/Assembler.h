#pragma once
#include <istream>
#include "program/Program.h"

// Throws std::runtime_error, with the line number, if the program is not valid
Program assemble(std::istream &in);
