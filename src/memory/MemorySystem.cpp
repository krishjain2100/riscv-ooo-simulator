#include "memory/MemorySystem.h"
#include <algorithm>
#include <stdexcept>
#include <string>

// Perfect caches are large enough for all of memory, and loaded before the first cycle
static int cacheSize(const ProcessorConfig &config, int size) {
	if (!config.perfect_caches) return size;
	int set_size = config.line_size * config.cache_ways;
	return (config.memory_size + config.line_size - 1) / config.line_size * set_size;
}

MemorySystem::MemorySystem(const ProcessorConfig &config)
	: bytes_(config.memory_size, 0),
	  icache_(&bytes_, cacheSize(config, config.icache_size), config.line_size, config.cache_ways),
	  dcache_(&bytes_, cacheSize(config, config.dcache_size), config.line_size, config.cache_ways),
	  port_(config.memory_latency), preload_(config.perfect_caches) {}

void MemorySystem::load(const Program &program) {
	if (program.end > bytes_.size()) {
		throw std::runtime_error(
			"the program does not fit in memory (" + std::to_string(bytes_.size()) + " bytes)");
	}
	for (const Segment &segment : program.segments) {
		std::copy(segment.bytes.begin(), segment.bytes.end(), bytes_.begin() + segment.address);
	}
	if (preload_) {
		icache_.preload();
		dcache_.preload();
	}
}

void MemorySystem::tick() {
	port_.tick(dcache_, icache_);
}

uint8_t MemorySystem::byteAt(uint32_t address) const {
	return dcache_.peek(address);
}

int32_t MemorySystem::wordAt(uint32_t address) const {
	uint32_t word = 0;
	for (int i = 0; i < 4; i++) word |= (uint32_t)byteAt(address + i) << (8 * i);
	return (int32_t)word;
}

std::vector<uint8_t> MemorySystem::contents() const {
	std::vector<uint8_t> copy = bytes_;
	dcache_.copyChangesTo(copy);
	return copy;
}
