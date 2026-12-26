#ifndef RT4_HUFFMANCODEC_H
#define RT4_HUFFMANCODEC_H

#include <array>
#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/Owned.h"
#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

class Buffer;

// Chat messages are sent compressed: often used letters have short codes. The cache has the length
// of each letter's code, which is all it takes to work the codes out.
class HuffmanCodec {
public:
    static Owned<HuffmanCodec> chat;

    explicit HuffmanCodec(const Array<int8_t>& codeLengths);

    void write(Buffer& buffer, const Text& message) const;
    Text read(Buffer& buffer) const;  // "Cabbage" when it can't be read

private:
    struct Code {
        uint32_t bits;  // from the highest bit down
        int length;     // 0 for a letter that can't be sent
    };
    void addToTree(int letter);

    std::vector<Code> codes_;
    std::vector<std::array<int, 2>> tree_;  // where a 0 and a 1 lead: a node, ~letter, or 0 for nowhere
};

} // namespace rt4

#endif
