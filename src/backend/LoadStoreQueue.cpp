#include "backend/LoadStoreQueue.h"
#include <cassert>
#include "isa/IntegerAlu.h"
#include "isa/OpInfo.h"

LoadStoreQueue::LoadStoreQueue(
	const ProcessorConfig &config, MemorySystem &memory, ReorderBuffer &rob, Stats &stats)
	: memory_(memory), rob_(rob), stats_(stats), entries_(config.lsq_size),
	  store_buffer_(config.store_buffer_size), cache_pipeline_(config.hit_latency) {}

void LoadStoreQueue::insert(const RSEntry &entry) {
	assert(freeSpace() > 0);
	entryAt(size_) = entry;
	size_++;
}

// Loads can finish out of order, but space is only freed from the front of the queue
void LoadStoreQueue::remove(RSEntry &entry) {
	entry.valid = false;
	while (size_ > 0 && !entryAt(0).valid) {
		head_ = (head_ + 1) % entries_.size();
		size_--;
	}
}

void LoadStoreQueue::receive(const Result &result) {
	for (int i = 0; i < size_; i++) entryAt(i).receive(result);
}

void LoadStoreQueue::flush() {
	address_unit_ = nullptr;
	waiting_load_ = nullptr;
	forwarded_ = ForwardedLoad();
	for (MemoryAccess &access : cache_pipeline_) {
		if (access.load != nullptr) access = MemoryAccess();
	}
	head_ = size_ = 0;
}

void LoadStoreQueue::squash(const std::vector<bool> &squashed) {
	auto isSquashed = [&](const RSEntry *entry) { return entry != nullptr && squashed[entry->rob_tag]; };

	if (isSquashed(address_unit_)) address_unit_ = nullptr;
	if (isSquashed(waiting_load_)) waiting_load_ = nullptr;
	if (isSquashed(forwarded_.entry)) forwarded_ = ForwardedLoad();
	for (MemoryAccess &access : cache_pipeline_) {
		if (isSquashed(access.load)) access = MemoryAccess();
	}
	// The queue is in program order, so the squashed entries are the newest ones
	while (size_ > 0 && squashed[entryAt(size_ - 1).rob_tag]) size_--;
}

void LoadStoreQueue::dispatch() {
	bool load_needs_port = false;
	if (waiting_load_ != nullptr) {
		const Store *store = findStore(*waiting_load_);
		load_needs_port = store == nullptr;
		if (store != nullptr && forwardFrom(*store)) stats_.forwarded_loads++;
	}
	startAccess(load_needs_port);
	if (waiting_load_ == nullptr) startAddress(); // or else there is nowhere to put the next load
}

// The newest older store that wrote any of the load's bytes, or null
const Store *LoadStoreQueue::findStore(const RSEntry &load) const {
	const int size = accessSize(load.inst.op);
	for (int i = rob_.position(load.rob_tag) - 1; i >= 0; i--) {
		const Store &store = rob_[rob_.tagAt(i)].store;
		if (store.overlaps(load.address, size)) return &store;
	}
	return store_buffer_.newestOverlapping(load.address, size);
}

// Gives the store's value to the waiting load, if it has all of the bytes
bool LoadStoreQueue::forwardFrom(const Store &store) {
	const RSEntry &load = *waiting_load_;
	if (forwarded_.valid || !store.covers(load.address, accessSize(load.inst.op))) return false;
	forwarded_ = ForwardedLoad();
	forwarded_.entry = waiting_load_;
	forwarded_.valid = true;
	forwarded_.value = extendLoaded(load.inst.op, store.value >> (8 * (load.address - store.address)));
	waiting_load_ = nullptr;
	return true;
}

// Loads go first, unless the store buffer is full and could hold up commit
void LoadStoreQueue::startAccess(bool load_needs_port) {
	MemoryAccess &first = cache_pipeline_.front();
	if (first.valid) return;
	if (store_buffer_.hasUnstarted() && (!load_needs_port || store_buffer_.full())) {
		store_buffer_.startNext();
		first.valid = true;
	} else if (load_needs_port) {
		first.valid = true;
		first.load = waiting_load_;
		waiting_load_ = nullptr;
	}
}

void LoadStoreQueue::startAddress() {
	for (int i = 0; i < size_; i++) {
		RSEntry &entry = entryAt(i);
		if (!entry.valid || entry.executing) continue;
		if (entry.ready()) {
			entry.executing = true;
			address_unit_ = &entry;
		}
		return;
	}
}

Trap LoadStoreQueue::checkAddress(uint32_t address, int size) const {
	if (address % size != 0) return Trap::MISALIGNED_ACCESS;
	return address > memory_.size() - size ? Trap::ACCESS_OUTSIDE_MEMORY : Trap::NONE;
}

void LoadStoreQueue::finishAddress() {
	if (address_unit_ == nullptr) return;
	RSEntry &entry = *address_unit_;
	address_unit_ = nullptr;

	const int size = accessSize(entry.inst.op);
	entry.address = (uint32_t)entry.operands[0].value + (uint32_t)entry.inst.imm;
	const Trap trap = checkAddress(entry.address, size);
	if (trap == Trap::NONE && !isStore(entry.inst.op)) {
		waiting_load_ = &entry;
		return;
	}

	// Stores and traps produce no register value, so they go to the ROB without using the bus
	rob_.complete({entry.rob_tag, 0});
	rob_[entry.rob_tag].trap = trap;
	if (trap == Trap::NONE)
		rob_[entry.rob_tag].store = {entry.address, (uint32_t)entry.operands[1].value, size};
	remove(entry);
}

void LoadStoreQueue::accessCache() {
	MemoryAccess &last = cache_pipeline_.back();
	if (!last.valid) return;
	if (last.missing) stats_.dcache_wait++;

	// Stores start in order, so the one finishing is the oldest
	const bool is_store = last.load == nullptr;
	const uint32_t address = is_store ? store_buffer_.oldest().address : last.load->address;
	Cache &dcache = memory_.dcache();
	last.missing = !dcache.contains(address);
	if (!last.looked_up) {
		last.looked_up = true;
		stats_.dcache_lookups++;
		if (last.missing) stats_.dcache_misses++;
	}

	if (last.missing) {
		dcache.request(address);
	} else if (is_store) {
		const Store &store = store_buffer_.oldest();
		dcache.write(store.address, store.value, store.size);
		store_buffer_.finishOldest();
		last = MemoryAccess();
	}
}

void LoadStoreQueue::requestBus(CommonDataBus &bus) {
	MemoryAccess &last = cache_pipeline_.back();
	if (last.valid && last.load != nullptr && !last.missing) {
		const RSEntry &load = *last.load;
		uint32_t raw = memory_.dcache().read(load.address, accessSize(load.inst.op));
		bus.request({load.rob_tag, extendLoaded(load.inst.op, raw)}, [this, &last] {
			remove(*last.load);
			last = MemoryAccess();
		});
	}
	if (forwarded_.valid) {
		bus.request({forwarded_.entry->rob_tag, forwarded_.value}, [this] {
			remove(*forwarded_.entry);
			forwarded_ = ForwardedLoad();
		});
	}
}

void LoadStoreQueue::advance() {
	if (forwarded_.valid) forwarded_.stalled = true;
	advancePipeline(cache_pipeline_);
}
