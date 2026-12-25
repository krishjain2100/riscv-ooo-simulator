#pragma once
#include <vector>
#include "backend/RSEntry.h"

struct PipelineStage {
	RSEntry *entry = nullptr;
	bool valid = false;
	bool stalled = false; // could not move on at the end of the last cycle
};

// Moves every stage forward by one, if the stage in front of it is free
template <typename Stage>
void advancePipeline(std::vector<Stage> &pipeline) {
	int last = (int)pipeline.size() - 1;
	if (pipeline[last].valid) pipeline[last].stalled = true;
	for (int i = last - 1; i >= 0; i--) {
		if (!pipeline[i].valid) continue;
		if (pipeline[i + 1].valid) {
			pipeline[i].stalled = true;
		} else {
			pipeline[i + 1] = pipeline[i];
			pipeline[i + 1].stalled = false;
			pipeline[i] = Stage();
		}
	}
}
