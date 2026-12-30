#include "ui/PackedTiles.h"

#include <algorithm>

namespace rt4 {

namespace {

// data_[0]: how many different numbers, from bit 16 the bits for which one, and from bit 24 whether zeros are left out
const int WORDS = PackedTiles::COUNT / 32;
const int BEFORE_WORDS = WORDS / 2;  // 16 bits for each word

int bitsIn(uint32_t word) {
    word -= word >> 1 & 0x55555555;
    word = (word & 0x33333333) + (word >> 2 & 0x33333333);
    return (int)(((word + (word >> 4)) & 0x0F0F0F0F) * 0x01010101 >> 24);
}

struct Packing {
    std::vector<int> values;  // the different ones, in order
    int bits = 0, count = 0;  // of which one, and how many of these

    Packing(const int* tiles, bool skipsZeros) {
        for (int i = 0; i < PackedTiles::COUNT; i++) {
            if (skipsZeros && tiles[i] == 0) continue;
            count++;
            if (values.empty() || values.back() != tiles[i]) values.push_back(tiles[i]);
        }
        std::sort(values.begin(), values.end());
        values.erase(std::unique(values.begin(), values.end()), values.end());
        while ((1 << bits) < (int)values.size()) bits++;
    }
    int size() const { return (int)values.size() + (count * bits + 31) / 32 + 1; }  // one more, as they are read two at a time
};

} // namespace

void PackedTiles::set(const int* tiles) {
    const Packing all(tiles, false), some(tiles, true);
    const bool skipsZeros = !some.values.empty() && WORDS + BEFORE_WORDS + some.size() < all.size();
    const Packing& best = skipsZeros ? some : all;
    data_.reset(new uint32_t[(size_t)(1 + (skipsZeros ? WORDS + BEFORE_WORDS : 0) + best.size())]());
    data_[0] = (uint32_t)best.values.size() | (uint32_t)best.bits << 16 | (uint32_t)skipsZeros << 24;
    std::copy(best.values.begin(), best.values.end(), data_.get() + 1);
    uint32_t* const isThere = data_.get() + 1 + best.values.size();
    uint32_t* const before = isThere + WORDS;
    uint32_t* const which = skipsZeros ? before + BEFORE_WORDS : isThere;
    int done = 0;
    for (int i = 0; i < COUNT; i++) {
        if (skipsZeros) {
            if (i % 32 == 0) before[i / 64] |= (uint32_t)done << (i / 32 % 2 * 16);
            if (tiles[i] == 0) continue;
            isThere[i / 32] |= 1u << (i % 32);
        }
        const uint32_t value = (uint32_t)(std::lower_bound(best.values.begin(), best.values.end(), tiles[i]) - best.values.begin());
        const int bit = done++ * best.bits, shift = bit % 32;
        which[bit / 32] |= value << shift;
        if (shift + best.bits > 32) which[bit / 32 + 1] |= value >> (32 - shift);
    }
}

int PackedTiles::unpack(int tile) const {
    const uint32_t how = data_[0];
    const uint32_t* const values = data_.get() + 1;
    const uint32_t* which = values + (how & 0xFFFF);
    const int bits = (int)(how >> 16 & 0xFF);
    int place = tile;
    if (how >> 24 != 0) {
        const uint32_t word = which[tile / 32], bit = 1u << (tile % 32);
        if ((word & bit) == 0) return 0;
        place = (int)(which[WORDS + tile / 64] >> (tile / 32 % 2 * 16) & 0xFFFF) + bitsIn(word & (bit - 1));
        which += WORDS + BEFORE_WORDS;
    }
    const int at = place * bits, shift = at % 32;
    uint32_t value = which[at / 32] >> shift;
    if (shift + bits > 32) value |= which[at / 32 + 1] << (32 - shift);
    return (int)values[value & ((1u << bits) - 1)];
}

void PackedTilesWriter::begin(PackedTiles& target) {
    finish();
    for (int i = 0; i < PackedTiles::COUNT; i++) tiles_[i] = target.at(i);
    target_ = &target;
}

void PackedTilesWriter::finish() {
    if (target_ != nullptr) target_->set(tiles_.data());
    target_ = nullptr;
}

} // namespace rt4
