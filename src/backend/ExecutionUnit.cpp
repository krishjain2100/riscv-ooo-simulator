#include "backend/ExecutionUnit.h"
#include <algorithm>
#include "isa/FloatingPoint.h"
#include "isa/IntegerAlu.h"
#include "isa/OpInfo.h"

ExecutionUnit::ExecutionUnit(const UnitConfig &config)
	: stations_(config.stations), pipelines_(config.copies, Pipeline(config.latency)),
	  pipelined_(config.pipelined) {}

void ExecutionUnit::flush() {
	for (Pipeline &pipeline : pipelines_) std::fill(pipeline.begin(), pipeline.end(), PipelineStage());
	stations_.clear();
}

void ExecutionUnit::squash(const std::vector<bool> &squashed) {
	for (Pipeline &pipeline : pipelines_) {
		for (PipelineStage &stage : pipeline) {
			if (stage.valid && squashed[stage.entry->rob_tag]) stage = PipelineStage();
		}
	}
	stations_.squash(squashed);
}

bool ExecutionUnit::canStart(const Pipeline &pipeline) const {
	if (pipelined_) return !pipeline.front().valid;
	return std::none_of(
		pipeline.begin(), pipeline.end(), [](const PipelineStage &stage) { return stage.valid; });
}

void ExecutionUnit::dispatch() {
	for (Pipeline &pipeline : pipelines_) {
		if (!canStart(pipeline)) continue;
		RSEntry *entry = stations_.oldestReady();
		if (entry == nullptr) return;
		entry->executing = true;
		pipeline.front() = {entry, true, false};
	}
}

void ExecutionUnit::advance() {
	for (Pipeline &pipeline : pipelines_) advancePipeline(pipeline);
}

const RSEntry *ExecutionUnit::finished(int copy) const {
	const PipelineStage &last = pipelines_[copy].back();
	return last.valid ? last.entry : nullptr;
}

Result ExecutionUnit::result(int copy) const {
	const RSEntry &entry = *finished(copy);
	const int32_t a = entry.operands[0].value, b = entry.operands[1].value, c = entry.operands[2].value;
	if (isFloat(entry.inst.op)) {
		FloatResult result = calculateFloat(entry.inst, a, b, c);
		return {entry.rob_tag, result.value, result.flags};
	}
	return {entry.rob_tag, calculateInteger(entry.inst, a, b)};
}

void ExecutionUnit::release(int copy) {
	PipelineStage &last = pipelines_[copy].back();
	stations_.remove(*last.entry);
	last = PipelineStage();
}
