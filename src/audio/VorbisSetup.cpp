#include "audio/VorbisSetup.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <numeric>

#include "core/Errors.h"
#include "core/Arithmetic.h"
#include "core/IntUtils.h"

namespace rt4 {

namespace {

const double PI = 3.141592653589793;

// The heights of a floor as factors: 256 steps from about -140 decibels to 0
const float FACTORS[256] = {
    1.0649863E-7f, 1.1341951E-7f, 1.2079015E-7f, 1.2863978E-7f, 1.369995E-7f, 1.459025E-7f, 1.5538409E-7f,
    1.6548181E-7f, 1.7623574E-7f, 1.8768856E-7f, 1.998856E-7f, 2.128753E-7f, 2.2670913E-7f, 2.4144197E-7f,
    2.5713223E-7f, 2.7384212E-7f, 2.9163792E-7f, 3.1059022E-7f, 3.307741E-7f, 3.5226967E-7f, 3.7516213E-7f,
    3.995423E-7f, 4.255068E-7f, 4.5315863E-7f, 4.8260745E-7f, 5.1397E-7f, 5.4737063E-7f, 5.829419E-7f, 6.208247E-7f,
    6.611694E-7f, 7.041359E-7f, 7.4989464E-7f, 7.98627E-7f, 8.505263E-7f, 9.057983E-7f, 9.646621E-7f, 1.0273513E-6f,
    1.0941144E-6f, 1.1652161E-6f, 1.2409384E-6f, 1.3215816E-6f, 1.4074654E-6f, 1.4989305E-6f, 1.5963394E-6f,
    1.7000785E-6f, 1.8105592E-6f, 1.9282195E-6f, 2.053526E-6f, 2.1869757E-6f, 2.3290977E-6f, 2.4804558E-6f,
    2.6416496E-6f, 2.813319E-6f, 2.9961443E-6f, 3.1908505E-6f, 3.39821E-6f, 3.619045E-6f, 3.8542307E-6f,
    4.1047006E-6f, 4.371447E-6f, 4.6555283E-6f, 4.958071E-6f, 5.280274E-6f, 5.623416E-6f, 5.988857E-6f, 6.3780467E-6f,
    6.7925284E-6f, 7.2339453E-6f, 7.704048E-6f, 8.2047E-6f, 8.737888E-6f, 9.305725E-6f, 9.910464E-6f, 1.0554501E-5f,
    1.1240392E-5f, 1.1970856E-5f, 1.2748789E-5f, 1.3577278E-5f, 1.4459606E-5f, 1.5399271E-5f, 1.6400005E-5f,
    1.7465769E-5f, 1.8600793E-5f, 1.9809577E-5f, 2.1096914E-5f, 2.2467912E-5f, 2.3928002E-5f, 2.5482977E-5f,
    2.7139005E-5f, 2.890265E-5f, 3.078091E-5f, 3.2781227E-5f, 3.4911533E-5f, 3.718028E-5f, 3.9596467E-5f,
    4.2169668E-5f, 4.491009E-5f, 4.7828602E-5f, 5.0936775E-5f, 5.424693E-5f, 5.7772202E-5f, 6.152657E-5f,
    6.552491E-5f, 6.9783084E-5f, 7.4317984E-5f, 7.914758E-5f, 8.429104E-5f, 8.976875E-5f, 9.560242E-5f, 1.0181521E-4f,
    1.0843174E-4f, 1.1547824E-4f, 1.2298267E-4f, 1.3097477E-4f, 1.3948625E-4f, 1.4855085E-4f, 1.5820454E-4f,
    1.6848555E-4f, 1.7943469E-4f, 1.9109536E-4f, 2.0351382E-4f, 2.167393E-4f, 2.3082423E-4f, 2.4582449E-4f,
    2.6179955E-4f, 2.7881275E-4f, 2.9693157E-4f, 3.1622787E-4f, 3.3677815E-4f, 3.5866388E-4f, 3.8197188E-4f,
    4.0679457E-4f, 4.3323037E-4f, 4.613841E-4f, 4.913675E-4f, 5.2329927E-4f, 5.573062E-4f, 5.935231E-4f,
    6.320936E-4f, 6.731706E-4f, 7.16917E-4f, 7.635063E-4f, 8.1312325E-4f, 8.6596457E-4f, 9.2223985E-4f, 9.821722E-4f,
    0.0010459992f, 0.0011139743f, 0.0011863665f, 0.0012634633f, 0.0013455702f, 0.0014330129f, 0.0015261382f,
    0.0016253153f, 0.0017309374f, 0.0018434235f, 0.0019632196f, 0.0020908006f, 0.0022266726f, 0.0023713743f,
    0.0025254795f, 0.0026895993f, 0.0028643848f, 0.0030505287f, 0.003248769f, 0.0034598925f, 0.0036847359f,
    0.0039241905f, 0.0041792067f, 0.004450795f, 0.004740033f, 0.005048067f, 0.0053761187f, 0.005725489f,
    0.0060975635f, 0.0064938175f, 0.0069158226f, 0.0073652514f, 0.007843887f, 0.008353627f, 0.008896492f,
    0.009474637f, 0.010090352f, 0.01074608f, 0.011444421f, 0.012188144f, 0.012980198f, 0.013823725f, 0.014722068f,
    0.015678791f, 0.016697686f, 0.017782796f, 0.018938422f, 0.020169148f, 0.021479854f, 0.022875736f, 0.02436233f,
    0.025945531f, 0.027631618f, 0.029427277f, 0.031339627f, 0.03337625f, 0.035545226f, 0.037855156f, 0.0403152f,
    0.042935107f, 0.045725275f, 0.048696756f, 0.05186135f, 0.05523159f, 0.05882085f, 0.062643364f, 0.06671428f,
    0.07104975f, 0.075666964f, 0.08058423f, 0.08582105f, 0.09139818f, 0.097337745f, 0.1036633f, 0.11039993f,
    0.11757434f, 0.12521498f, 0.13335215f, 0.14201812f, 0.15124726f, 0.16107617f, 0.1715438f, 0.18269168f,
    0.19456401f, 0.20720787f, 0.22067343f, 0.23501402f, 0.25028655f, 0.26655158f, 0.28387362f, 0.3023213f,
    0.32196787f, 0.34289113f, 0.36517414f, 0.3889052f, 0.41417846f, 0.44109413f, 0.4697589f, 0.50028646f,
    0.53279793f, 0.5674221f, 0.6042964f, 0.64356697f, 0.6853896f, 0.72993004f, 0.777365f, 0.8278826f, 0.88168305f,
    0.9389798f, 1.0f};

float readFloat(VorbisBits& bits) {
    const int packed = bits.read(32);
    const int mantissa = packed & 0x1FFFFF, exponent = (packed >> 21) & 0x3FF;
    return (float)((double)(packed < 0 ? -mantissa : mantissa) * std::pow(2.0, (double)(exponent - 788)));
}

template <typename Part>
std::vector<Part> readParts(VorbisBits& bits, int count) {
    std::vector<Part> parts;
    parts.reserve(count);
    for (int i = 0; i < count; i++) parts.emplace_back(bits);
    return parts;
}

} // namespace

// Past the end of the bytes, all bits are 0.
int VorbisBits::read(int count) {
    uint32_t value = 0;
    for (int done = 0; done < count;) {
        const int64_t byte = position_ >> 3;
        const int bit = (int)(position_ & 7);
        const int part = std::min(8 - bit, count - done);
        if (byte < bytes_.length()) value |= (uint32_t)((bytes_.at((int)byte) & 0xFF) >> bit & ((1 << part) - 1)) << done;
        position_ += part;
        done += part;
    }
    return (int)value;
}

// ---- codebooks -----------------------------------------------------------------------------

VorbisCodebook::VorbisCodebook(VorbisBits& bits) {
    bits.read(24);  // "BCV"
    dimensions_ = bits.read(16);
    entries_ = bits.read(24);
    if (dimensions_ == 0 || entries_ == 0) throw Error("Empty codebook");
    std::vector<int> lengths(entries_);  // of the entries' codes
    if (bits.readBit()) {
        int length = bits.read(5) + 1;
        for (int entry = 0; entry < entries_; length++) {
            const int count = bits.read(ints::bitLength(entries_ - entry));
            if (length > 32 || count > entries_ - entry) throw Error("Bad codebook");
            std::fill_n(lengths.begin() + entry, count, length);
            entry += count;
        }
    } else {
        const bool sparse = bits.readBit();
        for (int& length : lengths) length = sparse && !bits.readBit() ? 0 : bits.read(5) + 1;
    }
    buildTree(lengths);

    const int lookup = bits.read(4);
    if (lookup == 0) return;
    const float least = readFloat(bits);
    const float step = readFloat(bits);
    const int valueBits = bits.read(4) + 1;
    const bool sums = bits.readBit();  // each number is added to the one before it
    if (valueCount() > 1 << 24) throw Error("Too large a codebook");
    int count = entries_ * dimensions_;
    if (lookup == 1) {
        // The most values of which there are not more combinations than entries
        count = truncToInt(std::pow((double)entries_, 1.0 / (double)dimensions_)) + 1;
        const auto isTooMany = [this](int64_t values) {
            int64_t combinations = 1;
            for (int i = 0; i < dimensions_ && values > 1 && combinations <= entries_; i++) combinations *= values;
            return combinations > entries_;
        };
        while (isTooMany(count)) count--;
    }
    std::vector<int> factors(count);
    for (int& factor : factors) factor = bits.read(valueBits);
    values_.reserve(entries_ * dimensions_);
    for (int entry = 0; entry < entries_; entry++) {
        float last = 0.0f;
        int64_t divisor = 1;
        for (int i = 0; i < dimensions_; i++) {
            const int factor = factors[lookup == 1 ? (int)(entry / divisor % count) : entry * dimensions_ + i];
            const float value = (float)factor * step + least + last;
            values_.push_back(value);
            if (sums) last = value;
            if (divisor <= entries_) divisor *= count;
        }
    }
}

// The codes aren't given, but follow from their lengths: each entry gets the lowest one that is left.
void VorbisCodebook::buildTree(const std::vector<int>& lengths) {
    std::vector<uint32_t> codes(entries_);  // from the highest bit down
    uint32_t nextCodes[33] = {};            // for each length
    for (int entry = 0; entry < entries_; entry++) {
        const int length = lengths[entry];
        if (length == 0) continue;
        const uint32_t code = codes[entry] = nextCodes[length];
        const uint32_t lowest = 1U << (32 - length);
        uint32_t next;
        if ((code & lowest) == 0) {
            next = code | lowest;
            for (int shorter = length - 1; shorter >= 1 && nextCodes[shorter] == code; shorter--) {
                const uint32_t bit = 1U << (32 - shorter);
                if ((code & bit) != 0) {
                    nextCodes[shorter] = nextCodes[shorter - 1];
                    break;
                }
                nextCodes[shorter] = code | bit;
            }
        } else {
            next = nextCodes[length - 1];
        }
        nextCodes[length] = next;
        for (int longer = length + 1; longer <= 32; longer++) {
            if (nextCodes[longer] == code) nextCodes[longer] = next;
        }
    }
    size_t used = 0;
    const auto reach = [this](size_t node) {
        if (node >= tree_.size()) tree_.resize(node + 1);
    };
    reach(0);
    for (int entry = 0; entry < entries_; entry++) {
        size_t node = 0;
        for (int depth = 0; depth < lengths[entry]; depth++) {
            if ((codes[entry] & (0x80000000U >> depth)) == 0) {
                node++;
            } else {
                if (tree_[node] == 0) tree_[node] = (int)used;
                if (tree_[node] < 0) throw Error("Bad codebook");  // the code of another entry ends here
                node = tree_[node];
            }
            reach(node);
        }
        if (lengths[entry] == 0) continue;
        tree_[node] = ~entry;
        used = std::max(used, node + 1);
    }
}

int VorbisCodebook::decode(VorbisBits& bits) const {
    int node = 0;
    while (node < (int)tree_.size() && tree_[node] >= 0) node = bits.readBit() ? tree_[node] : node + 1;
    if (node >= (int)tree_.size()) throw Error("No such code");
    return ~tree_[node];
}

const float* VorbisCodebook::decodeVector(VorbisBits& bits) const { return &values_[decode(bits) * dimensions_]; }

// ---- floors --------------------------------------------------------------------------------

VorbisFloor::VorbisFloor(VorbisBits& bits) {
    if (bits.read(16) != 1) throw Error("unknown type of floor");
    partitions_.resize(bits.read(5));
    int classCount = 0;
    for (int& partition : partitions_) {
        partition = bits.read(4);
        classCount = std::max(classCount, partition + 1);
    }
    classes_.resize(classCount);
    for (Class& c : classes_) {
        c.dimensions = bits.read(3) + 1;
        c.subclassBits = bits.read(2);
        c.masterBook = c.subclassBits != 0 ? bits.read(8) : 0;
        c.books.resize(1 << c.subclassBits);
        for (int& book : c.books) book = bits.read(8) - 1;
    }
    multiplier_ = bits.read(2) + 1;
    const int widthBits = bits.read(4);
    points_.push_back(Point{0, 0, 0});
    points_.push_back(Point{1 << widthBits, 0, 0});
    for (int partition : partitions_) {
        for (int i = 0; i < classes_[partition].dimensions; i++) {
            Point point = {bits.read(widthBits), 0, 1};
            for (size_t j = 0; j < points_.size(); j++) {
                const int x = points_[j].x;
                if (x < point.x && x > points_[point.left].x) point.left = (int)j;
                if (x > point.x && x < points_[point.right].x) point.right = (int)j;
            }
            points_.push_back(point);
        }
    }
    order_.resize(points_.size());
    std::iota(order_.begin(), order_.end(), 0);
    std::sort(order_.begin(), order_.end(), [this](int a, int b) { return points_[a].x < points_[b].x; });
    for (size_t i = 1; i < order_.size(); i++) {
        if (points_[order_[i]].x == points_[order_[i - 1]].x) throw Error("Bad floor");
    }
}

void VorbisFloor::check(const std::vector<VorbisCodebook>& codebooks) const {
    const int count = (int)codebooks.size();
    for (const Class& c : classes_) {
        if (c.masterBook >= count) throw Error("Bad codebook of a floor");
        for (const int book : c.books) {
            if (book >= count) throw Error("Bad codebook of a floor");
        }
    }
}

int VorbisFloor::range() const {
    static const int RANGES[] = {256, 128, 86, 64};
    return RANGES[multiplier_ - 1];
}

bool VorbisFloor::decode(VorbisBits& bits, const std::vector<VorbisCodebook>& codebooks, Curve& curve) const {
    if (!bits.readBit()) return false;
    const int heightBits = ints::bitLength(range() - 1);
    curve.push_back(bits.read(heightBits));
    curve.push_back(bits.read(heightBits));
    for (int partition : partitions_) {
        const Class& c = classes_[partition];
        int subclasses = c.subclassBits > 0 ? codebooks[c.masterBook].decode(bits) : 0;
        for (int i = 0; i < c.dimensions; i++) {
            const int book = c.books[subclasses & ((1 << c.subclassBits) - 1)];
            subclasses >>= c.subclassBits;
            curve.push_back(book >= 0 ? codebooks[book].decode(bits) : 0);
        }
    }
    return true;
}

void VorbisFloor::apply(const Curve& curve, std::vector<float>& spectrum, int size) const {
    // Each height tells how far the point is off the line between its neighbours; 0 if it is on it.
    std::vector<int> heights(curve);
    std::vector<bool> used(curve.size());
    used[0] = used[1] = true;
    for (size_t i = 2; i < points_.size(); i++) {
        const Point& point = points_[i];
        const int leftX = points_[point.left].x, leftHeight = heights[point.left], rise = heights[point.right] - leftHeight;
        const int change = std::abs(rise) * (point.x - leftX) / (points_[point.right].x - leftX);
        const int expected = rise < 0 ? leftHeight - change : leftHeight + change;
        const int packed = curve[i];
        if (packed == 0) {
            heights[i] = expected;
            continue;
        }
        used[point.left] = used[point.right] = used[i] = true;
        // Up and down in turns, until one side has no room left
        const int above = range() - expected, below = expected;
        if (packed >= 2 * std::min(above, below)) heights[i] = above > below ? packed : range() - 1 - packed;
        else heights[i] = (packed & 1) == 0 ? expected + packed / 2 : expected - (packed + 1) / 2;
    }

    for (const int each : heights) {
        if (each < 0 || each >= range()) throw Error("Bad height of a floor");
    }

    int x = 0, height = heights[0] * multiplier_;
    for (size_t i = 1; i < order_.size() && x < size; i++) {
        if (!used[order_[i]]) continue;
        const int endX = points_[order_[i]].x, endHeight = heights[order_[i]] * multiplier_;
        const int width = endX - x, rise = endHeight - height;
        const int slope = rise / width, rest = std::abs(rise) - std::abs(slope) * width;
        int error = 0;
        for (; x < std::min(endX, size); x++) {
            spectrum[x] *= FACTORS[height];
            height += slope;
            error += rest;
            if (error >= width) {
                error -= width;
                height += rise < 0 ? -1 : 1;
            }
        }
        height = endHeight;
    }
    for (; x < size; x++) spectrum[x] *= FACTORS[height];
}

// ---- residues and mappings -----------------------------------------------------------------

VorbisResidue::VorbisResidue(VorbisBits& bits) {
    type_ = bits.read(16);
    begin_ = bits.read(24);
    end_ = bits.read(24);
    partitionSize_ = bits.read(24) + 1;
    classifications_ = bits.read(6) + 1;
    classBook_ = bits.read(8);
    std::vector<int> passes(classifications_);  // a bit for each that has a book
    for (int& bitmap : passes) {
        bitmap = bits.read(3);
        if (bits.readBit()) bitmap |= bits.read(5) << 3;
    }
    books_.resize(classifications_ * PASSES);
    for (size_t i = 0; i < books_.size(); i++) {
        books_[i] = (passes[i / PASSES] >> (i % PASSES) & 1) == 0 ? -1 : bits.read(8);
    }
}

void VorbisResidue::check(const std::vector<VorbisCodebook>& codebooks) const {
    const int count = (int)codebooks.size();
    if (end_ < begin_ || classBook_ >= count) throw Error("Bad residue");
    for (const int book : books_) {
        if (book >= count || (book >= 0 && !codebooks[book].hasValues())) throw Error("Bad codebook of a residue");
    }
}

void VorbisResidue::decode(VorbisBits& bits, const std::vector<VorbisCodebook>& codebooks, std::vector<float>& spectrum, int size) const {
    if (end_ > (int)spectrum.size()) throw Error("Bad residue");
    std::fill_n(spectrum.begin(), size, 0.0f);
    const VorbisCodebook& classBook = codebooks[classBook_];
    const int partitionsAtOnce = classBook.getDimensions();
    const int partitions = (end_ - begin_) / partitionSize_;
    std::vector<int> classes(partitions + partitionsAtOnce);
    for (int pass = 0; pass < PASSES; pass++) {
        for (int partition = 0; partition < partitions; partition++) {
            if (pass == 0 && partition % partitionsAtOnce == 0) {
                int packed = classBook.decode(bits);
                for (int i = partitionsAtOnce - 1; i >= 0; i--) {
                    classes[partition + i] = packed % classifications_;
                    packed /= classifications_;
                }
            }
            const int book = books_[classes[partition] * PASSES + pass];
            if (book < 0) continue;
            const VorbisCodebook& codebook = codebooks[book];
            const int dimensions = codebook.getDimensions();
            float* const target = &spectrum[begin_ + partition * partitionSize_];
            const int vectors = divide(partitionSize_, dimensions);
            for (int i = 0; i < vectors; i++) {
                const float* const values = codebook.decodeVector(bits);
                for (int j = 0; j < dimensions; j++) target[type_ == 0 ? i + j * vectors : i * dimensions + j] += values[j];
            }
        }
    }
}

VorbisMapping::VorbisMapping(VorbisBits& bits) {
    bits.read(16);  // the type
    const int submaps = bits.readBit() ? bits.read(4) + 1 : 1;
    if (bits.readBit()) bits.read(8);  // (stereo coupling)
    bits.read(2);
    if (submaps > 1) channel = bits.read(4);
    for (int i = 0; i < submaps; i++) {
        bits.read(8);
        floors.push_back(bits.read(8));
        residues.push_back(bits.read(8));
    }
    if (channel >= submaps) throw Error("Bad mapping");
}

// ---- transform -----------------------------------------------------------------------------

VorbisTransform::VorbisTransform(int size) : size_(size), a_(size / 2), b_(size / 2), c_(size / 4), reversed_(size / 8) {
    for (int i = 0; i < size / 4; i++) {
        a_[i * 2] = (float)std::cos((double)(i * 4) * PI / (double)size);
        a_[i * 2 + 1] = -(float)std::sin((double)(i * 4) * PI / (double)size);
        b_[i * 2] = (float)std::cos((double)(i * 2 + 1) * PI / (double)(size * 2));
        b_[i * 2 + 1] = (float)std::sin((double)(i * 2 + 1) * PI / (double)(size * 2));
    }
    const int bits = ints::bitLength(size / 8 - 1);
    for (int i = 0; i < size / 8; i++) {
        c_[i * 2] = (float)std::cos((double)(i * 4 + 2) * PI / (double)size);
        c_[i * 2 + 1] = -(float)std::sin((double)(i * 4 + 2) * PI / (double)size);
        reversed_[i] = ints::reverseBits(i, bits);
    }
}

// The algorithm is the one of "The use of multirate filter banks for coding of high quality digital
// audio" by T. Sporer, K. Brandenburg and B. Edler. The order of the calculations decides how the
// results are rounded.
void VorbisTransform::run(std::vector<float>& samples) const {
    const int n = size_, n2 = n / 2, n4 = n / 4, n8 = n / 8;
    float* const v = samples.data();
    for (int i = 0; i < n2; i++) v[i] *= 0.5f;
    for (int i = n2; i < n; i++) v[i] = -v[n - i - 1];

    for (int i = 0; i < n4; i++) {
        float* const low = v + i * 4;
        float* const high = v + n - i * 4 - 4;
        const float x = low[0] - high[3], y = low[2] - high[1];
        high[3] = x * a_[i * 2] - y * a_[i * 2 + 1];
        high[1] = x * a_[i * 2 + 1] + y * a_[i * 2];
    }
    for (int i = 0; i < n8; i++) {
        float* const low = v + i * 4;
        float* const high = v + n2 + i * 4;
        const float cosine = a_[n2 - i * 4 - 4], sine = a_[n2 - i * 4 - 3];
        const float x = high[3] - low[3], y = high[1] - low[1];
        high[3] = high[3] + low[3];
        high[1] = high[1] + low[1];
        low[3] = x * cosine - y * sine;
        low[1] = y * cosine + x * sine;
    }
    const int stages = ints::bitLength(n - 1) - 3;
    for (int stage = 0; stage < stages; stage++) {
        const int width = n >> (stage + 2), step = 8 << stage;
        for (int block = 0; block < 2 << stage; block++) {
            float* const first = v + n - width * 2 * block - 4;
            float* const second = first - width;
            for (int i = 0; i < n >> (stage + 4); i++) {
                float* const p = first - i * 4;
                float* const q = second - i * 4;
                const float x = p[3] - q[3], y = p[1] - q[1];
                p[3] = p[3] + q[3];
                p[1] = p[1] + q[1];
                q[3] = x * a_[i * step] - y * a_[i * step + 1];
                q[1] = y * a_[i * step] + x * a_[i * step + 1];
            }
        }
    }
    for (int i = 1; i < n8 - 1; i++) {
        if (i >= reversed_[i]) continue;
        for (int j = 1; j < 8; j += 2) std::swap(v[i * 8 + j], v[reversed_[i] * 8 + j]);
    }
    for (int i = 0; i < n2; i++) v[i] = v[i * 2 + 1];
    for (int i = 0; i < n8; i++) {
        v[n - i * 2 - 1] = v[i * 4];
        v[n - i * 2 - 2] = v[i * 4 + 1];
        v[n - n4 - i * 2 - 1] = v[i * 4 + 2];
        v[n - n4 - i * 2 - 2] = v[i * 4 + 3];
    }
    for (int i = 0; i < n8; i++) {
        float* const low = v + n2 + i * 2;
        float* const high = v + n - i * 2 - 2;
        const float cosine = c_[i * 2], sine = c_[i * 2 + 1];
        const float d = low[0], e = low[1], f = high[0], g = high[1];
        const float x = sine * (d - f) + cosine * (e + g);
        const float y = sine * (e + g) - cosine * (d - f);
        low[0] = (d + f + x) * 0.5f;
        high[0] = (d + f - x) * 0.5f;
        low[1] = (e + y - g) * 0.5f;
        high[1] = (g + y - e) * 0.5f;
    }
    for (int i = 0; i < n4; i++) {
        const float x = v[n2 + i * 2], y = v[n2 + i * 2 + 1];
        v[i] = x * b_[i * 2] + y * b_[i * 2 + 1];
        v[n2 - i - 1] = x * b_[i * 2 + 1] - y * b_[i * 2];
    }
    // The four quarters are parts of the result, two of them mirrored and three negative.
    for (int i = 0; i < n4; i++) v[n - n4 + i] = -v[i];
    for (int i = 0; i < n4; i++) v[i] = v[n4 + i];
    for (int i = 0; i < n4; i++) v[n4 + i] = -v[n4 - i - 1];
    for (int i = 0; i < n4; i++) v[n2 + i] = v[n - i - 1];
}

// ---- setup ---------------------------------------------------------------------------------

VorbisSetup::VorbisSetup(const Array<int8_t>& header) {
    VorbisBits bits(header);
    int sizes[2];
    for (int& size : sizes) size = bits.read(4);
    if (sizes[0] < 6 || sizes[1] < sizes[0]) throw Error("Bad size of a block");
    for (const int size : sizes) transforms.emplace_back(1 << size);
    codebooks = readParts<VorbisCodebook>(bits, bits.read(8) + 1);
    for (int i = bits.read(6) + 1; i > 0; i--) bits.read(16);  // (time domain transforms, never used)
    floors = readParts<VorbisFloor>(bits, bits.read(6) + 1);
    residues = readParts<VorbisResidue>(bits, bits.read(6) + 1);
    mappings = readParts<VorbisMapping>(bits, bits.read(6) + 1);
    modes.resize(bits.read(6) + 1);
    for (Mode& mode : modes) {
        mode.isLong = bits.readBit();
        bits.read(32);
        mode.mapping = bits.read(8);
        if (mode.mapping >= (int)mappings.size()) throw Error("Bad mapping of a mode");
    }
    for (const VorbisFloor& floor : floors) floor.check(codebooks);
    for (const VorbisResidue& residue : residues) residue.check(codebooks);
    for (const VorbisMapping& mapping : mappings) {
        for (size_t i = 0; i < mapping.floors.size(); i++) {
            if (mapping.floors[i] >= (int)floors.size() || mapping.residues[i] >= (int)residues.size()) throw Error("Bad mapping");
        }
    }
}

} // namespace rt4
