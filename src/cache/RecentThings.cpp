#include "cache/RecentThings.h"

#include <cstring>

namespace rt4 {

RecentThings::Head RecentThings::headAt(int64_t place) const {
    Head head;
    std::memcpy(&head, memory_.begin() + place % size_, sizeof head);
    return head;
}

bool RecentThings::has(int64_t key, int source) const {
    const auto found = places_.find(key);
    return found != places_.end() && headAt(found->second).source == source;
}

Array<int8_t> RecentThings::get(int64_t key, int source, bool& isPacked) {
    const auto found = places_.find(key);
    if (found == places_.end()) return nullptr;
    const int64_t place = found->second;
    const Head head = headAt(place);
    if (head.source != source) return nullptr;
    const Array<int8_t> bytes(head.length);
    std::memcpy(bytes.data(), memory_.begin() + place % size_ + sizeof head, (size_t)head.length);
    isPacked = head.isPacked != 0;
    if (next_ - place > size_ / 4 * 3) put(key, source, isPacked, bytes);
    return bytes;
}

// The next one is in one piece: if there isn't enough up to the end, that is left empty.
void RecentThings::makeRoom(int taken) {
    const int left = size_ - (int)(next_ % size_);
    const auto drop = [this](int64_t end) {
        while (oldest_ < next_ && oldest_ + size_ < end) {
            const Head head = headAt(oldest_);
            const auto found = places_.find(head.key);
            if (found != places_.end() && found->second == oldest_) places_.erase(found);
            oldest_ += head.taken;
        }
    };
    if (left >= taken) return drop(next_ + taken);
    drop(next_ + left);
    if (left >= (int)sizeof(Head)) {
        const Head empty = {-1, 0, 0, left, 0};
        std::memcpy(memory_.begin() + next_ % size_, &empty, sizeof empty);
    }
    next_ += left;
    drop(next_ + taken);
}

void RecentThings::put(int64_t key, int source, bool isPacked, const Array<int8_t>& bytes) {
    if (bytes.length() > LONGEST || LONGEST * 4 > size_) return;
    if (memory_.length() == 0) memory_ = UniqueArray<int8_t>(size_);
    // At least a head is left at the end of the memory, or nothing.
    int taken = ((int)sizeof(Head) + bytes.length() + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
    const int left = size_ - (int)(next_ % size_);
    if (left >= taken && left - taken < (int)sizeof(Head)) taken = left;
    makeRoom(taken);
    const Head head = {key, source, bytes.length(), taken, isPacked};
    int8_t* const to = memory_.begin() + next_ % size_;
    std::memcpy(to, &head, sizeof head);
    std::memcpy(to + sizeof head, bytes.data(), (size_t)bytes.length());
    places_[key] = next_;
    next_ += taken;
}

} // namespace rt4
