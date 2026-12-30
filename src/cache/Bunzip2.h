#ifndef RT4_BUNZIP2_H
#define RT4_BUNZIP2_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rt4 {

// Unpacks bzip2 data without its "BZh1", as much at a time as is wanted. Damaged data throws an Error.
class Bunzip2 {
public:
    Bunzip2(const uint8_t* in, size_t length);  // in has to stay

    size_t read(uint8_t* out, size_t length);  // how many there were: fewer only at the end
    // Goes to a place in what is unpacked. It is packed in blocks: back to one that was read before takes no more than
    // unpacking that one again.
    void goTo(size_t place);

private:
    class BitReader {
    public:
        BitReader(const uint8_t* start, size_t length) : start_(start), at_(start), end_(start + length), bits_(0), count_(0) {}

        int get(int count);  // at most 24
        size_t position() const { return (size_t)(at_ - start_) * 8 - (size_t)count_; }  // in bits
        void goTo(size_t position);

    private:
        const uint8_t* const start_;
        const uint8_t* at_;
        const uint8_t* const end_;
        uint32_t bits_;
        int count_;
    };
    class HuffmanTable;
    struct Start { size_t bit, place; };

    BitReader bits_;
    std::vector<Start> starts_;  // of the blocks so far
    size_t place_ = 0;           // of the next byte
    std::vector<uint32_t> block_;  // its bytes, and above each where the next one is
    std::vector<uint8_t> selectors_;
    size_t used_ = 0;  // of the block
    uint32_t entry_ = 0;
    int run_ = 0, previous_ = -1;  // equal bytes so far
    size_t repeats_ = 0;           // still to come of the previous one

    bool readBlock();  // false at the end
    void startAt(const Start& start);
};

} // namespace rt4

#endif
