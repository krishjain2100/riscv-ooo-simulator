#pragma once
#include <cstdint>
#include <random>
#include <vector>

class Random {
public:
	explicit Random(unsigned seed) : generator_(seed) {}
	uint32_t bits() { return (uint32_t)generator_(); }
	int range(int lo, int hi) { return lo + (int)(generator_() % (unsigned)(hi - lo + 1)); }
	bool chance(int one_in) { return range(1, one_in) == 1; }
	template <typename T>
	T pick(const std::vector<T> &from) {
		return from[range(0, (int)from.size() - 1)];
	}

	uint32_t floatBits(); // more often than not a float that is awkward to calculate with

private:
	std::mt19937 generator_;
};
