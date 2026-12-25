#include "backend/StoreBuffer.h"
#include <algorithm>

void StoreBuffer::finishOldest() {
	stores_.pop_front();
	started_--;
}

const Store *StoreBuffer::newestOverlapping(uint32_t address, int size) const {
	auto newest = std::find_if(
		stores_.rbegin(), stores_.rend(), [&](const Store &store) { return store.overlaps(address, size); });
	return newest == stores_.rend() ? nullptr : &*newest;
}
