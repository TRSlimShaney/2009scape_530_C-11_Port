// rt4/Packet.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Packet.h"

#include "rt4/Buffer.h"
#include "rt4/IsaacRandom.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Packet ----------------------------------------------------------------

jvm::JArray<jint> Packet::BIT_MASKS;

// client!i.<init> (I)V
Packet::Packet(jint size) : Buffer(size) {
}

Packet::~Packet() {
}

// client!i.q (B)V
void Packet::accessBits() {
    this->bitOffset = this->offset * 8;
}

// client!i.a (BI[BI)V
void Packet::gBytesIsaac(jvm::JArray<jbyte> dest, jint len) {
    for (jint i = 0; i < len; i++) {
        dest[i] = (jbyte)([&]() -> jint { jbyte seq1 = this->data[this->offset++]; return seq1 - this->isaac->getNextKey(); }());
    }
}

// client!i.f (BI)I
jint Packet::gBits(jint numBits) {
    jint byteIndex = this->bitOffset >> 3;
    jint bitsRemaining = 8 - (this->bitOffset & 0x7);
    jint value = 0;
    this->bitOffset += numBits;
    while (bitsRemaining < numBits) {
        value += jvm::ishl((Packet::BIT_MASKS[bitsRemaining] & this->data[byteIndex++]), (numBits - bitsRemaining));
        numBits -= bitsRemaining;
        bitsRemaining = 8;
    }
    if (bitsRemaining == numBits) {
        value += this->data[byteIndex] & Packet::BIT_MASKS[bitsRemaining];
    } else {
        value += (jvm::ishr(this->data[byteIndex], (bitsRemaining - numBits))) & Packet::BIT_MASKS[numBits];
    }
    return value;
}

// client!i.a ([IZ)V
void Packet::setKey(jvm::JArray<jint> key) {
    this->isaac = jvm::jnew<IsaacRandom>(key);
}

// client!i.q (II)I
jint Packet::availableBits(jint byteLength) {
    return byteLength * 8 - this->bitOffset;
}

// client!i.r (II)V
void Packet::p1isaac(jint value) {
    [&]() -> jbyte { jvm::JArray<jbyte> seq1 = this->data; jint seq2 = this->offset++; return seq1[seq2] = (jbyte)(value + this->isaac->getNextKey()); }();
}

// client!i.s (I)I
jint Packet::g1isaac() {
    return ([&]() -> jint { jbyte seq1 = this->data[this->offset++]; return seq1 - this->isaac->getNextKey(); }()) & 0xFF;
}

// client!i.h (Z)V
void Packet::accessBytes() {
    this->offset = (this->bitOffset + 7) / 8;
}

// static initializers, in Java's textual order
void Packet::clinit() {
    BIT_MASKS = jvm::JArray<jint>{0, 1, 3, 7, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095, 8191, 16383, 32767, 65535, 131071, 262143, 524287,
        1048575, 2097151, 4194303, 8388607, 16777215, 33554431, 67108863, 134217727, 268435455, 536870911, 1073741823,
        2147483647, -1};
}


} // namespace rt4
