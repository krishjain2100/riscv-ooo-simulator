#include "trace/Tracer.h"
#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include "isa/Disassembler.h"

Tracer::Tracer(const TraceOptions &options) : timeline_cycles_(options.timeline_cycles) {
	if (options.log) openLog();
}

void Tracer::startCycle(int cycle) {
	cycle_ = cycle;
}

int Tracer::fetched(const Instruction &inst) {
	if (log_.is_open()) logLine() << "FETCH:  " << std::hex << inst.pc << std::dec << "\n";
	if (!recordingTimeline()) return -1;
	int id = (int)timeline_.size();
	timeline_.push_back({inst, cycle_, ""});
	mark(id, 'F');
	return id;
}

void Tracer::decoded(int id, const Instruction &inst, int rob_tag) {
	mark(id, 'D');
	if (!log_.is_open()) return;
	logLine() << "DECODE: " << std::hex << inst.pc << std::dec << " " << disassemble(inst) << " -> ROB "
			  << rob_tag << "\n";
}

void Tracer::executing(int id, int rob_tag, char stage) {
	mark(id, stage);
	if (log_.is_open()) logLine() << "EXE:    ROB " << rob_tag << " | " << stage << "\n";
}

void Tracer::broadcast(int rob_tag, int32_t value) {
	if (log_.is_open()) logLine() << "BROADCAST: ROB " << rob_tag << " = " << value << "\n";
}

void Tracer::committed(int id, int rob_tag) {
	mark(id, 'C');
	if (log_.is_open()) logLine() << "COMMIT: ROB " << rob_tag << "\n";
}

void Tracer::squashed(int id) {
	mark(id, 'x');
}

void Tracer::trapped(int id) {
	mark(id, '!');
}

void Tracer::mark(int id, char stage) {
	if (id < 0 || !recordingTimeline()) return;
	TimelineEntry &entry = timeline_[id];
	entry.stages.resize(cycle_ - entry.fetched + 1, '.');
	entry.stages.back() = stage;
}

std::ostream &Tracer::logLine() {
	return log_ << "[Cycle " << cycle_ << "] ";
}

void Tracer::openLog() {
	std::filesystem::create_directories("logs");
	std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
	std::ostringstream name;
	name << "logs/run_" << std::put_time(std::localtime(&now), "%Y%m%d_%H%M%S") << ".log";
	log_.open(name.str());
}
