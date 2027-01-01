// Not in the original: the things that were read last from MediaFiles, as they are in the file. In a crowd the parts of the
// bodies are needed over and over again, and a hard drive takes some ten milliseconds to get to each.
//
// They are in blocks of memory, each filled from front to back. When the last one is full there is another if there is room
// for it, or else the oldest is emptied. What is used again when it is nearly the oldest is put in again.
#ifndef RT4_RECENTTHINGS_H
#define RT4_RECENTTHINGS_H

#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class RecentThings {
public:
    static const int LONGEST = 32 << 10;  // bytes; what is longer isn't kept
    static const int BLOCK = 64 << 10;

    RecentThings(int least, int most) : least_(least), most_(most) {}  // blocks; takes each when it is needed

    std::function<bool(int bytes)> hasRoom;  // for more than the least; if it is empty there is none

    bool has(int64_t key, int source) const;
    Array<int8_t> get(int64_t key, int source, bool& isPacked);  // null if it isn't there
    void put(int64_t key, int source, bool isPacked, const Array<int8_t>& bytes);
    void remove(int64_t key) { places_.erase(key); }
    void giveBack();  // all but the least
    int blocks() const { return (int)blocks_.size(); }

private:
    static const int ALIGNMENT = 8;
    struct Head {
        int64_t key;
        int32_t source, length, isPacked, unused;
    };
    struct Block {
        UniqueArray<int8_t> memory = UniqueArray<int8_t>(BLOCK);
        int used = 0;
        int64_t number = 0;  // one more than that of the block before it
    };
    struct Place {
        Block* block;
        int at;
    };

    const int least_, most_;
    std::vector<std::unique_ptr<Block>> blocks_;  // the oldest first
    std::unordered_map<int64_t, Place> places_;
    int64_t numbers_ = 0;

    static int lengthWithHead(int length) { return ((int)sizeof(Head) + length + ALIGNMENT - 1) & ~(ALIGNMENT - 1); }
    static Head headAt(const Place& place);
    void empty(Block& block);
    void nextBlock();
};

} // namespace rt4

#endif
