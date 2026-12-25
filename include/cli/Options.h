#pragma once
#include <ostream>
#include <string>
#include "common/ProcessorConfig.h"

struct Options {
	std::string filename;
	int max_cycles = 0; // no limit
	bool stats = false;
	bool log = false;
	bool timeline = false;
	int timeline_first = 1;
	int timeline_last = 40;
	ProcessorConfig config;
};

Options parseOptions(int argc, char *argv[]); // throws std::runtime_error if they are not valid
void printUsage(std::ostream &out);
