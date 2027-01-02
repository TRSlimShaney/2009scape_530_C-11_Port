#include "audio/PackedSamples.h"

#include <algorithm>
#include <limits>
#include <vector>

#include "cache/MediaFiles.h"
#include "core/Errors.h"

namespace rt4 {

namespace {

const int FILTERS = 5, SHIFTS = 13;
const int FACTORS[FILTERS][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};  // in 64ths, of the last sample and the one before

inline int guess(int filter, int last, int before) { return (last * FACTORS[filter][0] + before * FACTORS[filter][1] + 32) >> 6; }
inline int limited(int sample) { return std::max(-32768, std::min(sample, 32767)); }

#ifdef _EE
inline int quicklyLimited(int sample) {
    __asm__("pminw %0, %0, %1\n\tpmaxw %0, %0, %2" : "+r"(sample) : "r"(32767), "r"(-32768));
    return sample;
}
#else
inline int quicklyLimited(int sample) { return limited(sample); }
#endif

// A whole block; "in" is behind its two bytes at the start. By itself, so that the compiler has registers for all of it.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
void unpackBlock(const uint8_t* in, int16_t* made, int filter, int shift, int& lastOne, int& oneBefore) {
    const int ofLast = FACTORS[filter][0], ofBefore = FACTORS[filter][1];
    int last = lastOne, before = oneBefore;
    for (const uint8_t* const end = in + PackedSamples::PER_BLOCK / 2; in != end; in++, made += 2) {  // the lower half of a byte first
        const uint32_t both = *in;
        before = quicklyLimited(((last * ofLast + before * ofBefore + 32) >> 6) + ((int32_t)(both << 28) >> shift));
        made[0] = (int16_t)before;
        last = quicklyLimited(((before * ofLast + last * ofBefore + 32) >> 6) + ((int32_t)((both & 0xF0) << 24) >> shift));
        made[1] = (int16_t)last;
    }
    lastOne = last;
    oneBefore = before;
}

} // namespace

namespace {

struct Before { int last, before; };  // the two samples before a block

// Each way is tried, for the one that is closest. Returns the last two samples as they are unpacked. At the start of a loop there is
// another way to get there, which then counts as well.
template <typename RightAt> Before packBlock(const RightAt& rightAt, const Before& from, const Before* other, uint8_t* to) {
    const int PER_BLOCK = PackedSamples::PER_BLOCK;
    int64_t least = std::numeric_limits<int64_t>::max();
    int8_t steps[PackedSamples::PER_BLOCK] = {}, best[PackedSamples::PER_BLOCK] = {};
    int bestHead = 0;
    Before end = {0, 0};
    for (int filter = 0; filter < FILTERS; filter++) {
        for (int shift = 0; shift < SHIFTS; shift++) {
            const int size = 4096 >> shift;
            int a = from.last, b = from.before;
            int64_t error = 0;
            for (int i = 0; i < PER_BLOCK && error < least; i++) {
                const int right = rightAt(i), guessed = guess(filter, a, b), off = right - guessed;
                const int step = std::max(-8, std::min((off + (off < 0 ? -size / 2 : size / 2)) / size, 7));
                const int made = limited(guessed + step * size);
                steps[i] = (int8_t)step;
                error += (int64_t)(made - right) * (made - right);
                b = a;
                a = made;
            }
            if (other != nullptr) {
                int c = other->last, d = other->before;
                for (int i = 0; i < PER_BLOCK && error < least; i++) {
                    const int made = limited(guess(filter, c, d) + steps[i] * size);
                    error += (int64_t)(made - rightAt(i)) * (made - rightAt(i));
                    d = c;
                    c = made;
                }
            }
            if (error >= least) continue;
            least = error;
            std::copy(steps, steps + PER_BLOCK, best);
            bestHead = filter << 4 | shift;
            end = {a, b};
        }
    }
    to[0] = (uint8_t)bestHead;
    to[1] = 0;
    for (int i = 0; i < PER_BLOCK; i += 2) to[2 + i / 2] = (uint8_t)((best[i] & 15) | (best[i + 1] & 15) << 4);
    return end;
}

} // namespace

PackedSamples::PackedSamples(const Array<int8_t>& samples) : length_(samples.length()) {
    const int count = (length_ + PER_BLOCK - 1) / PER_BLOCK;
    blocks_ = Array<uint8_t>(count * BLOCK_BYTES);
    starts_ = Array<int16_t>((count + PER_START - 1) / PER_START * 2);
    Before before = {0, 0};
    for (int block = 0; block < count; block++) {
        if (block % PER_START == 0) {
            starts_[block / PER_START * 2] = (int16_t)before.last;
            starts_[block / PER_START * 2 + 1] = (int16_t)before.before;
        }
        const auto rightAt = [&](int i) { return block * PER_BLOCK + i < length_ ? samples[block * PER_BLOCK + i] * 256 : 0; };
        before = packBlock(rightAt, before, nullptr, blocks_.data() + block * BLOCK_BYTES);
    }
}

PackedSamples::PackedSamples(ArrayView<const int16_t> samples, int loopStart, int loopEnd) : length_(samples.length()) {
    const int count = (length_ + PER_BLOCK - 1) / PER_BLOCK, first = loopStart / PER_BLOCK, behind = loopEnd / PER_BLOCK;
    blocks_ = Array<uint8_t>(count * BLOCK_BYTES);
    starts_ = Array<int16_t>((count + PER_START - 1) / PER_START * 2);
    std::vector<Before> befores((size_t)count + 1, Before{0, 0});
    const auto pack = [&](int block, const Before& before, const Before* other) {
        const auto rightAt = [&](int i) { return block * PER_BLOCK + i < length_ ? (int)samples[block * PER_BLOCK + i] : 0; };
        befores[(size_t)block + 1] = packBlock(rightAt, before, other, blocks_.data() + block * BLOCK_BYTES);
    };
    for (int block = 0; block < count; block++) pack(block, befores[(size_t)block], nullptr);
    // The loop comes from its own end far more often than from what is before it. Each time round it is a little closer to that.
    for (int times = 0; times < 3 && first < behind; times++) {
        const Before end = befores[(size_t)behind], entry = befores[(size_t)first];
        pack(first, end, &entry);
        for (int block = first + 1; block < count; block++) pack(block, befores[(size_t)block], nullptr);
    }
    for (int block = 0; block < count; block += PER_START) {
        starts_[block / PER_START * 2] = (int16_t)befores[(size_t)block].last;
        starts_[block / PER_START * 2 + 1] = (int16_t)befores[(size_t)block].before;
    }
}

PackedSamples PackedSamples::elsewhere(int length) {
    PackedSamples packed;
    packed.length_ = length;
    return packed;
}

void PackedSamples::unpack(int from, int to, int16_t* samples, Place& place) const {
    if (from >= to) return;
    int block = from / PER_BLOCK;
    const int start = block / PER_START * PER_START, keepAt = std::max(block, (to - 6) / PER_BLOCK);
    int last, before;
    if (place.block >= start && place.block <= block) {
        block = place.block;
        last = place.last;
        before = place.before;
    } else {
        block = start;
        last = starts_[block / PER_START * 2];
        before = starts_[block / PER_START * 2 + 1];
    }
    for (int index = block * PER_BLOCK; index < to; block++) {
        if (block == keepAt) {
            place.block = block;
            place.last = (int16_t)last;
            place.before = (int16_t)before;
        }
        const uint8_t* const in = blocks_.data() + block * BLOCK_BYTES;
        const int filter = std::min(in[0] >> 4, FILTERS - 1), shift = 16 + std::min(in[0] & 15, SHIFTS - 1);
        int16_t part[PER_BLOCK];
        const bool isWhole = index >= from && index + PER_BLOCK <= to;
        unpackBlock(in + 2, isWhole ? samples + (index - from) : part, filter, shift, last, before);
        if (!isWhole) {
            const int first = std::max(from - index, 0), behind = std::min(to - index, +PER_BLOCK);
            if (first < behind) std::copy(part + first, part + behind, samples + (index + first - from));
        }
        index += PER_BLOCK;
    }
}

int PackedSamples::at(int index) const {
    int16_t sample = 0;
    Place place;
    unpack(index, index + 1, &sample, place);
    return sample;
}

PackedSamples::Place PackedSamples::placeOf(int index) const {
    int16_t sample = 0;
    Place place;
    unpack(index, index + 1, &sample, place);  // leaves that of the last block
    return place;
}

void PackedSamples::io(MediaBytes& bytes) {
    bytes.one(length_);
    if (length_ < 0) throw Error();
    const int count = (int)(((int64_t)length_ + PER_BLOCK - 1) / PER_BLOCK);
    bytes.all(starts_, (count + PER_START - 1) / PER_START * 2);
    bytes.all(blocks_, count * BLOCK_BYTES);
}

} // namespace rt4
