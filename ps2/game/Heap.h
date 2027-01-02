// The memory for malloc, in one piece of fixed size. The kit's own malloc left so many holes that a client which used 15 MB of 24
// had no room for more after a few maps. Here small blocks, up to 512 bytes, are in pages of their own, all of one size in a page
// and without anything beside them; the others get nearly the smallest hole that is large enough, the largest of them its other end, and holes side by side are
// always joined. For one thread at a time.
#ifndef RT4_PS2_HEAP_H
#define RT4_PS2_HEAP_H

#include <cstddef>
#include <cstdint>

class Heap {
public:
    void start(void* from, size_t size);  // size: less than 2 GB
    bool isStarted() const { return base_ != nullptr; }

    void* take(size_t size);  // at a multiple of 16, or of 8 up to 512 bytes. Null if there is no room
    void* takeAligned(size_t alignment, size_t size);
    void* resize(void* block, size_t size);  // at a multiple of 16. Null, with the block as it was, if there is no room
    void give(void* block);
    static size_t sizeIn(const Heap& heap, const void* block);  // as much as may be used

    size_t size() const { return end_; }
    size_t used() const { return used_; }          // with what is beside the blocks and free in the pages
    size_t mostUsed() const { return mostUsed_; }
    size_t takeMostUsed() { const size_t most = mostUsed_; mostUsed_ = used_; return most; }  // since the last time
    size_t largestHole() const;
    void print() const;         // for tests: the holes, and what is between them
    const char* check() const;  // what is wrong with it, or null. Slow: for tests

private:
    typedef uint32_t Place;  // from base_; 0: none

    enum : uint32_t {
        PAGE = 8192, MOST_SMALL = 512, FINE = 128, STEP = 8, COARSE = 32, KINDS = MOST_SMALL / STEP,
        UNIT = 16, TAKEN = 1, TAKEN_BEFORE = 2, FLAGS = 15,  // in a block's first word, beside its size
        ROWS = 27, LARGE = 32 * 1024, COLUMNS = 16, MOST_TRIES = 24
    };
    struct Page;

    uint32_t& word(Place at) const { return *reinterpret_cast<uint32_t*>(base_ + at); }
    uint32_t sizeOf(Place block) const { return word(block) & ~FLAGS; }
    Page& page(Place at) const { return *reinterpret_cast<Page*>(base_ + at); }
    bool isInPage(Place at) const { return (pages_[at / PAGE / 8] >> (at / PAGE % 8) & 1) != 0; }
    static void listOf(uint32_t size, int& row, int& column);

    void addHole(Place block, uint32_t size);
    void removeHole(Place block);
    Place findHole(uint32_t size, uint32_t alignment, uint32_t& before) const;
    Place takeBlock(uint32_t size, uint32_t alignment);
    void giveBlock(Place block);
    void cut(Place block, uint32_t size);
    void* takeSmall(uint32_t kind);
    void giveSmall(Place at);

    uint8_t* base_ = nullptr;
    Place first_ = 0, end_ = 0;
    size_t used_ = 0, mostUsed_ = 0;
    uint32_t rows_ = 0, columns_[ROWS] = {};
    Place holes_[ROWS][COLUMNS] = {};
    Place withRoom_[KINDS + 1] = {};  // pages
    uint8_t pages_[32 * 1024 * 1024 / PAGE / 8] = {};
};

#endif
