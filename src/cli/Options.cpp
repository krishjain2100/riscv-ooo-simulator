#include "cli/Options.h"
#include <map>
#include <stdexcept>
#include "common/Text.h"

void printUsage(std::ostream &out) {
	const ProcessorConfig d;
	out << "Usage: ./main <program> [options]\n"
		<< "The program is RISC-V assembly, or an ELF file compiled for rv32im or rv32imf\n"
		<< "  -cycles N       stop after N cycles\n"
		<< "  --stats         print IPC, flushes and stall causes\n"
		<< "  --timeline      draw when each instruction reached each stage, for cycles 1-40\n"
		<< "  --timeline A-B  the same, for cycles A to B\n"
		<< "  --log           write a cycle-by-cycle log to logs/\n"
		<< "Hardware, with defaults:\n"
		<< "  --width " << d.width << "   (instructions per cycle)   --adders " << d.adder.copies
		<< "   --logic-units " << d.logic.copies << "\n"
		<< "  --rob-size " << d.rob_size << "   --lsq-size " << d.lsq_size << "   --mem-size "
		<< d.memory_size << "\n"
		<< "  Caches: --icache-size " << d.icache_size << "  --dcache-size " << d.dcache_size
		<< "  --line-size " << d.line_size << "  --ways " << d.cache_ways << "   (sizes in bytes)\n"
		<< "  --perfect-caches   every cache access hits\n"
		<< "  --cdb-width " << d.cdb_width << "   --store-buffer " << d.store_buffer_size
		<< "   --checkpoints " << d.checkpoints << "\n"
		<< "  --predictor-size " << d.predictor_size << "   --btb-size " << d.btb_size << "   --ras-size "
		<< d.ras_size << "\n"
		<< "  Reservation stations: --add-rs " << d.adder.stations << "  --mul-rs " << d.multiplier.stations
		<< "  --div-rs " << d.divider.stations << "  --branch-rs " << d.branch.stations << "  --logic-rs "
		<< d.logic.stations << "\n"
		<< "    floating point: --fp-add-rs " << d.fp_adder.stations << "  --fp-mul-rs "
		<< d.fp_multiplier.stations << "  --fp-div-rs " << d.fp_divider.stations << "\n"
		<< "  Latencies: --add-lat " << d.adder.latency << "  --mul-lat " << d.multiplier.latency
		<< "  --div-lat " << d.divider.latency << "  --branch-lat " << d.branch.latency << "  --logic-lat "
		<< d.logic.latency << "\n"
		<< "             --hit-lat " << d.hit_latency << " (data cache)  --mem-lat " << d.memory_latency
		<< " (main memory)\n"
		<< "    floating point: --fp-add-lat " << d.fp_adder.latency << "  --fp-mul-lat "
		<< d.fp_multiplier.latency << "  --fp-div-lat " << d.fp_divider.latency << "\n";
}

// Where to store the number that follows each option
static std::map<std::string, int *> numericOptions(Options &options) {
	ProcessorConfig &c = options.config;
	return {
		{"-cycles", &options.max_cycles},
		{"--width", &c.width},
		{"--rob-size", &c.rob_size},
		{"--checkpoints", &c.checkpoints},
		{"--cdb-width", &c.cdb_width},
		{"--adders", &c.adder.copies},
		{"--logic-units", &c.logic.copies},

		{"--lsq-size", &c.lsq_size},
		{"--store-buffer", &c.store_buffer_size},
		{"--predictor-size", &c.predictor_size},
		{"--btb-size", &c.btb_size},
		{"--ras-size", &c.ras_size},

		{"--mem-size", &c.memory_size},
		{"--icache-size", &c.icache_size},
		{"--dcache-size", &c.dcache_size},
		{"--line-size", &c.line_size},
		{"--ways", &c.cache_ways},
		{"--hit-lat", &c.hit_latency},
		{"--mem-lat", &c.memory_latency},

		{"--add-rs", &c.adder.stations},
		{"--mul-rs", &c.multiplier.stations},
		{"--div-rs", &c.divider.stations},
		{"--branch-rs", &c.branch.stations},
		{"--logic-rs", &c.logic.stations},
		{"--fp-add-rs", &c.fp_adder.stations},
		{"--fp-mul-rs", &c.fp_multiplier.stations},
		{"--fp-div-rs", &c.fp_divider.stations},

		{"--add-lat", &c.adder.latency},
		{"--mul-lat", &c.multiplier.latency},
		{"--div-lat", &c.divider.latency},
		{"--branch-lat", &c.branch.latency},
		{"--logic-lat", &c.logic.latency},
		{"--fp-add-lat", &c.fp_adder.latency},
		{"--fp-mul-lat", &c.fp_multiplier.latency},
		{"--fp-div-lat", &c.fp_divider.latency},
	};
}

static std::map<std::string, bool *> switches(Options &options) {
	return {
		{"--stats", &options.stats},
		{"--log", &options.log},
		{"--timeline", &options.timeline},
		{"--perfect-caches", &options.config.perfect_caches},
	};
}

static int parsePositive(const std::string &option, const std::string &text) {
	int value = parseInt(text);
	if (value < 1) throw std::runtime_error(option + " must be at least 1");
	return value;
}

static bool isCycleRange(const std::string &s) {
	size_t dash = s.find('-');
	return dash != std::string::npos && dash > 0 && dash + 1 < s.size()
		&& s.find_first_not_of("0123456789-") == std::string::npos;
}

static void readCycleRange(const std::string &range, Options &options) {
	size_t dash = range.find('-');
	options.timeline_first = parseInt(range.substr(0, dash));
	options.timeline_last = parseInt(range.substr(dash + 1));
	if (options.timeline_first < 1 || options.timeline_last < options.timeline_first) {
		throw std::runtime_error("invalid cycle range '" + range + "'");
	}
}

static void checkSizes(const ProcessorConfig &config) {
	if (config.line_size % 4 != 0 || config.memory_size % 4 != 0) {
		throw std::runtime_error("--line-size and --mem-size must be multiples of 4");
	}
	const long long set_size = (long long)config.line_size * config.cache_ways;
	for (int size : {config.icache_size, config.dcache_size}) {
		if (size % set_size == 0) continue;
		throw std::runtime_error("cache size " + std::to_string(size)
			+ " is not a multiple of line size x ways (" + std::to_string(set_size) + ")");
	}
}

Options parseOptions(int argc, char *argv[]) {
	Options options;
	const auto numbers = numericOptions(options);
	const auto flags = switches(options);

	for (int i = 1; i < argc; i++) {
		const std::string arg = argv[i];
		const bool has_next = i + 1 < argc;
		if (auto number = numbers.find(arg); number != numbers.end()) {
			if (!has_next) throw std::runtime_error(arg + " needs a value");
			*number->second = parsePositive(arg, argv[++i]);
		} else if (auto flag = flags.find(arg); flag != flags.end()) {
			*flag->second = true;
			if (arg == "--timeline" && has_next && isCycleRange(argv[i + 1]))
				readCycleRange(argv[++i], options);
		} else if (!arg.empty() && arg[0] == '-') {
			throw std::runtime_error("unknown option '" + arg + "'");
		} else if (options.filename.empty()) {
			options.filename = arg;
		} else {
			throw std::runtime_error("unexpected argument '" + arg + "'");
		}
	}
	if (options.filename.empty()) throw std::runtime_error("no program given");
	checkSizes(options.config);
	return options;
}
