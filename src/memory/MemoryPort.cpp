#include "memory/MemoryPort.h"

MemoryPort::MemoryPort(int latency) : latency_(latency) {}

void MemoryPort::tick(Cache &dcache, Cache &icache) {
	if (user_ == nullptr) {
		if (dcache.needsMemory()) user_ = &dcache;
		else if (icache.needsMemory()) user_ = &icache;
		else return;
		remaining_ = latency_;
	}
	remaining_--;
	if (remaining_ == 0) {
		user_->transferDone();
		user_ = nullptr;
	}
}
