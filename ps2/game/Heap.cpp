#include "Heap.h"

#include <cstdio>
#include <cstring>

// A block starts with a word: its size, and whether it and the one before it are taken. What the caller gets is behind that, at a
// multiple of 16. A hole has the next and the previous one of its list there, and its size again in its last word, so that the
// block behind it can find its start.
//
// A page is a taken block, at a multiple of PAGE: two in a row leave nothing between them.
struct Heap::Page {
    Place next, previous;  // that have room, of the same kind
    Place free;            // the first that was given back; it has the next one's place in it
    uint16_t taken;
    uint8_t kind;  // in STEPs
    uint8_t unused;
    uint16_t fresh;  // how many have been taken at least once: those behind them aren't in the list
    uint16_t most;
    uint32_t unusedToo;  // blocks start at a multiple of 8
};

namespace {
enum : uint32_t { WORD = 4 };

int highestBit(uint32_t number) { return 31 - __builtin_clz(number); }
}

// Sixteen lists for each power of two
void Heap::listOf(uint32_t size, int& row, int& column) {
    const int bit = highestBit(size);
    row = bit - 4;  // a block has 16 bytes at least
    column = (int)(size >> (bit - 4)) - 16;
}

void Heap::start(void* from, size_t size) {
    base_ = reinterpret_cast<uint8_t*>((reinterpret_cast<uintptr_t>(from) + PAGE - 1) / PAGE * PAGE - PAGE);  // so that a place is as aligned as an address
    const uint32_t skipped = (uint32_t)(static_cast<uint8_t*>(from) - base_);
    first_ = (skipped + WORD + UNIT - 1) / UNIT * UNIT - WORD;
    if (first_ < UNIT) first_ += UNIT;  // 0 is for none
    end_ = (Place)((skipped + size) / UNIT * UNIT - UNIT - WORD);
    word(end_) = TAKEN;  // nothing is behind it
    addHole(first_, end_ - first_);
    word(first_) |= TAKEN_BEFORE;
}

void Heap::addHole(Place block, uint32_t size) {
    int row, column;
    listOf(size, row, column);
    const Place next = holes_[row][column];
    word(block) = size | (word(block) & TAKEN_BEFORE);
    word(block + WORD) = next;
    word(block + 2 * WORD) = 0;
    word(block + size - WORD) = size;
    word(block + size) &= ~TAKEN_BEFORE;
    if (next != 0) word(next + 2 * WORD) = block;
    holes_[row][column] = block;
    rows_ |= 1u << row;
    columns_[row] |= 1u << column;
}

void Heap::removeHole(Place block) {
    const Place next = word(block + WORD), previous = word(block + 2 * WORD);
    if (next != 0) word(next + 2 * WORD) = previous;
    if (previous != 0) {
        word(previous + WORD) = next;
        return;
    }
    int row, column;
    listOf(sizeOf(block), row, column);
    holes_[row][column] = next;
    if (next != 0) return;
    columns_[row] &= ~(1u << column);
    if (columns_[row] == 0) rows_ &= ~(1u << row);
}

// The smallest of the first few in the first list that has one of that size. "before" is what has to stay a hole for the alignment.
Heap::Place Heap::findHole(uint32_t size, uint32_t alignment, uint32_t& before) const {
    int row, column;
    listOf(size, row, column);
    for (; row < (int)ROWS; row++, column = 0) {
        for (uint32_t left = columns_[row] >> column << column; left != 0; left &= left - 1) {
            Place best = 0;
            uint32_t bestSize = ~0u;
            int tries = MOST_TRIES;
            for (Place hole = holes_[row][__builtin_ctz(left)]; hole != 0 && (tries-- > 0 || best == 0); hole = word(hole + WORD)) {
                const uint32_t has = sizeOf(hole), skipped = (0u - (hole + WORD)) & (alignment - 1);
                if (has < skipped + size || has >= bestSize) continue;
                best = hole;
                bestSize = has;
                before = skipped;
                if (has == size) break;
            }
            if (best != 0) return best;
        }
    }
    return 0;
}

Heap::Place Heap::takeBlock(uint32_t size, uint32_t alignment) {
    uint32_t before = 0;
    Place block = findHole(size, alignment, before);
    if (block == 0) return 0;
    const uint32_t has = sizeOf(block);
    removeHole(block);
    // Large ones go to the other end of a hole: those that stay for long are small, and would be left all over between them.
    if (size >= LARGE) before = (block + has - size + WORD) / alignment * alignment - WORD - block;
    if (before != 0) {  // the alignment is a multiple of 16, so that is enough for a hole
        addHole(block, before);
        block += before;
        word(block) = 0;
    } else {
        word(block) &= TAKEN_BEFORE;
    }
    word(block) |= (has - before) | TAKEN;
    word(block + has - before) |= TAKEN_BEFORE;
    used_ += has - before;
    cut(block, size);
    if (used_ > mostUsed_) mostUsed_ = used_;
    return block;
}

// Gives back what a taken block has more than that.
void Heap::cut(Place block, uint32_t size) {
    const uint32_t more = sizeOf(block) - size;
    if (more == 0) return;
    word(block) -= more;
    const Place rest = block + size;
    word(rest) = more | TAKEN | TAKEN_BEFORE;
    giveBlock(rest);
}

void Heap::giveBlock(Place block) {
    if ((word(block) & TAKEN) == 0) __builtin_trap();  // it was given back before
    uint32_t size = sizeOf(block);
    used_ -= size;
    const Place behind = block + size;
    if ((word(behind) & TAKEN) == 0) {
        removeHole(behind);
        size += sizeOf(behind);
    }
    if ((word(block) & TAKEN_BEFORE) == 0) {
        const uint32_t before = word(block - WORD);
        block -= before;
        removeHole(block);
        size += before;
    }
    addHole(block, size);
}

void* Heap::takeSmall(uint32_t kind) {
    Place at = withRoom_[kind];
    if (at == 0) {
        const Place block = takeBlock(PAGE, PAGE);
        if (block == 0) return nullptr;
        at = block + WORD;
        Page& made = page(at);
        made.next = made.previous = made.free = 0;
        made.taken = made.fresh = 0;
        made.kind = (uint8_t)kind;
        made.most = (uint16_t)((PAGE - WORD - sizeof(Page)) / (kind * STEP));
        pages_[at / PAGE / 8] |= (uint8_t)(1 << at / PAGE % 8);
        withRoom_[kind] = at;
    }
    Page& from = page(at);
    Place block = from.free;
    if (block != 0) from.free = word(block);
    else block = at + (uint32_t)sizeof(Page) + from.fresh++ * kind * STEP;
    if (++from.taken == from.most) {  // it is the first of its list
        withRoom_[kind] = from.next;
        if (from.next != 0) page(from.next).previous = 0;
    }
    return base_ + block;
}

void Heap::giveSmall(Place block) {
    const Place at = block / PAGE * PAGE;
    Page& from = page(at);
    const Place next = withRoom_[from.kind];
    if (from.taken-- == from.most) {
        from.next = next;
        from.previous = 0;
        if (next != 0) page(next).previous = at;
        withRoom_[from.kind] = at;
    }
    word(block) = from.free;
    from.free = block;
    if (from.taken != 0) return;
    if (from.next != 0) page(from.next).previous = from.previous;
    if (from.previous != 0) page(from.previous).next = from.next;
    else withRoom_[from.kind] = from.next;
    pages_[at / PAGE / 8] &= (uint8_t)~(1 << at / PAGE % 8);
    giveBlock(at - WORD);
}

void* Heap::take(size_t size) {
    if (size <= MOST_SMALL) {
        const uint32_t step = size <= FINE ? +STEP : +COARSE;  // fewer kinds of the larger ones, as each has a page that isn't full
        void* const small = takeSmall(size == 0 ? 1 : (uint32_t)(size + step - 1) / step * (step / STEP));
        if (small != nullptr) return small;
    }
    return takeAligned(UNIT, size);
}

void* Heap::takeAligned(size_t alignment, size_t size) {
    if (size >= end_) return nullptr;
    const Place block = takeBlock((uint32_t)(size + WORD + UNIT - 1) / UNIT * UNIT, (uint32_t)(alignment < UNIT ? +UNIT : alignment));
    return block == 0 ? nullptr : base_ + block + WORD;
}

void Heap::give(void* block) {
    if (block == nullptr) return;
    const Place at = (Place)(static_cast<uint8_t*>(block) - base_);
    if (isInPage(at)) giveSmall(at);
    else giveBlock(at - WORD);
}

size_t Heap::sizeIn(const Heap& heap, const void* block) {
    if (block == nullptr) return 0;
    const Place at = (Place)(static_cast<const uint8_t*>(block) - heap.base_);
    return heap.isInPage(at) ? heap.page(at / PAGE * PAGE).kind * (size_t)STEP : heap.sizeOf(at - WORD) - WORD;
}

void* Heap::resize(void* block, size_t size) {
    if (block == nullptr) return takeAligned(UNIT, size);
    const size_t had = sizeIn(*this, block);
    const Place at = (Place)(static_cast<uint8_t*>(block) - base_);
    if (!isInPage(at) && size < end_) {
        const uint32_t wanted = (uint32_t)(size + WORD + UNIT - 1) / UNIT * UNIT;
        const Place start = at - WORD, behind = start + sizeOf(start);
        if (wanted > sizeOf(start) && (word(behind) & TAKEN) == 0 && sizeOf(start) + sizeOf(behind) >= wanted) {
            const uint32_t more = sizeOf(behind);
            removeHole(behind);
            word(start) += more;
            word(start + sizeOf(start)) |= TAKEN_BEFORE;
            used_ += more;
            cut(start, wanted);
            if (used_ > mostUsed_) mostUsed_ = used_;
            return block;
        }
        if (wanted <= sizeOf(start)) {
            cut(start, wanted);
            return block;
        }
    }
    void* const other = takeAligned(UNIT, size);
    if (other == nullptr) return nullptr;
    std::memcpy(other, block, size < had ? size : had);
    give(block);
    return other;
}

#ifdef PROFILE
void Heap::print() const {
    const uint32_t LARGE = 24 << 10;
    Place from = first_;
    uint32_t taken = 0, pages = 0, blocks = 0, holes = 0;
    for (Place block = first_; block < end_; block += sizeOf(block)) {
        const uint32_t size = sizeOf(block);
        if ((word(block) & TAKEN) == 0) {
            if (size < LARGE) { holes += size; continue; }
            std::printf("HEAP %x: %u KB taken (%u blocks, %u pages, %u KB small holes), hole of %u KB\n", (unsigned)from, (unsigned)(taken >> 10), (unsigned)blocks, (unsigned)pages, (unsigned)(holes >> 10), (unsigned)(size >> 10));
            from = block + size;
            taken = pages = blocks = holes = 0;
            continue;
        }
        taken += size;
        const bool isPage = isInPage(block + WORD);
        if (isPage) pages++;
        else blocks++;
        if (blocks + pages > 6) continue;
        if (isPage) std::printf("HEAP   page of %u, %u taken\n", page(block + WORD).kind * STEP, page(block + WORD).taken);
        else std::printf("HEAP   block %u: %x %x %x %x\n", (unsigned)size, (unsigned)word(block + 4), (unsigned)word(block + 8), (unsigned)word(block + 12), (unsigned)word(block + 16));
    }
    std::printf("HEAP %x: %u KB taken to the end\n", (unsigned)from, (unsigned)(taken >> 10));
}
#endif

size_t Heap::largestHole() const {
    size_t most = 0;
    if (rows_ == 0) return 0;
    const int row = highestBit(rows_);
    for (Place hole = holes_[row][highestBit(columns_[row])]; hole != 0; hole = word(hole + WORD)) most = sizeOf(hole) > most ? sizeOf(hole) : most;
    return most;
}

const char* Heap::check() const {
    size_t used = 0;
    bool wasTaken = true;
    uint32_t holes = 0, listed = 0;
    for (Place block = first_; block != end_; block += sizeOf(block)) {
        if (block > end_ || sizeOf(block) < UNIT) return "a size";
        const bool isTaken = (word(block) & TAKEN) != 0;
        if (((word(block) & TAKEN_BEFORE) != 0) != wasTaken) return "the mark for the one before";
        if (!isTaken && !wasTaken) return "two holes side by side";
        if (!isTaken && word(block + sizeOf(block) - WORD) != sizeOf(block)) return "the size at the end of a hole";
        if (isTaken) used += sizeOf(block);
        else holes++;
        wasTaken = isTaken;
    }
    for (int row = 0; row < (int)ROWS; row++)
        for (int column = 0; column < (int)COLUMNS; column++) {
            if (((columns_[row] >> column & 1) != 0) != (holes_[row][column] != 0)) return "the marks for the lists";
            for (Place hole = holes_[row][column]; hole != 0; hole = word(hole + WORD)) listed++;
        }
    return holes != listed ? "a list of holes" : used != used_ ? "the sum" : nullptr;
}
