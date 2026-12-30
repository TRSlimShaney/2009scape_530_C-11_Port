#ifndef RT4_BYTEREADER_H
#define RT4_BYTEREADER_H

#include <cstdint>

#include "core/Array.h"
#include "core/Errors.h"

namespace rt4 {

// Not in the original: the bytes of a file from its start to its end, which needn't all be in memory at once.
class ByteReader {
public:
    explicit ByteReader(const Array<int8_t>& file) : file_(file), at_(file.data()), end_(file.data() + file.length()) {}
    virtual ~ByteReader() = default;
    ByteReader(const ByteReader&) = delete;
    ByteReader& operator=(const ByteReader&) = delete;

    bool isAtEnd() {
        if (at_ == end_) refill();
        return at_ == end_;
    }
    int g1() {
        if (isAtEnd()) throwIndexOutOfBounds(0);
        return *at_++ & 0xFF;
    }
    int g3() {
        const int high = g1(), middle = g1();
        return high << 16 | middle << 8 | g1();
    }

protected:
    ByteReader() : at_(nullptr), end_(nullptr) {}
    virtual void refill() {}  // gives the bytes that come next, or none at the end
    void give(const int8_t* bytes, int count) { at_ = bytes; end_ = bytes + count; }

private:
    const Array<int8_t> file_;
    const int8_t* at_;
    const int8_t* end_;
};

} // namespace rt4

#endif
