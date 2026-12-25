#include "memory/Cache.h"
#include <algorithm>

Cache::Cache(std::vector<uint8_t> *memory, int size, int line_size, int ways)
	: memory_(memory), line_size_(line_size), ways_(ways), sets_(size / (line_size * ways)),
	  lines_(sets_ * ways) {}

const Cache::Line *Cache::find(uint32_t address) const {
	uint32_t number = address / line_size_;
	const Line *set = &lines_[(number % sets_) * ways_];
	for (int i = 0; i < ways_; i++) {
		if (set[i].valid && set[i].number == number) return &set[i];
	}
	return nullptr;
}

bool Cache::contains(uint32_t address) const {
	return find(address) != nullptr;
}

Cache::Line &Cache::use(uint32_t address) {
	Line &line = const_cast<Line &>(*find(address));
	line.last_used = ++uses_;
	return line;
}

uint32_t Cache::read(uint32_t address, int size) {
	const Line &line = use(address);
	uint32_t value = 0;
	for (int i = 0; i < size; i++) value |= (uint32_t)line.data[address % line_size_ + i] << (8 * i);
	return value;
}

void Cache::write(uint32_t address, uint32_t value, int size) {
	Line &line = use(address);
	for (int i = 0; i < size; i++) line.data[address % line_size_ + i] = (uint8_t)(value >> (8 * i));
	line.dirty = true;
}

uint8_t Cache::peek(uint32_t address) const {
	const Line *line = find(address);
	return line ? line->data[address % line_size_] : (*memory_)[address];
}

void Cache::request(uint32_t address) {
	if (transfer_ != Transfer::NONE) return;
	missing_number_ = address / line_size_;
	Line *set = &lines_[(missing_number_ % sets_) * ways_];
	victim_ = set;
	for (int i = 0; i < ways_; i++) {
		if (!set[i].valid) {
			victim_ = &set[i];
			break;
		}
		if (set[i].last_used < victim_->last_used) victim_ = &set[i];
	}
	if (victim_->valid && victim_->dirty) {
		transfer_ = Transfer::WRITE_BACK;
	} else {
		victim_->valid = false; // now, so that nothing can be written to a line about to be replaced
		transfer_ = Transfer::FETCH;
	}
}

bool Cache::needsMemory() const {
	return transfer_ != Transfer::NONE;
}

void Cache::transferDone() {
	if (transfer_ == Transfer::WRITE_BACK) {
		copyOut(*victim_, *memory_);
		victim_->valid = false;
		transfer_ = Transfer::FETCH;
	} else {
		fill(*victim_, missing_number_);
		transfer_ = Transfer::NONE;
	}
}

void Cache::fill(Line &line, uint32_t number) {
	line.valid = true;
	line.dirty = false;
	line.number = number;
	line.last_used = ++uses_;
	line.data.assign(line_size_, 0);
	int first = (int)number * line_size_;
	int count = std::min(line_size_, (int)memory_->size() - first);
	std::copy_n(memory_->begin() + first, count, line.data.begin());
}

void Cache::copyOut(const Line &line, std::vector<uint8_t> &destination) const {
	int first = (int)line.number * line_size_;
	int count = std::min(line_size_, (int)destination.size() - first);
	std::copy_n(line.data.begin(), count, destination.begin() + first);
}

void Cache::preload() {
	for (int number = 0; number < sets_; number++) fill(lines_[number * ways_], number);
}

void Cache::copyChangesTo(std::vector<uint8_t> &copy) const {
	for (const Line &line : lines_) {
		if (line.valid && line.dirty) copyOut(line, copy);
	}
}
