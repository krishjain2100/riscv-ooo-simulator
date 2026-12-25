#pragma once
#include "core/Core.h"

// Runs the execution units and the load/store queue, broadcasts their results and resolves branches
class ExecuteStage {
public:
	explicit ExecuteStage(Core &core) : core_(core) {}
	void run();

private:
	Core &core_;

	void traceStages();
	void broadcastResults();
	void resolveBranch();
};
