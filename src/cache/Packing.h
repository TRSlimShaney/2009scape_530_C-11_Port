// Not in the original: makes the files of a console smaller (MediaFiles, PlaceFiles). rt4-media packs what it makes. The
// game only unpacks, and keeps what it makes itself as it is, because packing takes a megabyte of memory and longer.
#ifndef RT4_PACKING_H
#define RT4_PACKING_H

#include <cstdint>
#include <vector>

#include "core/Array.h"

namespace rt4 {

class Packing {
public:
    static int level;  // how hard to pack, 1 to 19; 0 for not at all

    static bool isPacked(const void* bytes, int length);  // by what they begin with
    static std::vector<int8_t> pack(const void* bytes, int length);  // empty if it isn't to be, or would hardly be smaller
    static Array<int8_t> unpack(const void* bytes, int length, int most);  // null if they are damaged or would be longer than most
    // The same for bytes in several pieces
    struct Piece { const void* at; int length; };
    static Array<int8_t> unpack(const std::vector<Piece>& pieces, int most);
};

} // namespace rt4

#endif
