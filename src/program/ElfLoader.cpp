#include "program/ElfLoader.h"
#include <algorithm>
#include <stdexcept>

// Reads only what running a program needs: the entry point and the segments to load
Program loadElf(const std::vector<uint8_t> &file) {
	auto read = [&](uint64_t offset, int size) {
		if (offset + size > file.size()) throw std::runtime_error("ELF file is cut short");
		uint32_t value = 0;
		for (int i = 0; i < size; i++) value |= (uint32_t)file[offset + i] << (8 * i);
		return value;
	};
	const uint32_t EXECUTABLE = 2, RISCV = 243, LOAD = 1;
	if (read(4, 1) != 1 || read(5, 1) != 1) throw std::runtime_error("not a 32-bit little-endian ELF file");
	if (read(18, 2) != RISCV) throw std::runtime_error("not a RISC-V program");
	if (read(16, 2) != EXECUTABLE) throw std::runtime_error("not an executable: it has not been linked");
	if (read(36, 4) & 1)
		throw std::runtime_error("uses compressed instructions: compile it with -march=rv32im");
	if (read(36, 4) & 4)
		throw std::runtime_error("uses double precision: compile it with -march=rv32imf -mabi=ilp32f");

	Program program;
	program.entry = read(24, 4);
	if (program.entry % 4 != 0) throw std::runtime_error("the program starts at a misaligned address");
	uint32_t headers = read(28, 4), header_size = read(42, 2), header_count = read(44, 2);
	for (uint32_t i = 0; i < header_count; i++) {
		uint64_t header = headers + (uint64_t)i * header_size;
		if (read(header, 4) != LOAD) continue;
		uint32_t offset = read(header + 4, 4), address = read(header + 8, 4);
		uint32_t file_size = read(header + 16, 4), memory_size = read(header + 20, 4);
		if (memory_size == 0) continue;
		program.end = std::max(program.end, (uint64_t)address + memory_size);
		if ((uint64_t)offset + file_size > file.size() || file_size > memory_size)
			throw std::runtime_error("ELF file is cut short");
		// Memory starts at zero, so the part that is not in the file needs no bytes
		program.segments.push_back({address, {file.begin() + offset, file.begin() + offset + file_size}});
	}
	return program;
}
