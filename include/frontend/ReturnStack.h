#pragma once
#include <cstdint>
#include <vector>

// The most recent calls: a return goes back to the newest one. When full, the oldest is forgotten.
class ReturnStack {
public:
	explicit ReturnStack(int capacity = 0) : addresses_(capacity) {}
	bool empty() const { return size_ == 0; }
	void push(uint32_t address);
	uint32_t pop();

private:
	std::vector<uint32_t> addresses_;
	int top_ = 0;
	int size_ = 0;
};
