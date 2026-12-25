#pragma once
#include "fuzz/Random.h"

// Compares single floating point instructions with the reference, which covers far more numbers
// than programs can. Prints the first difference and returns false if there is one.
bool checkArithmetic(Random &random, int count);
