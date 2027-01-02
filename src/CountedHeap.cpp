// new and delete of the client, which count what they give for core/MemoryUse.h when that is wanted. The heap knows how
// large a block is, so nothing is kept beside it.
#include <cstdlib>
#include <new>
#if defined(_WIN32) || defined(__linux__) || defined(_EE)
#include <malloc.h>
#elif defined(__APPLE__)
#include <malloc/malloc.h>
#endif

#include "core/MemoryUse.h"

#ifdef _EE
extern "C" void* mallocForNew(size_t size) __attribute__((weak));  // ps2/game/Malloc.cpp: small ones are packed more tightly than malloc may
#endif

namespace {

void* takeFromHeap(size_t size) {
#ifdef _EE
    if (mallocForNew != nullptr) return mallocForNew(size);
#endif
    return std::malloc(size);
}

size_t sizeOf(void* block) {
#if defined(_WIN32)
    return _msize(block);
#elif defined(__APPLE__)
    return malloc_size(block);
#elif defined(__linux__) || defined(_EE)
    return malloc_usable_size(block);
#else
    (void)block;
    return 0;
#endif
}

void* take(size_t size) noexcept {
    void* const block = takeFromHeap(size == 0 ? 1 : size);
    if (block != nullptr && rt4::MemoryUse::wantsSizes()) rt4::MemoryUse::add((int64_t)sizeOf(block));
    return block;
}

void* takeOrThrow(size_t size) {
    void* const block = take(size);
    if (block == nullptr) throw std::bad_alloc();
    return block;
}

void give(void* block) noexcept {
    if (block != nullptr && rt4::MemoryUse::wantsSizes()) rt4::MemoryUse::remove((int64_t)sizeOf(block));
    std::free(block);
}

} // namespace

void* operator new(size_t size) { return takeOrThrow(size); }
void* operator new[](size_t size) { return takeOrThrow(size); }
void* operator new(size_t size, const std::nothrow_t&) noexcept { return take(size); }
void* operator new[](size_t size, const std::nothrow_t&) noexcept { return take(size); }
void operator delete(void* block) noexcept { give(block); }
void operator delete[](void* block) noexcept { give(block); }
void operator delete(void* block, const std::nothrow_t&) noexcept { give(block); }
void operator delete[](void* block, const std::nothrow_t&) noexcept { give(block); }
