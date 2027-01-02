// Not in the original: memory that a console sets aside at its start for what is large and only there for a moment: what the
// scenery of a place is made of while a map loads, or the minimap while it is drawn. After a few maps there are two megabytes
// left, but hardly ever in one piece. An Array takes it by itself when it is large and the memory isn't taken yet.
#ifndef RT4_CORE_WORKSPACE_H
#define RT4_CORE_WORKSPACE_H

#include <cstddef>

namespace rt4 {

class Workspace {
public:
    static const size_t SMALLEST = 512 * 1024;  // in bytes: what is smaller finds a place elsewhere

    static void reserve(size_t size);  // once
    static bool isTaken() { return isTaken_; }

    // Null if it isn't large enough, is taken, or there is none. For the thread of the game.
    static void* take(size_t size) { return size < SMALLEST ? nullptr : takeLarge(size); }
    static bool give(void* block) {  // false if it isn't this one
        if (block != place_ || block == nullptr) return false;
        isTaken_ = false;
        return true;
    }

private:
    static void* takeLarge(size_t size);

    static void* place_;
    static size_t size_;
    static bool isTaken_;
};

} // namespace rt4

#endif
