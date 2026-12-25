#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct Segment {
	uint32_t address;
	std::vector<uint8_t> bytes;
};

// Words declared under one label in an assembly program, shown when it ends
struct DataLabel {
	std::string name;
	uint32_t address;
	int words;
	bool is_float = false; // declared with .float
};

struct Program {
	uint32_t entry = 0;
	uint64_t end = 0; // just past the last byte that the program itself needs
	std::vector<Segment> segments;
	std::map<uint32_t, std::string> source; // assembly text of each instruction, by address
	std::vector<DataLabel> data;
};
