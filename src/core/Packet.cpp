#include "core/Packet.h"

#include <cstdint>

#include "core/Array.h"

namespace rt4 {

int Packet::g1isaac() { return (g1() - cipher_->getNextKey()) & 0xFF; }

void Packet::p1isaac(int value) { p1(value + cipher_->getNextKey()); }

void Packet::gBytesIsaac(const Array<int8_t>& dest, int length) {
    for (int i = 0; i < length; i++) dest.at(i) = (int8_t)g1isaac();
}

int Packet::gBits(int count) {
    uint32_t value = 0;
    while (count > 0) {
        const int left = 8 - (bitOffset_ & 7);  // in this byte
        const int taken = count < left ? count : left;
        const uint32_t byte = (uint8_t)data.at(bitOffset_ >> 3);
        value = value << taken | ((byte >> (left - taken)) & ((1u << taken) - 1));
        bitOffset_ += taken;
        count -= taken;
    }
    return (int)value;
}

} // namespace rt4
