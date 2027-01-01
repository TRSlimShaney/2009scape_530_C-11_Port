// How much memory the program's own objects take: what comes from new. src/CountedHeap.cpp tells of it, in the client
// only and once counting is started. Libraries' and drivers' memory isn't in it.
#ifndef RT4_CORE_MEMORYUSE_H
#define RT4_CORE_MEMORYUSE_H

#include <cstdint>

namespace rt4 {

class MemoryUse {
public:
    static void start();  // before there are other threads
    // In place of that: a heap that knows all of this by itself
    struct Heap {
        int64_t (*used)();
        int64_t (*takePeak)();
        int64_t size;
    };
    static void askHeap(const Heap& heap);
    static int64_t heapSize();  // 0 if it isn't known
    static bool isCounted();
    static int64_t bytes();
    static int64_t takePeak();  // the most since the last call
    // For whatever makes the blocks
    static bool wantsSizes();
    static void add(int64_t bytes);
    static void remove(int64_t bytes);
};

} // namespace rt4

#endif
