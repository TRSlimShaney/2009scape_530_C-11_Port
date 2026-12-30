#include "cache/Bunzip2.h"

#include <algorithm>
#include <cstring>

#include "core/Errors.h"

namespace rt4 {

namespace {

const int BLOCK_SIZE = 100000;
const int MAX_SYMBOLS = 258;
const int MAX_CODE_LENGTH = 20;
const int SYMBOLS_PER_SELECTOR = 50;

void require(bool sound) {
    if (!sound) throw Error("Invalid BZIP2 compressed data!");
}

} // namespace

int Bunzip2::BitReader::get(int count) {
    while (count_ < count) {
        require(at_ < end_);
        bits_ = bits_ << 8 | *at_++;
        count_ += 8;
    }
    count_ -= count;
    return (int)(bits_ >> count_ & ((1u << count) - 1));
}

void Bunzip2::BitReader::goTo(size_t position) {
    at_ = start_ + position / 8;
    count_ = 0;
    get((int)(position % 8));
}

// A canonical Huffman code, given the length of each symbol's code.
class Bunzip2::HuffmanTable {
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

Bunzip2::Bunzip2(const uint8_t* in, size_t length) : bits_(in, length) {}

bool Bunzip2::readBlock() {
    BitReader& bits = bits_;
    std::vector<uint32_t>& block = block_;
    std::vector<uint8_t>& selectors = selectors_;
    if (starts_.empty() || place_ > starts_.back().place) starts_.push_back(Start{bits.position(), place_});
    if (bits.get(8) == 0x17) return false;  // the end mark; a block starts with 0x31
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

    used_ = 0;
    entry_ = block[(size_t)origin];
    run_ = 0;
    previous_ = -1;
    return true;
}

size_t Bunzip2::read(uint8_t* out, size_t length) {
    uint8_t* const start = out;
    uint8_t* const end = out + length;
    size_t counted = 0;  // in place_
    while (out < end) {
        if (repeats_ > 0) {
            const size_t count = std::min(repeats_, (size_t)(end - out));
            std::memset(out, previous_, count);
            out += count;
            repeats_ -= count;
            continue;
        }
        if (used_ == block_.size()) {
            place_ += (size_t)(out - start) - counted;
            counted = (size_t)(out - start);
            if (!readBlock()) break;
        }
        // Undoes the runs: after four equal bytes comes how many more there are.
        const uint32_t* const block = block_.data();
        const size_t size = block_.size();
        uint32_t entry = entry_;
        int run = run_, previous = previous_;
        size_t i = used_;
        while (i < size && out < end) {
            entry = block[entry >> 8];
            i++;
            const uint8_t byte = (uint8_t)entry;
            if (run == 4) {
                run = 0;
                repeats_ = byte;
                if (repeats_ > 0) break;
            } else {
                run = run > 0 && byte == previous ? run + 1 : 1;
                previous = byte;
                *out++ = byte;
            }
        }
        entry_ = entry;
        run_ = run;
        previous_ = previous;
        used_ = i;
    }
    place_ += (size_t)(out - start) - counted;
    return (size_t)(out - start);
}

void Bunzip2::startAt(const Start& start) {
    bits_.goTo(start.bit);
    place_ = start.place;
    block_.clear();
    used_ = 0;
    repeats_ = 0;
}

void Bunzip2::goTo(size_t place) {
    // The last block known that starts at or before it, unless reading on from here is as near
    const auto after = std::find_if(starts_.begin(), starts_.end(), [place](const Start& start) { return start.place > place; });
    if (after != starts_.begin() && (place < place_ || (after - 1)->place > place_)) startAt(*(after - 1));
    uint8_t skipped[1024];
    while (place_ < place) {
        const size_t count = std::min(place - place_, sizeof(skipped));
        if (read(skipped, count) != count) throw Error("Invalid BZIP2 compressed data!");
    }
}

} // namespace rt4
