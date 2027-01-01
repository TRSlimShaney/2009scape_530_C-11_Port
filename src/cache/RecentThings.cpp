#include "cache/RecentThings.h"

#include <algorithm>
#include <cstring>

namespace rt4 {

RecentThings::Head RecentThings::headAt(const Place& place) {
    Head head;
    std::memcpy(&head, place.block->memory.begin() + place.at, sizeof head);
    return head;
}

bool RecentThings::has(int64_t key, int source) const {
    const auto found = places_.find(key);
    return found != places_.end() && headAt(found->second).source == source;
}

Array<int8_t> RecentThings::get(int64_t key, int source, bool& isPacked) {
    const auto found = places_.find(key);
    if (found == places_.end()) return nullptr;
    const Place place = found->second;
    const Head head = headAt(place);
    if (head.source != source) return nullptr;
    const Array<int8_t> bytes(head.length);
    std::memcpy(bytes.data(), place.block->memory.begin() + place.at + sizeof head, (size_t)head.length);
    isPacked = head.isPacked != 0;
    if (blocks_.size() > 1 && numbers_ - place.block->number >= (int64_t)blocks_.size() * 3 / 4) put(key, source, isPacked, bytes);
    return bytes;
}

// Forgets what is in it, except where a newer one of the same has taken its place.
void RecentThings::empty(Block& block) {
    for (int at = 0; at < block.used;) {
        const Head head = headAt({&block, at});
        const auto found = places_.find(head.key);
        if (found != places_.end() && found->second.block == &block && found->second.at == at) places_.erase(found);
        at += lengthWithHead(head.length);
    }
    block.used = 0;
}

void RecentThings::nextBlock() {
    const int count = blocks();
    if (count < least_ || (count < most_ && hasRoom && hasRoom(BLOCK))) {
        blocks_.emplace_back(new Block());
    } else {
        empty(*blocks_.front());
        std::rotate(blocks_.begin(), blocks_.begin() + 1, blocks_.end());
    }
    blocks_.back()->number = ++numbers_;
}

void RecentThings::put(int64_t key, int source, bool isPacked, const Array<int8_t>& bytes) {
    if (bytes.length() > LONGEST || least_ < 1) return;
    const int taken = lengthWithHead(bytes.length());
    if (blocks_.empty() || blocks_.back()->used + taken > BLOCK) nextBlock();
    Block& block = *blocks_.back();
    const Head head = {key, source, bytes.length(), isPacked, 0};
    int8_t* const to = block.memory.begin() + block.used;
    std::memcpy(to, &head, sizeof head);
    std::memcpy(to + sizeof head, bytes.data(), (size_t)bytes.length());
    places_[key] = {&block, block.used};
    block.used += taken;
}

void RecentThings::giveBack() {
    const int more = blocks() - least_;
    if (more <= 0) return;
    for (int i = 0; i < more; i++) empty(*blocks_[(size_t)i]);
    blocks_.erase(blocks_.begin(), blocks_.begin() + more);
}

} // namespace rt4
