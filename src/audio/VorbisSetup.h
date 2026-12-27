#ifndef RT4_VORBISSETUP_H
#define RT4_VORBISSETUP_H

#include <cstdint>
#include <vector>

#include "core/Array.h"

namespace rt4 {

// The parts of a Vorbis stream that come before the sound itself (see the Vorbis I specification).

class VorbisBits {
public:
    explicit VorbisBits(const Array<int8_t>& bytes) : bytes_(bytes) {}

    int read(int count);  // up to 32 bits, the lowest first
    bool readBit() { return read(1) != 0; }

private:
    const Array<int8_t> bytes_;
    int64_t position_ = 0;  // in bits
};

class VorbisCodebook {
public:
    explicit VorbisCodebook(VorbisBits& bits);

    int getDimensions() const { return dimensions_; }
    bool hasValues() const { return !values_.empty(); }
    int decode(VorbisBits& bits) const;                  // the number of an entry
    const float* decodeVector(VorbisBits& bits) const;  // the numbers it stands for, one for each dimension

private:
    int64_t valueCount() const { return (int64_t)entries_ * dimensions_; }
    void buildTree(const std::vector<int>& lengths);

    int dimensions_, entries_;
    // For each node of the code tree: where to go for a 1 (for a 0, it is the next node), or if
    // negative, the number of the entry inverted.
    std::vector<int> tree_;
    std::vector<float> values_;
};

// The rough shape of a spectrum: lines between points, on a scale of decibels.
class VorbisFloor {
public:
    typedef std::vector<int> Curve;  // the heights of the points, as they were packed

    explicit VorbisFloor(VorbisBits& bits);

    bool decode(VorbisBits& bits, const std::vector<VorbisCodebook>& codebooks, Curve& curve) const;  // false: silence
    void apply(const Curve& curve, std::vector<float>& spectrum, int size) const;
    void check(const std::vector<VorbisCodebook>& codebooks) const;  // throws if it needs one that isn't there

private:
    struct Class {
        int dimensions;
        int subclassBits;
        int masterBook;
        std::vector<int> books;
    };
    struct Point {
        int x;
        int left, right;  // its neighbours among the points before it
    };

    int range() const;

    std::vector<int> partitions_;  // their classes
    std::vector<Class> classes_;
    int multiplier_;
    std::vector<Point> points_;
    std::vector<int> order_;  // the points from left to right
};

// What is left of a spectrum when it is divided by the floor
class VorbisResidue {
public:
    explicit VorbisResidue(VorbisBits& bits);
    void decode(VorbisBits& bits, const std::vector<VorbisCodebook>& codebooks, std::vector<float>& spectrum, int size) const;
    void check(const std::vector<VorbisCodebook>& codebooks) const;

private:
    static const int PASSES = 8;

    int type_;
    int begin_, end_, partitionSize_;
    int classifications_, classBook_;
    std::vector<int> books_;  // for each pass of each classification; negative: none
};

struct VorbisMapping {
    int channel = 0;  // which submap the only channel uses
    std::vector<int> floors, residues;

    explicit VorbisMapping(VorbisBits& bits);
};

// Turns a spectrum into sound (the inverse MDCT).
class VorbisTransform {
public:
    explicit VorbisTransform(int size);
    int size() const { return size_; }
    void run(std::vector<float>& samples) const;  // the spectrum is in the first half

private:
    int size_;
    std::vector<float> a_, b_, c_;
    std::vector<int> reversed_;
};

struct VorbisSetup {
    struct Mode {
        bool isLong;
        int mapping;
    };

    explicit VorbisSetup(const Array<int8_t>& header);

    std::vector<VorbisTransform> transforms;  // for short and for long blocks
    std::vector<VorbisCodebook> codebooks;
    std::vector<VorbisFloor> floors;
    std::vector<VorbisResidue> residues;
    std::vector<VorbisMapping> mappings;
    std::vector<Mode> modes;
};

} // namespace rt4

#endif
