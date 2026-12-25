#pragma once
#include <cstdint>
#include <vector>

// A set-associative cache that replaces the least recently used line. It holds the data itself,
// and writes a changed line back to memory only when that line is replaced.
//
// It handles one miss at a time. The missing line replaces another one, which is written back
// first if it was changed. Each of those transfers needs main memory.
class Cache {
public:
	Cache(std::vector<uint8_t> *memory, int size, int line_size, int ways); // sizes in bytes

	// An access must not cross the end of a line, which aligned accesses never do
	bool contains(uint32_t address) const;
	uint32_t read(uint32_t address, int size);
	void write(uint32_t address, uint32_t value, int size);
	uint8_t peek(uint32_t address) const; // newest value of a byte, without using the cache

	void request(uint32_t address); // start handling a miss, unless one is already in progress
	bool needsMemory() const;
	void transferDone();

	void preload();                                       // load every line that fits
	void copyChangesTo(std::vector<uint8_t> &copy) const; // data not yet written back

private:
	struct Line {
		bool valid = false;
		bool dirty = false;
		uint32_t number = 0; // address / line_size
		long long last_used = 0;
		std::vector<uint8_t> data;
	};
	enum class Transfer { NONE, WRITE_BACK, FETCH };

	std::vector<uint8_t> *memory_;
	int line_size_;
	int ways_;
	int sets_;
	std::vector<Line> lines_; // the ways of set 0, then of set 1, ...
	long long uses_ = 0;

	Transfer transfer_ = Transfer::NONE;
	uint32_t missing_number_ = 0;
	Line *victim_ = nullptr;

	const Line *find(uint32_t address) const;
	Line &use(uint32_t address);
	void fill(Line &line, uint32_t number);
	void copyOut(const Line &line, std::vector<uint8_t> &destination) const;
};
