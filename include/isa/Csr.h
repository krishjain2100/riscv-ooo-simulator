#pragma once
#include <map>
#include <string>

// Control and status registers
namespace csr {

constexpr int FFLAGS = 1, FRM = 2, FCSR = 3; // floating point exceptions, rounding mode, and both together
constexpr int CYCLE = 0xc00, TIME = 0xc01, INSTRET = 0xc02;
constexpr int UPPER_HALF = 0x80; // added to a counter's number for its upper 32 bits

const std::map<std::string, int> &numbers(); // by name
std::string nameOf(int number);              // empty if there is no such register
bool isCounter(int number);                  // these can only be read

} // namespace csr
