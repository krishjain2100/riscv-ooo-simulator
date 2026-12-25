#include "backend/RegisterMap.h"
#include <algorithm>

void RegisterMap::committed(int reg, int rob_tag) {
	if (writers_[reg] == rob_tag) writers_[reg] = NO_TAG;
	for (Checkpoint &checkpoint : checkpoints_) {
		if (checkpoint.writers[reg] == rob_tag) checkpoint.writers[reg] = NO_TAG;
	}
}

void RegisterMap::clear() {
	std::fill(writers_.begin(), writers_.end(), NO_TAG);
	checkpoints_.clear();
}

void RegisterMap::saveCheckpoint(int rob_tag, const ReturnStack &return_stack) {
	checkpoints_.push_back({rob_tag, writers_, return_stack});
}

void RegisterMap::dropCheckpoint(int rob_tag) {
	checkpoints_.erase(find(rob_tag));
}

ReturnStack RegisterMap::restoreCheckpoint(int rob_tag) {
	auto checkpoint = find(rob_tag);
	writers_ = checkpoint->writers;
	ReturnStack return_stack = checkpoint->return_stack;
	checkpoints_.erase(checkpoint, checkpoints_.end());
	return return_stack;
}

std::vector<RegisterMap::Checkpoint>::iterator RegisterMap::find(int rob_tag) {
	return std::find_if(checkpoints_.begin(), checkpoints_.end(),
		[&](const Checkpoint &checkpoint) { return checkpoint.rob_tag == rob_tag; });
}
