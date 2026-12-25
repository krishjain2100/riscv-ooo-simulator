#include "frontend/ReturnStack.h"
#include <algorithm>

void ReturnStack::push(uint32_t address) {
	addresses_[top_] = address;
	top_ = (top_ + 1) % addresses_.size();
	size_ = std::min(size_ + 1, (int)addresses_.size());
}

uint32_t ReturnStack::pop() {
	top_ = (top_ + addresses_.size() - 1) % addresses_.size();
	size_--;
	return addresses_[top_];
}
