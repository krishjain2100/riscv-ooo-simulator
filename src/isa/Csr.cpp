#include "isa/Csr.h"

namespace csr {

const std::map<std::string, int> &numbers() {
	static const std::map<std::string, int> by_name = {
		{"fflags", FFLAGS},
		{"frm", FRM},
		{"fcsr", FCSR},
		{"cycle", CYCLE},
		{"time", TIME},
		{"instret", INSTRET},
		{"cycleh", CYCLE + UPPER_HALF},
		{"timeh", TIME + UPPER_HALF},
		{"instreth", INSTRET + UPPER_HALF},
	};
	return by_name;
}

std::string nameOf(int number) {
	for (const auto &[name, value] : numbers()) {
		if (value == number) return name;
	}
	return "";
}

bool isCounter(int number) {
	return number >= CYCLE;
}

} // namespace csr
