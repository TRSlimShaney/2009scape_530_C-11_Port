// Not in the original: the small things that were read last from MediaFiles, as they are in the file. In a crowd the parts of
// the bodies are needed over and over again, and a hard drive takes some ten milliseconds to get to each.
//
// They are in one piece of memory, where the newest takes the place of the oldest. One that is used again when it is nearly
// the oldest is put in again.
#ifndef RT4_RECENTTHINGS_H
#define RT4_RECENTTHINGS_H

#include <cstdint>
#include <unordered_map>

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class RecentThings {
public:
    static const int LONGEST = 8192;  // bytes; what is longer isn't kept

    explicit RecentThings(int size) : size_(size & ~(ALIGNMENT - 1)) {}  // takes the memory when it gets the first one

    bool has(int64_t key, int source) const;
    Array<int8_t> get(int64_t key, int source, bool& isPacked);  // null if it isn't there
    void put(int64_t key, int source, bool isPacked, const Array<int8_t>& bytes);
    void remove(int64_t key) { places_.erase(key); }

private:
    static const int ALIGNMENT = 8;
    struct Head {
        int64_t key;
        int32_t source, length, taken;  // taken: with the head and up to the next one
        int32_t isPacked;
    };

    const int size_;
    UniqueArray<int8_t> memory_;
    int64_t oldest_ = 0, next_ = 0;  // as if the memory went on for ever: the same place again after each size_
    std::unordered_map<int64_t, int64_t> places_;

    Head headAt(int64_t place) const;
    void makeRoom(int taken);
};

} // namespace rt4

#endif
