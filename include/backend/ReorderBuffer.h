#pragma once
#include <vector>
#include "backend/RSEntry.h"
#include "backend/Store.h"
#include "common/Trap.h"
#include "isa/Instruction.h"

struct ROBEntry {
	Instruction inst;
	bool busy = false;        // still has work to do before it can commit
	bool value_ready = false; // the register result is known, which can be earlier
	int32_t value = 0;        // register result
	int float_flags = 0;      // added to fflags when it commits
	Trap trap = Trap::NONE;
	Store store; // once a store's address is known
	uint32_t predicted_pc = 0;
	uint32_t actual_pc = 0; // where a branch or jump really goes
	int trace_id = -1;
};

// Every instruction between decode and commit, in program order. An entry's tag is its place in
// the circular buffer, and its position is its place in program order, where 0 is the oldest.
class ReorderBuffer {
public:
	explicit ReorderBuffer(int capacity) : entries_(capacity) {}

	int size() const { return size_; }
	bool empty() const { return size_ == 0; }
	int freeSpace() const { return capacity() - size_; }

	ROBEntry &operator[](int tag) { return entries_[tag]; }
	const ROBEntry &operator[](int tag) const { return entries_[tag]; }
	int tagAt(int position) const { return (head_ + position) % capacity(); }
	int position(int tag) const { return (tag - head_ + capacity()) % capacity(); }
	std::vector<bool> youngerThan(int tag) const; // indexed by tag

	int push(const ROBEntry &entry); // returns its tag. There must be space
	void popOldest();
	void removeYoungerThan(int tag);
	void clear();

	void complete(const Result &result);

private:
	std::vector<ROBEntry> entries_;
	int head_ = 0;
	int size_ = 0;

	int capacity() const { return (int)entries_.size(); }
};
