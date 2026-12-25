#include "program/Loader.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include "program/Assembler.h"
#include "program/ElfLoader.h"

Program loadProgram(const std::string &filename) {
	std::ifstream in(filename, std::ios::binary);
	std::vector<uint8_t> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	if (!in.is_open() || in.bad()) throw std::runtime_error("cannot open '" + filename + "'");

	const std::vector<uint8_t> magic = {0x7f, 'E', 'L', 'F'};
	if (file.size() >= magic.size() && std::equal(magic.begin(), magic.end(), file.begin()))
		return loadElf(file);
	std::istringstream text(std::string(file.begin(), file.end()));
	return assemble(text);
}
