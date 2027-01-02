// Not in the original: samples with 4 bits each, as the sound chips of consoles have them (ADPCM). A block of 28 samples takes
// 16 bytes, just as on a PlayStation 2: how the samples are guessed from the two before them and how large the steps are, a
// byte of flags for the chip, and then for each sample how far off the guess was.
#ifndef RT4_PACKEDSAMPLES_H
#define RT4_PACKEDSAMPLES_H

#include <cstdint>

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class MediaBytes;

class PackedSamples {
public:
    static const int PER_BLOCK = 28, BLOCK_BYTES = 16;

    // The two samples before a block, without which it can't be unpacked. A sound that goes on keeps where it is.
    struct Place {
        int block = -1;
        int16_t last = 0, before = 0;
    };

    PackedSamples() {}
    explicit PackedSamples(const Array<int8_t>& samples);
    // For a chip, with 16 bits. Those from loopStart up to loopEnd are played again and again: whole blocks, or none.
    PackedSamples(ArrayView<const int16_t> samples, int loopStart, int loopEnd);

    bool isEmpty() const { return length_ == 0; }
    int length() const { return length_; }
    void unpack(int from, int to, int16_t* samples, Place& place) const;  // 16 bits each
    int at(int index) const;  // takes longer
    Place placeOf(int index) const;  // of its block
    ArrayView<const uint8_t> blocks() const { return blocks_; }
    static PackedSamples elsewhere(int length);  // what a chip has in its own memory: only the length is known here
    void io(MediaBytes& bytes);  // for MediaFiles, both ways; throws if it can't be right

private:
    static const int PER_START = 16;  // blocks: so often the two samples before one are kept, to begin there
    int length_ = 0;
    Array<uint8_t> blocks_;
    Array<int16_t> starts_;  // pairs
};

} // namespace rt4

#endif
