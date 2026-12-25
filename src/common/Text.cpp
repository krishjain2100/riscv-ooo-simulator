#include "common/Text.h"
#include <cstdlib>
#include <sstream>
#include <stdexcept>

std::string trim(const std::string &s) {
	int start = 0, end = (int)s.size();
	for (; start < end; start++)
		if (s[start] != ' ' && s[start] != '\t' && s[start] != '\r' && s[start] != '\n') break;
	for (; end > start; end--)
		if (s[end - 1] != ' ' && s[end - 1] != '\t' && s[end - 1] != '\r' && s[end - 1] != '\n') break;
	return s.substr(start, end - start);
}

std::string stripComment(const std::string &line) {
	bool quoted = false;
	for (size_t i = 0; i < line.size(); i++) {
		if (line[i] == '"' && (i == 0 || line[i - 1] != '\\')) quoted = !quoted;
		if (line[i] == '#' && !quoted) return trim(line.substr(0, i));
	}
	return trim(line);
}

std::string parseString(const std::string &s) {
	if (s.size() < 2 || s.front() != '"' || s.back() != '"')
		throw std::runtime_error("expected a quoted string, got " + s);
	std::string out;
	for (size_t i = 1; i + 1 < s.size(); i++) {
		if (s[i] != '\\' || i + 2 >= s.size()) {
			out += s[i];
			continue;
		}
		char c = s[++i];
		out += c == 'n' ? '\n' : c == 't' ? '\t' : c == '0' ? '\0' : c;
	}
	return out;
}

std::vector<std::string> splitList(std::string s) {
	for (char &c : s) {
		if (c == ',') c = ' ';
	}
	std::vector<std::string> out;
	std::stringstream ss(s);
	std::string tok;
	while (ss >> tok) {
		out.push_back(tok);
	}
	return out;
}

std::string collapseSpaces(const std::string &s) {
	std::stringstream ss(s);
	std::string out, word;
	while (ss >> word) out += (out.empty() ? "" : " ") + word;
	return out;
}

// Values above 2^31 - 1 are the same bits as negative ones.
int parseInt(const std::string &s) {
	size_t used = 0;
	long long value = 0;
	bool hex = s.find("0x") != std::string::npos || s.find("0X") != std::string::npos;
	try {
		value = std::stoll(s, &used, hex ? 16 : 10);
	} catch (const std::out_of_range &) {
		throw std::runtime_error("number out of range '" + s + "'");
	} catch (const std::invalid_argument &) {
		used = std::string::npos;
	}
	if (used != s.size()) throw std::runtime_error("expected a number, got '" + s + "'");
	if (value < -2147483648LL || value > 4294967295LL)
		throw std::runtime_error("number out of range '" + s + "'");
	return (int)(unsigned int)value;
}

float parseFloat(const std::string &s) {
	char *end = nullptr;
	float value = std::strtof(s.c_str(), &end);
	if (s.empty() || *end != 0) throw std::runtime_error("expected a number, got '" + s + "'");
	return value;
}
