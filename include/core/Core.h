#pragma once
#include <cstdint>
#include <vector>
#include "backend/CommonDataBus.h"
#include "backend/ExecutionUnits.h"
#include "backend/LoadStoreQueue.h"
#include "backend/RegisterMap.h"
#include "backend/ReorderBuffer.h"
#include "common/ProcessorConfig.h"
#include "common/Stats.h"
#include "core/ControlRegisters.h"
#include "frontend/FrontEnd.h"
#include "memory/MemorySystem.h"
#include "trace/Tracer.h"

// The parts of the processor, which its stages share
struct Core {
	Core(const ProcessorConfig &config, const TraceOptions &trace);
	Core(const Core &) = delete; // the parts refer to each other
	Core &operator=(const Core &) = delete;

	const ProcessorConfig config;
	Stats stats;
	Tracer tracer;
	MemorySystem memory;
	FrontEnd front_end;

	// What the program can see: the results of committed instructions
	std::vector<int32_t> registers; // x0 to x31, then the bits of f0 to f31
	ControlRegisters control;

	RegisterMap register_map;
	ReorderBuffer rob;
	ExecutionUnits units;
	LoadStoreQueue lsq;
	CommonDataBus bus;

	// Discards every instruction that is younger than this branch, and goes back to its checkpoint
	void squashYoungerThan(int rob_tag);
	void squashAll();

private:
	void recordSquash(int kept);
};
