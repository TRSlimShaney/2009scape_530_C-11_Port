#include "rt4/Packet.h"

#include "rt4/Buffer.h"
#include "rt4/IsaacRandom.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> Packet::BIT_MASKS;

Packet::Packet(int size) : Buffer(size) {
}

Packet::~Packet() {
}

void Packet::accessBits() {
    bitOffset = offset * 8;
}

void Packet::gBytesIsaac(jvm::JArray<int8_t> dest, int len) {
    for (int i = 0; i < len; i++) {
        dest[i] = (int8_t)([&]() -> int { int8_t seq1 = data[offset++]; return seq1 - isaac->getNextKey(); }());
    }
}

int Packet::gBits(int numBits) {
    int byteIndex = bitOffset >> 3;
    int bitsRemaining = 8 - (bitOffset & 0x7);
    int value = 0;
    bitOffset += numBits;
    while (bitsRemaining < numBits) {
        value += jvm::ishl((BIT_MASKS[bitsRemaining] & data[byteIndex++]), (numBits - bitsRemaining));
        numBits -= bitsRemaining;
        bitsRemaining = 8;
    }
    if (bitsRemaining == numBits) {
        value += data[byteIndex] & Packet::BIT_MASKS[bitsRemaining];
    } else {
        value += (jvm::ishr(data[byteIndex], (bitsRemaining - numBits))) & Packet::BIT_MASKS[numBits];
    }
    return value;
}

void Packet::setKey(jvm::JArray<int> key) {
    isaac = jvm::jnew<IsaacRandom>(key);
}

int Packet::availableBits(int byteLength) {
    return byteLength * 8 - bitOffset;
}

void Packet::p1isaac(int value) {
    [&]() -> int8_t { jvm::JArray<int8_t> seq1 = data; int seq2 = offset++; return seq1[seq2] = (int8_t)(value + isaac->getNextKey()); }();
}

int Packet::g1isaac() {
    return ([&]() -> int { int8_t seq1 = data[offset++]; return seq1 - isaac->getNextKey(); }()) & 0xFF;
}

void Packet::accessBytes() {
    offset = (bitOffset + 7) / 8;
}

// static initializers, in Java's textual order
void Packet::clinit() {
    BIT_MASKS = jvm::JArray<int>{0, 1, 3, 7, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095, 8191, 16383, 32767, 65535, 131071, 262143, 524287,
        1048575, 2097151, 4194303, 8388607, 16777215, 33554431, 67108863, 134217727, 268435455, 536870911, 1073741823,
        2147483647, -1};
}

} // namespace rt4
