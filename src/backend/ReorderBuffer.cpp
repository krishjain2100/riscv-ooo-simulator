#include "backend/ReorderBuffer.h"
#include <cassert>

std::vector<bool> ReorderBuffer::youngerThan(int tag) const {
	std::vector<bool> younger(entries_.size(), false);
	for (int i = position(tag) + 1; i < size_; i++) younger[tagAt(i)] = true;
	return younger;
}

int ReorderBuffer::push(const ROBEntry &entry) {
	assert(freeSpace() > 0);
	int tag = tagAt(size_);
	entries_[tag] = entry;
	size_++;
	return tag;
}

void ReorderBuffer::popOldest() {
	assert(!empty());
	head_ = tagAt(1);
	size_--;
}

void ReorderBuffer::removeYoungerThan(int tag) {
	size_ = position(tag) + 1;
}

void ReorderBuffer::clear() {
	head_ = size_ = 0;
}

void ReorderBuffer::complete(const Result &result) {
	ROBEntry &entry = entries_[result.rob_tag];
	entry.value = result.value;
	entry.value_ready = true;
	entry.float_flags = result.float_flags;
	entry.busy = false;
}
