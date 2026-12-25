#pragma once
#include <cstdint>
#include <vector>
#include "common/ProcessorConfig.h"
#include "memory/Cache.h"
#include "memory/MemoryPort.h"
#include "program/Program.h"

// Main memory, and the two caches that share it
class MemorySystem {
public:
	explicit MemorySystem(const ProcessorConfig &config);
	MemorySystem(const MemorySystem &) = delete; // the caches point into it
	MemorySystem &operator=(const MemorySystem &) = delete;

	void load(const Program &program); // throws std::runtime_error if it does not fit
	void tick();                       // once per cycle

	uint32_t size() const { return (uint32_t)bytes_.size(); }
	Cache &icache() { return icache_; }
	Cache &dcache() { return dcache_; }

	// The newest values, wherever they are, without using the caches
	uint8_t byteAt(uint32_t address) const;
	int32_t wordAt(uint32_t address) const;
	std::vector<uint8_t> contents() const;

private:
	std::vector<uint8_t> bytes_; // the data cache can hold newer values
	Cache icache_;
	Cache dcache_;
	MemoryPort port_;
	bool preload_;
};
