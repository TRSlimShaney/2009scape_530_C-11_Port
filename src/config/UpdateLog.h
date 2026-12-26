#ifndef RT4_CONFIG_UPDATELOG_H
#define RT4_CONFIG_UPDATELOG_H

#include <array>

#include "core/UniqueArray.h"


namespace rt4 {

// Which of the client's variables (or inventories, or skills) have changed lately, for the interface
// components that want to know. Each reader remembers up to where it has read.
class UpdateLog {
public:
    UpdateLog() : ids_(), count_(0) {}

    void add(int id) { ids_[(size_t)count_++ % SIZE] = id; }
    void addAll() { count_ += SIZE; }  // everything may have changed

    bool isNewTo(int reader) const { return count_ > reader; }

    // Whether one of those ids (or any at all, if that is null) has changed since the reader last
    // looked, which is now.
    bool read(int& reader, ArrayView<const int> ids) const {
        const int first = reader;
        reader = count_;
        if (ids.empty() || count_ - first > SIZE) return true;
        for (int i = first; i < count_; i++) {
            for (int j = 0; j < ids.length(); j++) {
                if (ids[j] == ids_[(size_t)i % SIZE]) return true;
            }
        }
        return false;
    }

private:
    static const int SIZE = 32;
    std::array<int, SIZE> ids_;
    int count_;
};

} // namespace rt4

#endif
