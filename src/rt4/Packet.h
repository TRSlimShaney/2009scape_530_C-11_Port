#ifndef RT4_PACKET_H
#define RT4_PACKET_H

#include "jvm/jvm.h"
#include "rt4/Buffer.h"

namespace rt4 {

class IsaacRandom;

class Packet : public Buffer {
public:
    static jvm::JArray<int> BIT_MASKS;
    jvm::Ref<IsaacRandom> isaac;
    int bitOffset{};

    explicit Packet(int size);
    virtual ~Packet();

    void accessBits();
    void gBytesIsaac(jvm::JArray<int8_t> dest, int len);
    int gBits(int numBits);
    void setKey(jvm::JArray<int> key);
    int availableBits(int byteLength);
    void p1isaac(int value);
    int g1isaac();
    void accessBytes();

    static void clinit();
};

} // namespace rt4

#endif
