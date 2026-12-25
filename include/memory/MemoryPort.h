#pragma once
#include "memory/Cache.h"

// Main memory moves one line at a time, for either cache
class MemoryPort {
public:
	explicit MemoryPort(int latency);
	void tick(Cache &dcache, Cache &icache); // once per cycle; data goes first

private:
	int latency_;
	Cache *user_ = nullptr;
	int remaining_ = 0;
};
