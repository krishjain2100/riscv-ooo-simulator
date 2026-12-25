#pragma once
#include <vector>
#include "backend/CommonDataBus.h"
#include "backend/Pipeline.h"
#include "backend/ReorderBuffer.h"
#include "backend/StoreBuffer.h"
#include "common/ProcessorConfig.h"
#include "common/Stats.h"
#include "memory/MemorySystem.h"

// Loads and stores calculate their addresses in program order, one per cycle.
//
// A store is then finished: its address and value wait in the ROB. When it commits it moves to
// the store buffer, which writes to the data cache in the background.
//
// A load looks for the newest older store in the ROB or store buffer that wrote any of its bytes.
// If that store wrote all of them, the load takes its value from there. If it wrote only some, the
// load waits until the store has reached the cache. Otherwise it reads the data cache. The cache
// has one port: one access, by a load or by the store buffer, can start per cycle. A miss holds up
// the accesses behind it.
class LoadStoreQueue {
public:
	LoadStoreQueue(const ProcessorConfig &config, MemorySystem &memory, ReorderBuffer &rob, Stats &stats);

	int freeSpace() const { return (int)entries_.size() - size_; }
	void insert(const RSEntry &entry); // there must be space
	void receive(const Result &result);
	void flush();                                   // the store buffer is kept: its stores have committed
	void squash(const std::vector<bool> &squashed); // indexed by ROB tag

	bool storeBufferFull() const { return store_buffer_.full(); }
	bool storeBufferEmpty() const { return store_buffer_.empty(); }
	void commitStore(const Store &store) { store_buffer_.push(store); }

	// In each cycle, in this order
	void dispatch();
	void finishAddress();
	void accessCache();
	void requestBus(CommonDataBus &bus);
	void advance();

	// Calls visit(ROB tag, timeline letter) for every instruction that is executing
	template <typename Visit>
	void forEachStage(Visit visit) const {
		if (address_unit_ != nullptr) visit(address_unit_->rob_tag, 'A');
		if (forwarded_.valid) visit(forwarded_.entry->rob_tag, forwarded_.stalled ? 'W' : 'S');
		for (const MemoryAccess &access : cache_pipeline_) {
			if (access.load == nullptr) continue;
			visit(access.load->rob_tag, access.missing ? 'm' : access.stalled ? 'W' : 'M');
		}
	}

private:
	struct MemoryAccess {
		bool valid = false;
		bool stalled = false;
		RSEntry *load = nullptr; // null when this is the store buffer writing
		bool looked_up = false;  // has reached the end of the pipeline and checked the cache
		bool missing = false;    // waiting there for its line
	};
	struct ForwardedLoad : PipelineStage {
		int32_t value = 0;
	};

	MemorySystem &memory_;
	ReorderBuffer &rob_;
	Stats &stats_;

	std::vector<RSEntry> entries_; // a circular buffer in program order
	int head_ = 0;
	int size_ = 0;
	StoreBuffer store_buffer_;

	RSEntry *address_unit_ = nullptr;
	RSEntry *waiting_load_ = nullptr; // has its address, but has not started
	ForwardedLoad forwarded_;         // took its value from a store
	std::vector<MemoryAccess> cache_pipeline_;

	RSEntry &entryAt(int position) { return entries_[(head_ + position) % entries_.size()]; }
	void remove(RSEntry &entry);
	const Store *findStore(const RSEntry &load) const;
	bool forwardFrom(const Store &store);
	void startAccess(bool load_needs_port);
	void startAddress();
	Trap checkAddress(uint32_t address, int size) const;
};
