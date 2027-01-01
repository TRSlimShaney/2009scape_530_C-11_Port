#include "core/MemoryUse.h"

#include <atomic>

namespace rt4 {

namespace {

const int BLOCK = 8;  // what a console's heap needs beside each block, about

bool s_isCounted = false;
MemoryUse::Heap s_heap = {nullptr, nullptr, 0};
std::atomic<int64_t> s_bytes(0), s_peak(0);

} // namespace

void MemoryUse::start() { s_isCounted = true; }
void MemoryUse::askHeap(const Heap& heap) { s_heap = heap; }
int64_t MemoryUse::heapSize() { return s_heap.size; }
bool MemoryUse::wantsSizes() { return s_isCounted; }
bool MemoryUse::isCounted() { return s_isCounted || s_heap.used != nullptr; }
int64_t MemoryUse::bytes() { return s_heap.used != nullptr ? s_heap.used() : s_bytes.load(std::memory_order_relaxed); }
int64_t MemoryUse::takePeak() { return s_heap.takePeak != nullptr ? s_heap.takePeak() : s_peak.exchange(bytes(), std::memory_order_relaxed); }

void MemoryUse::add(int64_t bytes) {
    const int64_t now = s_bytes.fetch_add(bytes + BLOCK, std::memory_order_relaxed) + bytes + BLOCK;
    int64_t peak = s_peak.load(std::memory_order_relaxed);
    while (now > peak && !s_peak.compare_exchange_weak(peak, now, std::memory_order_relaxed)) {
    }
}

// A block from before the count started is taken off, too; those are few and small.
void MemoryUse::remove(int64_t bytes) { s_bytes.fetch_sub(bytes + BLOCK, std::memory_order_relaxed); }

} // namespace rt4
