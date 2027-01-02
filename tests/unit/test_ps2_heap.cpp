// The heap of the PlayStation 2 client (ps2/game/Heap.h), which is the same on any computer.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

#include "ps2/game/Heap.h"

namespace {

int s_failures = 0;
void expect(bool isRight, const char* what) {
    if (isRight) return;
    std::printf("FAIL %s\n", what);
    s_failures++;
}

struct Block {
    uint8_t* at;
    size_t size;
    uint8_t filled;
};

bool isWhole(const Block& block, size_t size) {
    for (size_t i = 0; i < size; i++) if (block.at[i] != block.filled) return false;
    return true;
}

// Every kind of block, in any order: none changes another, and the heap stays as it should be.
void anyOrder() {
    alignas(64) static uint8_t memory[1 << 20];
    static Heap heap;
    heap.start(memory + 12, sizeof memory - 12);
    std::mt19937 random(7);
    std::vector<Block> blocks;
    bool isRight = true, isAligned = true;
    for (int i = 0; i < 60000; i++) {
        const size_t size = random() % (random() % 60 == 0 ? 70000 : random() % 4 == 0 ? 3000 : 140);
        const int what = (int)(random() % 8);
        if (blocks.size() < 300 && what < 4) {
            const bool isSmall = what < 2;
            uint8_t* const at = static_cast<uint8_t*>(isSmall ? heap.take(size) : heap.takeAligned(what == 2 ? 16 : 64, size));
            if (at == nullptr) continue;
            isAligned = isAligned && reinterpret_cast<uintptr_t>(at) % (isSmall ? 8 : what == 2 ? 16 : 64) == 0;
            blocks.push_back(Block{at, size, (uint8_t)i});
            std::memset(at, (uint8_t)i, size);
        } else if (!blocks.empty()) {
            Block& block = blocks[random() % blocks.size()];
            isRight = isRight && isWhole(block, block.size);
            if (what == 7) {
                uint8_t* const at = static_cast<uint8_t*>(heap.resize(block.at, size));
                if (at == nullptr) continue;
                isAligned = isAligned && reinterpret_cast<uintptr_t>(at) % 8 == 0;
                block.at = at;
                isRight = isRight && isWhole(block, size < block.size ? size : block.size);
                block.size = size;
                std::memset(at, block.filled, size);
            } else {
                heap.give(block.at);
                block = blocks.back();
                blocks.pop_back();
            }
        }
        if (i % 500 == 0) isRight = isRight && heap.check() == nullptr;
    }
    expect(isRight, "blocks keep what is in them");
    expect(isAligned, "blocks are aligned");
}

// An ARP packet as the kit's TCP/IP makes it: a head of 16 bytes, and 28 of data behind room for 14 more, all of it at multiples of 16.
// It asks malloc for 64 bytes, and that is only enough if the block is at a multiple of 16, too.
void packets() {
    alignas(64) static uint8_t memory[1 << 18];
    static Heap heap;
    heap.start(memory, sizeof memory);
    bool fits = true;
    for (int i = 0; i < 1000; i++) {
        const uintptr_t at = reinterpret_cast<uintptr_t>(heap.takeAligned(16, 64));  // what malloc does in Malloc.cpp
        const uintptr_t data = (at + 14 + 31) & ~(uintptr_t)15;
        fits = fits && at != 0 && data + 28 <= at + 64;
    }
    expect(fits, "a packet of the TCP/IP fits into its block");
}

} // namespace

int main() {
    anyOrder();
    packets();
    std::printf(s_failures == 0 ? "ok\n" : "FAILED\n");
    return s_failures == 0 ? 0 : 1;
}
