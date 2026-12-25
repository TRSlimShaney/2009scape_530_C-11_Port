// A checking operator new/delete for test builds (CMake option RT4_CHECKED_HEAP), standing in for an
// address sanitizer, which our Windows toolchain does not ship. It is linked into every executable.
//
//   - Each block has a guard after it: writing past the end is reported when the block is freed.
//   - A freed block is filled with 0xDD and held back for a while: a stale pointer read from it is
//     0xDDDD..., which faults at once, and a write to it is reported when the block is let go.
//     (Not blocks over 16 MB.)
//   - Freeing twice, or freeing something that was never allocated, is reported.
//   - checkedHeapLive() counts the live blocks, so a test can see that a part gives everything back.
//
// A report prints what happened and stops the program with exit code 99.
#include "CheckedHeap.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <new>

namespace {

const uint64_t kLive = 0xA110CA7EDB10C000ull;
const uint64_t kFreed = 0xF4EEDF4EEDF4EED0ull;
const unsigned char kGuardByte = 0xFD;
const unsigned char kFreedByte = 0xDD;
const size_t kGuard = 16;
const size_t kHeldBlocks = 1u << 16;
const size_t kHeldBytes = 96u << 20;
const size_t kTooBigToHold = 16u << 20;  // given back at once: a bad file can ask for 2 GB

struct Header {
    uint64_t state;
    size_t size;
};
static_assert(sizeof(Header) == 16, "keeps new's 16-byte alignment");

std::mutex heldLock;
Header* held[kHeldBlocks];  // a ring of freed blocks, oldest first
size_t heldFirst = 0, heldCount = 0, heldBytes = 0;
std::atomic<long long> liveBlocks(0), liveBytes(0);

[[noreturn]] void report(const char* what, const Header* h) {
    std::fprintf(stderr, "checked heap: %s (block %p, %llu bytes)\n", what, (const void*)(h + 1), (unsigned long long)h->size);
    std::fflush(stderr);
    std::_Exit(99);
}

void letGo(Header* h) {
    const unsigned char* p = reinterpret_cast<const unsigned char*>(h + 1);
    for (size_t i = 0; i < h->size; i++) {
        if (p[i] != kFreedByte) report("written to after it was freed", h);
    }
    h->state = 0;
    std::free(h);
}

void* allocate(size_t size) {
    Header* h = static_cast<Header*>(std::malloc(sizeof(Header) + size + kGuard));
    if (!h) return nullptr;
    h->state = kLive;
    h->size = size;
    std::memset(reinterpret_cast<unsigned char*>(h + 1) + size, kGuardByte, kGuard);
    liveBlocks.fetch_add(1, std::memory_order_relaxed);
    liveBytes.fetch_add((long long)size, std::memory_order_relaxed);
    return h + 1;
}

void release(void* p) {
    if (!p) return;
    Header* h = static_cast<Header*>(p) - 1;
    if (h->state == kFreed) report("freed twice", h);
    if (h->state != kLive) report("freed but never allocated", h);
    const unsigned char* guard = static_cast<unsigned char*>(p) + h->size;
    for (size_t i = 0; i < kGuard; i++) {
        if (guard[i] != kGuardByte) report("written past its end", h);
    }
    liveBlocks.fetch_sub(1, std::memory_order_relaxed);
    liveBytes.fetch_sub((long long)h->size, std::memory_order_relaxed);
    h->state = kFreed;
    if (h->size > kTooBigToHold) {
        std::free(h);
        return;
    }
    std::memset(p, kFreedByte, h->size);
    std::lock_guard<std::mutex> lock(heldLock);
    held[(heldFirst + heldCount++) % kHeldBlocks] = h;
    heldBytes += h->size;
    while (heldCount == kHeldBlocks || (heldBytes > kHeldBytes && heldCount > 1)) {
        Header* oldest = held[heldFirst];
        heldFirst = (heldFirst + 1) % kHeldBlocks;
        heldCount--;
        heldBytes -= oldest->size;
        letGo(oldest);
    }
}

void* allocateOrThrow(size_t size) {
    void* p = allocate(size);
    if (!p) throw std::bad_alloc();
    return p;
}

} // namespace

long long checkedHeapLive() { return liveBlocks.load(); }
long long checkedHeapLiveBytes() { return liveBytes.load(); }

void* operator new(size_t size) { return allocateOrThrow(size); }
void* operator new[](size_t size) { return allocateOrThrow(size); }
void* operator new(size_t size, const std::nothrow_t&) noexcept { return allocate(size); }
void* operator new[](size_t size, const std::nothrow_t&) noexcept { return allocate(size); }
void operator delete(void* p) noexcept { release(p); }
void operator delete[](void* p) noexcept { release(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { release(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { release(p); }
void operator delete(void* p, size_t) noexcept { release(p); }
void operator delete[](void* p, size_t) noexcept { release(p); }
