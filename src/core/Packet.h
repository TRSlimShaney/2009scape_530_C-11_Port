// A buffer that can also be read bit by bit, with packet numbers disguised by a cipher.
#ifndef RT4_PACKET_H
#define RT4_PACKET_H

#include <cstdint>
#include <memory>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Buffer.h"
#include "net/IsaacRandom.h"

namespace rt4 {

class Packet : public Buffer {
public:
    explicit Packet(int size) : Buffer(size) {}

    void setKey(ArrayView<const int> key) { cipher_.reset(new IsaacRandom(key)); }
    int g1isaac();
    void p1isaac(int value);
    void gBytesIsaac(const Array<int8_t>& dest, int length);

    // Reading bits: between accessBits() and accessBytes(), which goes on with the next whole byte.
    void accessBits() { bitOffset_ = offset * 8; }
    int gBits(int count);
    int availableBits(int byteLength) const { return byteLength * 8 - bitOffset_; }
    void accessBytes() { offset = (bitOffset_ + 7) / 8; }

private:
    std::unique_ptr<IsaacRandom> cipher_;  // null before there is a key
    int nextKey() { return cipher_ == nullptr ? 0 : cipher_->getNextKey(); }
    int bitOffset_ = 0;
};

} // namespace rt4

#endif
