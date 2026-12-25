#pragma once
#include <vector>
#include "backend/RSEntry.h"

// The instructions that are waiting for one kind of unit, or executing in it
class ReservationStations {
public:
	explicit ReservationStations(int capacity) : entries_(capacity) {}

	int freeSpace() const { return (int)entries_.size() - size_; }
	void insert(const RSEntry &entry); // there must be space
	void remove(RSEntry &entry);
	void clear();
	void squash(const std::vector<bool> &squashed); // indexed by ROB tag

	void receive(const Result &result);
	RSEntry *oldestReady(); // that is not executing yet, or null

private:
	std::vector<RSEntry> entries_;
	int size_ = 0;
};
