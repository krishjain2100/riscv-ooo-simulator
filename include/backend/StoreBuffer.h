#pragma once
#include <deque>
#include "backend/Store.h"

// Stores that have committed, and are waiting to be written to the data cache in order
class StoreBuffer {
public:
	explicit StoreBuffer(int capacity) : capacity_(capacity) {}

	bool full() const { return (int)stores_.size() >= capacity_; }
	bool empty() const { return stores_.empty(); }
	void push(const Store &store) { stores_.push_back(store); }

	bool hasUnstarted() const { return started_ < (int)stores_.size(); }
	void startNext() { started_++; } // begins writing one
	const Store &oldest() const { return stores_.front(); }
	void finishOldest(); // it has been written

	const Store *newestOverlapping(uint32_t address, int size) const; // or null

private:
	int capacity_;
	int started_ = 0;          // how many of the oldest ones are already being written
	std::deque<Store> stores_; // oldest first
};
