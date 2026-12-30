#ifndef RT4_PACKEDTILES_H
#define RT4_PACKEDTILES_H

#include <cstdint>
#include <memory>
#include <vector>

namespace rt4 {

// Not in the original, for want of memory: a number for each of 64 by 64 tiles, in as few bits as there are different ones.
class PackedTiles {
public:
    static const int COUNT = 64 * 64;

    bool isEmpty() const { return data_ == nullptr; }  // never set; at() is 0 then
    int at(int tile) const { return data_ == nullptr ? 0 : unpack(tile); }
    void set(const int* tiles);  // all of them

private:
    // How it is packed, the different numbers, and for each tile which of them it is. Where that is smaller, just for the
    // tiles that aren't 0, after a bit for each tile that says so and how many there are before each 32 of them.
    std::unique_ptr<uint32_t[]> data_;

    int unpack(int tile) const;
};

// Sets tiles one at a time. Those of one PackedTiles should come together, as they are unpacked for it.
class PackedTilesWriter {
public:
    PackedTilesWriter() : tiles_(PackedTiles::COUNT) {}
    void set(PackedTiles& target, int tile, int value) {
        if (target_ != &target) begin(target);
        tiles_[tile] = value;
    }
    void finish();  // has to be called after the last one

private:
    std::vector<int> tiles_;
    PackedTiles* target_ = nullptr;

    void begin(PackedTiles& target);
};

} // namespace rt4

#endif
