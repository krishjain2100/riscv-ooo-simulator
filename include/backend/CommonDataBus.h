#pragma once
#include <functional>
#include <vector>
#include "backend/ReorderBuffer.h"
#include "common/Stats.h"

// Finished results compete for the buses. The oldest instructions go first, and the rest stay
// where they are and try again in the next cycle.
class CommonDataBus {
public:
	CommonDataBus(int width, Stats &stats) : width_(width), stats_(stats) {}

	// `release` is called if the result gets a bus
	void request(const Result &result, std::function<void()> release);
	std::vector<Result> grant(const ReorderBuffer &rob); // answers this cycle's requests

private:
	struct Request {
		Result result;
		std::function<void()> release;
	};

	const int width_;
	Stats &stats_;
	std::vector<Request> requests_;
};
