#include "../include/Preprocessor.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <map>
#include <set>
#include <vector>

bool preprocess(const std::string& filename) {
	std::ifstream infile(filename);
	if (!infile) {
		std::cerr << "preprocess: cannot open '" << filename << "'\n";
		return false;
	}

	std::vector<std::string> raw;
	for (std::string line; getline(infile, line);)
		raw.push_back(line);
	infile.close();

	std::vector<Entry> entries;
	std::map<std::string, int> label_pc;
	int pc = 0;
	for (const auto &raw_line : raw) {
		std::string line = stripComment(raw_line);
		if (line.empty()) continue;
		if (isMemoryDecl(line)) {
			entries.push_back({line, true});
			continue;
		}
		auto [label, rest] = extractLabel(line);
		if (!label.empty()) {
			label_pc[label] = pc;
			line = rest;
		}
		if (line.empty()) {
			continue;
		}
		entries.push_back({line, false});
		pc++;
	}

	const std::set<std::string> branch_ops = {"beq", "bne", "blt", "ble"};

	std::vector<std::string> output;
	output.reserve(entries.size());

	int current_pc = 0;

	for (auto &entry : entries) {
		if (entry.is_mem_decl) {
			output.push_back(entry.text);
			continue;
		}
		const std::string &text = entry.text;
		std::istringstream iss(text);
		std::string op;
		iss >> op;
		if (op == "j") { // Syntax: j label or j target
			std::string target;
			iss >> target;
			bool is_numeric = !target.empty() && (std::isdigit(target[0]) || target[0] == '-');
			if (is_numeric) {
				output.push_back("j " + target);
			} else {
				output.push_back("j " + std::to_string(label_pc[target] - current_pc));
			}
		} else if (branch_ops.count(op)) { // Syntax:  op rs1, rs2, label or op rs1, rs2, target
			size_t last_delim = text.find_last_of(", \t");
			if (last_delim != std::string::npos) {
				std::string target = trim(text.substr(last_delim + 1));
				bool is_numeric = !target.empty() && (std::isdigit(target[0]) || target[0] == '-');
				if (is_numeric) {
					output.push_back(text.substr(0, last_delim + 1) + target);
				} else {
					output.push_back(text.substr(0, last_delim + 1) + std::to_string(label_pc[target] - current_pc));
				}
			} else {
				output.push_back(text);
			}
		} else {
			output.push_back(text);
		}
		current_pc++;
	}

	std::ofstream outfile(filename);
	if (!outfile) {
		std::cerr << "preprocess: cannot write to '" << filename << "'\n";
		return false;
	}

	for (size_t i = 0; i < output.size(); ++i) {
		outfile << output[i];
		if (i + 1 < output.size()) outfile << '\n';
	}

	return true;
}

