#include "backend/CommonDataBus.h"
#include <algorithm>

void CommonDataBus::request(const Result &result, std::function<void()> release) {
	requests_.push_back({result, std::move(release)});
}

std::vector<Result> CommonDataBus::grant(const ReorderBuffer &rob) {
	std::sort(requests_.begin(), requests_.end(), [&](const Request &a, const Request &b) {
		return rob.position(a.result.rob_tag) < rob.position(b.result.rob_tag);
	});
	if ((int)requests_.size() > width_) {
		stats_.bus_conflicts++;
		requests_.resize(width_);
	}
	std::vector<Result> granted;
	for (const Request &request : requests_) {
		request.release();
		granted.push_back(request.result);
	}
	requests_.clear();
	return granted;
}
