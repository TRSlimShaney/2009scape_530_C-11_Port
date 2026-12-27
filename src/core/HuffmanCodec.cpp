#include "core/HuffmanCodec.h"

#include <algorithm>
#include <string>

#include "core/Array.h"
#include "core/Errors.h"
#include "core/Buffer.h"

namespace rt4 {

HuffmanCodec::HuffmanCodec(const Array<int8_t>& codeLengths) : tree_(1) {
    if (codeLengths == nullptr) throw NullError("no code lengths");
    if (codeLengths.length() > 256) throw Error("Too many letters");
    codes_.resize(codeLengths.length());
    std::array<uint32_t, 33> next = {};  // the next free code of each length
    for (int letter = 0; letter < codeLengths.length(); letter++) {
        const int length = codeLengths.at(letter);
        if (length < 0 || length > 32) throw Error("Bad code length");
        codes_[letter] = Code{0, length};
        if (length == 0) continue;
        const uint32_t code = next[length];
        codes_[letter].bits = code;

        const uint32_t lastBit = 1u << (32 - length);
        uint32_t following;
        if ((code & lastBit) == 0) {
            following = code | lastBit;
            // What starts with this code is taken: shorter codes that were equal to it move on.
            for (int i = length - 1; i >= 1 && next[i] == code; i--) {
                const uint32_t bit = 1u << (32 - i);
                if ((code & bit) != 0) {
                    next[i] = next[i - 1];
                    break;
                }
                next[i] = code | bit;
            }
        } else {
            following = next[length - 1];
        }
        next[length] = following;
        for (int i = length + 1; i <= 32; i++) {
            if (next[i] == code) next[i] = following;
        }
        addToTree(letter);
    }
}

void HuffmanCodec::addToTree(int letter) {
    const Code& code = codes_[letter];
    int node = 0;
    for (int i = 0; i < code.length; i++) {
        const int bit = code.bits >> (31 - i) & 1;
        if (i == code.length - 1) {
            tree_[node][bit] = ~letter;
        } else {
            if (tree_[node][bit] == 0) {
                tree_[node][bit] = (int)tree_.size();
                tree_.push_back(std::array<int, 2>());
            }
            node = tree_[node][bit];
            if (node < 0) throw Error("Bad code lengths");  // it starts with the code of another letter
        }
    }
}

void HuffmanCodec::write(Buffer& buffer, const Text& message) const {
    buffer.psmarts(message.length());
    uint64_t bits = 0;  // the lowest count bits are still to be written
    int count = 0;
    for (const char letter : message.bytes()) {
        const Code code = (uint8_t)letter < codes_.size() ? codes_[(uint8_t)letter] : Code{0, 0};
        if (code.length == 0) throw Error("No code for letter " + std::to_string((uint8_t)letter));
        bits = bits << code.length | code.bits >> (32 - code.length);
        for (count += code.length; count >= 8; count -= 8) buffer.p1((int)(bits >> (count - 8)));
    }
    if (count > 0) buffer.p1((int)(bits << (8 - count)));
}

Text HuffmanCodec::read(Buffer& buffer) const {
    try {
        const int length = std::min(buffer.gsmarts(), 32767);
        std::string message;
        int node = 0;
        while ((int)message.size() < length) {
            const int byte = buffer.g1();
            for (int bit = 7; bit >= 0 && (int)message.size() < length; bit--) {
                node = tree_[node][byte >> bit & 1];
                if (node == 0) throw IoError("no such letter");
                if (node < 0) {
                    message += (char)~node;
                    node = 0;
                }
            }
        }
        message.erase(std::remove(message.begin(), message.end(), '\0'), message.end());
        return Text(message);
    } catch (const Error&) {
        return "Cabbage";
    }
}

} // namespace rt4
