#include "cache/Js5Compression.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include <zlib.h>

#include "core/Array.h"
#include "core/Errors.h"
#include "core/Buffer.h"

namespace rt4 {

// Data that is damaged, or opened with the wrong key, gives any size up to 2 GB. No group comes near this.
static const int LARGEST = 64 << 20;

Array<int8_t> Js5Compression::uncompress(const Array<int8_t>& in) {
    enum Type { NONE, BZIP2, GZIP };
    Buffer buffer(in);
    const int type = buffer.g1();
    const int length = buffer.g4();
    if (length < 0) throw Error("Bad length");
    if (type == NONE) {
        if (length > in.length() - buffer.offset) throwIndexOutOfBounds(in.length());
        Array<int8_t> out(length);
        buffer.gdata(length, out);
        return out;
    }
    const int outLength = buffer.g4();
    if (outLength < 0 || outLength > LARGEST) throw Error("Bad length");
    Array<int8_t> out(outLength);
    const uint8_t* packed = reinterpret_cast<const uint8_t*>(in.data()) + buffer.offset;
    const size_t packedLength = (size_t)(in.length() - buffer.offset);
    (type == BZIP2 ? bunzip2 : gunzip)(packed, packedLength, reinterpret_cast<uint8_t*>(out.data()), (size_t)outLength);
    return out;
}

void Js5Compression::gunzip(const uint8_t* in, size_t inLength, uint8_t* out, size_t outLength) {
    const size_t header = 10, trailer = 8;
    if (inLength < header + trailer || in[0] != 0x1F || in[1] != 0x8B) throw Error("Invalid GZIP header!");
    if (outLength == 0) return;  // there are such groups, and zlib takes no empty output
    z_stream stream = z_stream();
    if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) throw Error("Can't start zlib");
    stream.next_in = const_cast<Bytef*>(in + header);
    stream.avail_in = (uInt)(inLength - header - trailer);
    stream.next_out = out;
    stream.avail_out = (uInt)outLength;
    const int result = inflate(&stream, Z_FINISH);
    inflateEnd(&stream);
    if (result != Z_STREAM_END && result != Z_OK && result != Z_BUF_ERROR) {
        throw Error("Invalid GZIP compressed data!");
    }
}

namespace {

const int BLOCK_SIZE = 100000;
const int MAX_SYMBOLS = 258;
const int MAX_CODE_LENGTH = 20;
const int SYMBOLS_PER_SELECTOR = 50;

void require(bool sound) {
    if (!sound) throw Error("Invalid BZIP2 compressed data!");
}

class BitReader {
public:
    BitReader(const uint8_t* at, size_t length) : at_(at), end_(at + length), bits_(0), count_(0) {}

    int get(int count) {  // at most 24
        while (count_ < count) {
            require(at_ < end_);
            bits_ = bits_ << 8 | *at_++;
            count_ += 8;
        }
        count_ -= count;
        return (int)(bits_ >> count_ & ((1u << count) - 1));
    }

private:
    const uint8_t* at_;
    const uint8_t* const end_;
    uint32_t bits_;
    int count_;
};

// A canonical Huffman code, given the length of each symbol's code.
class HuffmanTable {
public:
    void build(const uint8_t* lengths, int symbols) {
        shortest_ = *std::min_element(lengths, lengths + symbols);
        longest_ = *std::max_element(lengths, lengths + symbols);
        int position = 0, code = 0;
        for (int length = shortest_; length <= longest_; length++) {
            offset_[length] = position - code;
            for (int symbol = 0; symbol < symbols; symbol++) {
                if (lengths[symbol] == length) {
                    symbols_[position++] = (uint16_t)symbol;
                    code++;
                }
            }
            last_[length] = code - 1;
            code <<= 1;
        }
        count_ = position;
    }

    int read(BitReader& bits) const {
        int length = shortest_;
        int code = bits.get(length);
        while (code > last_[length]) {
            require(++length <= longest_);
            code = code << 1 | bits.get(1);
        }
        const int position = code + offset_[length];
        require(position >= 0 && position < count_);
        return symbols_[position];
    }

private:
    int shortest_, longest_, count_;
    int last_[MAX_CODE_LENGTH + 1];    // the highest code of each length
    int offset_[MAX_CODE_LENGTH + 1];  // from a code of that length to its place among the symbols
    uint16_t symbols_[MAX_SYMBOLS];
};

} // namespace

void Js5Compression::bunzip2(const uint8_t* in, size_t inLength, uint8_t* out, size_t outLength) {
    BitReader bits(in, inLength);
    uint8_t* const end = out + outLength;
    std::vector<uint32_t> block;
    std::vector<uint8_t> selectors;
    while (out < end) {
        if (bits.get(8) == 0x17) return;  // the end mark; a block starts with 0x31
        for (int i = 0; i < 9; i++) bits.get(8);  // the rest of the mark, and a checksum
        bits.get(1);
        const int origin = bits.get(24);

        // which bytes there are, in order: the start of the move-to-front list
        uint8_t recent[256];
        int used = 0;
        const int ranges = bits.get(16);
        for (int i = 0; i < 16; i++) {
            if ((ranges & 0x8000 >> i) == 0) continue;
            const int range = bits.get(16);
            for (int j = 0; j < 16; j++) {
                if ((range & 0x8000 >> j) != 0) recent[used++] = (uint8_t)(i * 16 + j);
            }
        }
        require(used > 0);

        // the Huffman tables, and which one each run of 50 symbols uses
        const int tableCount = bits.get(3);
        selectors.resize((size_t)bits.get(15));
        require(tableCount >= 1 && tableCount <= 6 && !selectors.empty());
        uint8_t order[6] = {0, 1, 2, 3, 4, 5};
        for (uint8_t& selector : selectors) {
            int place = 0;
            while (bits.get(1) != 0) require(++place < tableCount);
            std::rotate(order, order + place, order + place + 1);
            selector = order[0];
        }
        HuffmanTable tables[6];
        const int symbols = used + 2;
        for (int t = 0; t < tableCount; t++) {
            uint8_t lengths[MAX_SYMBOLS];
            int length = bits.get(5);
            for (int i = 0; i < symbols; i++) {
                while (bits.get(1) != 0) length += bits.get(1) != 0 ? -1 : 1;
                require(length >= 1 && length <= MAX_CODE_LENGTH);
                lengths[i] = (uint8_t)length;
            }
            tables[t].build(lengths, symbols);
        }

        // the symbols: digits (0 and 1) of how often the most recent byte repeats, or a place in the list
        block.clear();
        block.reserve(BLOCK_SIZE);
        int counts[256] = {0};
        const int endSymbol = used + 1;
        size_t group = 0;
        int left = 0;
        const HuffmanTable* table = nullptr;
        int repeat = 0, digit = 1;
        while (true) {
            if (left == 0) {
                require(group < selectors.size());
                table = &tables[selectors[group++]];
                left = SYMBOLS_PER_SELECTOR;
            }
            left--;
            const int symbol = table->read(bits);
            if (symbol <= 1) {
                require(digit <= BLOCK_SIZE);
                repeat += digit << symbol;
                digit <<= 1;
                continue;
            }
            if (repeat > 0) {
                require(block.size() + (size_t)repeat <= (size_t)BLOCK_SIZE);
                block.insert(block.end(), (size_t)repeat, recent[0]);
                counts[recent[0]] += repeat;
                repeat = 0;
                digit = 1;
            }
            if (symbol == endSymbol) break;
            const int place = symbol - 1;
            const uint8_t byte = recent[place];
            std::memmove(recent + 1, recent, (size_t)place);
            recent[0] = byte;
            require(block.size() < (size_t)BLOCK_SIZE);
            block.push_back(byte);
            counts[byte]++;
        }
        require(origin < (int)block.size());

        // undoes the Burrows-Wheeler sort: above its low byte, each entry gets where the next one is
        for (int i = 0, sum = 0; i < 256; i++) {
            const int count = counts[i];
            counts[i] = sum;
            sum += count;
        }
        for (size_t i = 0; i < block.size(); i++) {
            block[(size_t)counts[block[i] & 0xFF]++] |= (uint32_t)i << 8;
        }

        // and the runs: after four equal bytes comes how many more there are
        uint32_t entry = block[(size_t)origin];
        int run = 0, previous = -1;
        for (size_t i = 0; i < block.size() && out < end; i++) {
            entry = block[entry >> 8];
            const uint8_t byte = (uint8_t)entry;
            if (run == 4) {
                const size_t more = std::min((size_t)byte, (size_t)(end - out));
                std::memset(out, previous, more);
                out += more;
                run = 0;
            } else {
                run = run > 0 && byte == previous ? run + 1 : 1;
                previous = byte;
                *out++ = byte;
            }
        }
    }
}

} // namespace rt4
