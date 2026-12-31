// Not in the original: memory for the tens of thousands of small objects a map is made of (its tiles, their ground and what
// stands on them). They share chunks instead of each being a block of the heap: that saves what the heap keeps beside
// every block, and leaves no small gaps between other things when the next map comes.
#ifndef RT4_MAPMEMORY_H
#define RT4_MAPMEMORY_H

#include <cstddef>

namespace rt4 {

// For the game thread only. A place that is given back is used again for something of the same size. The chunks go back to
// the heap once nothing is left in them, which is when a map is cleared.
class MapMemory {
public:
    static const size_t CHUNK = 16 * 1024, LARGEST = 256;  // in bytes; of a chunk and of an object

    static void* take(size_t size);
    static void give(void* place, size_t size) noexcept;  // the size it was taken with

    static int objects();
    static int chunks();
};

// A base for what is kept there: new and delete of the class then use it.
struct InMapMemory {
    static void* operator new(size_t size) { return MapMemory::take(size); }
    static void operator delete(void* place, size_t size) noexcept { MapMemory::give(place, size); }
};

} // namespace rt4

#endif
