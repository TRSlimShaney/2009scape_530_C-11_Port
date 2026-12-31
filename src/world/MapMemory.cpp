#include "world/MapMemory.h"

#include <cstdint>
#include <new>

namespace rt4 {

namespace {

const size_t UNIT = 8;  // sizes are rounded up to it; no object here needs a wider alignment

struct Free { Free* next; };
struct alignas(UNIT) Chunk { Chunk* next; };

Free* s_free[MapMemory::LARGEST / UNIT + 1];  // by size in units
Chunk* s_chunks;                              // the newest is the one with room
size_t s_used = MapMemory::CHUNK;             // of the newest
int s_objects, s_chunkCount;

void releaseAll() {
    while (s_chunks != nullptr) {
        Chunk* const next = s_chunks->next;
        ::operator delete(s_chunks);
        s_chunks = next;
    }
    for (Free*& first : s_free) first = nullptr;
    s_used = MapMemory::CHUNK;
    s_chunkCount = 0;
}

} // namespace

void* MapMemory::take(size_t size) {
    const size_t units = (size + UNIT - 1) / UNIT;
    if (size == 0 || size > LARGEST) throw std::bad_alloc();
    if (Free* const place = s_free[units]) {
        s_free[units] = place->next;
        s_objects++;
        return place;
    }
    if (s_used + units * UNIT > CHUNK) {
        Chunk* const chunk = static_cast<Chunk*>(::operator new(CHUNK));
        chunk->next = s_chunks;
        s_chunks = chunk;
        s_used = sizeof(Chunk);
        s_chunkCount++;
    }
    void* const place = reinterpret_cast<uint8_t*>(s_chunks) + s_used;
    s_used += units * UNIT;
    s_objects++;
    return place;
}

void MapMemory::give(void* place, size_t size) noexcept {
    if (place == nullptr) return;
    Free*& first = s_free[(size + UNIT - 1) / UNIT];
    first = new (place) Free{first};
    if (--s_objects == 0) releaseAll();
}

int MapMemory::objects() { return s_objects; }
int MapMemory::chunks() { return s_chunkCount; }

} // namespace rt4
