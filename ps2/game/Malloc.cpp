// malloc and the others of the C library, with Heap. All of them are here, or the linker would take the library's, too.
//
// What they give is at a multiple of 16, which C promises here and the kit's TCP/IP counts on: in a small block at a multiple of 8 the
// last 4 bytes of an ARP packet were behind its end, in an object of the game. Only "new" gets Heap's small blocks, which save memory.
#include "Heap.h"

#include <cerrno>
#include <cstdio>
#include <cstring>

#include <kernel.h>
#include <malloc.h>
#include <reent.h>

#include "core/MemoryUse.h"

extern "C" {
void __malloc_lock(_reent*);  // client/Memory.cpp
void __malloc_unlock(_reent*);
extern uint8_t _end[];  // of the program
}

namespace {

Heap s_heap;

class Lock {
public:
    Lock() {
        __malloc_lock(nullptr);
        if (s_heap.isStarted()) return;
        s_heap.start(_end, (size_t)(static_cast<uint8_t*>(EndOfHeap()) - _end));
    }
    ~Lock() { __malloc_unlock(nullptr); }
};

void* orError(void* block, size_t size) {
    if (block == nullptr) errno = ENOMEM;
#ifdef PROFILE
    if (block == nullptr) std::printf("NO ROOM for %u bytes out of %p: %u of %u used, the largest hole %u\n", (unsigned)size, __builtin_return_address(0), (unsigned)s_heap.used(), (unsigned)s_heap.size(), (unsigned)s_heap.largestHole());
    static int layouts = 0;
    if (block == nullptr && (size < 1000000 || layouts == 0) && layouts++ < 3) s_heap.print();
    static bool isTold = false;
    if ((block == nullptr || size > 1000000) && !isTold) {  // and what may have called it
        isTold = block == nullptr;
        uint32_t here;
        std::printf("LARGE %u of %u used, the largest hole %u:", (unsigned)size, (unsigned)s_heap.used(), (unsigned)s_heap.largestHole());
        for (int i = 0, told = 0; i < 500 && told < 24; i++) {
            const uint32_t word = (&here)[i];
            if (word < 0x100000 || word >= (uint32_t)reinterpret_cast<uintptr_t>(_end) || (word & 3) != 0) continue;
            std::printf(" %x", (unsigned)word);
            told++;
        }
        std::printf("\n");
    }
#endif
    return block;
}

} // namespace

namespace rt4 {
MemoryUse::Heap heapForUse() {
    return {[]() -> int64_t { return (int64_t)s_heap.used(); }, []() -> int64_t { const Lock lock; return (int64_t)s_heap.takeMostUsed(); }, (int64_t)s_heap.size()};
}
}

extern "C" {

void* malloc(size_t size) {
    const Lock lock;
    return orError(s_heap.takeAligned(16, size), size);
}

void* mallocForNew(size_t size) {  // CountedHeap.cpp
    const Lock lock;
    return orError(s_heap.take(size), size);
}

void free(void* block) {
    const Lock lock;
    s_heap.give(block);
}

void* realloc(void* block, size_t size) {
    const Lock lock;
    return orError(s_heap.resize(block, size), size);
}

void* memalign(size_t alignment, size_t size) {
    const Lock lock;
    return orError(s_heap.takeAligned(alignment, size), size);
}

void* calloc(size_t count, size_t size) {
    size_t all;
    void* const block = __builtin_mul_overflow(count, size, &all) ? nullptr : malloc(all);
    if (block != nullptr) std::memset(block, 0, all);
    return block;
}

size_t malloc_usable_size(void* block) { return Heap::sizeIn(s_heap, block); }

struct mallinfo mallinfo() {
    const Lock lock;
    struct mallinfo info = {};
    info.arena = (int)s_heap.size();
    info.uordblks = (int)s_heap.used();
    info.fordblks = info.arena - info.uordblks;
    info.usmblks = (int)s_heap.mostUsed();
    info.keepcost = (int)s_heap.largestHole();
    return info;
}

void* _malloc_r(_reent*, size_t size) { return malloc(size); }
void _free_r(_reent*, void* block) { free(block); }
void* _realloc_r(_reent*, void* block, size_t size) { return realloc(block, size); }
void* _calloc_r(_reent*, size_t count, size_t size) { return calloc(count, size); }
void* _memalign_r(_reent*, size_t alignment, size_t size) { return memalign(alignment, size); }
size_t _malloc_usable_size_r(_reent*, void* block) { return malloc_usable_size(block); }

} // extern "C"
