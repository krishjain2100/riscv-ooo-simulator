#pragma once
#include <cstdint>

// The bytes that a store writes. A size of 0 overlaps with nothing.
struct Store {
	uint32_t address = 0;
	uint32_t value = 0;
	int size = 0;

	bool overlaps(uint32_t other, int other_size) const {
		return other < address + size && address < other + other_size;
	}
	bool covers(uint32_t other, int other_size) const {
		return address <= other && other + other_size <= address + size;
	}
};
