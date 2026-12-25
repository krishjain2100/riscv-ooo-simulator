#include "backend/ReservationStations.h"
#include <algorithm>
#include <cassert>

void ReservationStations::insert(const RSEntry &entry) {
	auto free = std::find_if(entries_.begin(), entries_.end(), [](const RSEntry &e) { return !e.valid; });
	assert(free != entries_.end());
	*free = entry;
	size_++;
}

void ReservationStations::remove(RSEntry &entry) {
	entry.valid = false;
	size_--;
}

void ReservationStations::clear() {
	for (RSEntry &entry : entries_) entry.valid = false;
	size_ = 0;
}

void ReservationStations::squash(const std::vector<bool> &squashed) {
	for (RSEntry &entry : entries_) {
		if (entry.valid && squashed[entry.rob_tag]) remove(entry);
	}
}

void ReservationStations::receive(const Result &result) {
	for (RSEntry &entry : entries_) entry.receive(result);
}

RSEntry *ReservationStations::oldestReady() {
	RSEntry *oldest = nullptr;
	for (RSEntry &entry : entries_) {
		if (!entry.valid || entry.executing || !entry.ready()) continue;
		if (oldest == nullptr || entry.order < oldest->order) oldest = &entry;
	}
	return oldest;
}
