#include "core/Buffer.h"

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Errors.h"
#include "core/Arithmetic.h"
#include "core/RsaKey.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace rt4 {

namespace {

struct Crc32Table {
    Crc32Table() {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int bit = 0; bit < 8; bit++) c = (c & 1) != 0 ? (c >> 1) ^ 0xEDB88320u : c >> 1;
            entries[i] = c;
        }
    }
    uint32_t entries[256];
};

} // namespace

int Buffer::crc32(int from, int to, const Array<int8_t>& bytes) {
    static const Crc32Table table;
    uint32_t crc = 0xFFFFFFFFu;
    for (int i = from; i < to; i++) crc = (crc >> 8) ^ table.entries[(crc ^ (uint8_t)bytes.at(i)) & 0xFF];
    return (int)~crc;
}

int Buffer::addcrc(int from) {
    const int checksum = crc32(from, offset, data);
    p4(checksum);
    return checksum;
}

void Buffer::tinydec(ArrayView<const int> key, int length) {
    const int start = offset;
    offset = 5;
    const int blocks = (length - 5) / 8;
    for (int block = 0; block < blocks; block++) {
        uint32_t a = (uint32_t)g4(), b = (uint32_t)g4();
        for (uint32_t sum = 0xC6EF3720u; sum != 0;) {
            b -= ((uint32_t)key[(sum >> 11) & 3] + sum) ^ (a + ((a >> 5) ^ (a << 4)));
            sum -= 0x9E3779B9u;
            a -= (((b >> 5) ^ (b << 4)) + b) ^ ((uint32_t)key[sum & 3] + sum);
        }
        offset -= 8;
        p4((int)a);
        p4((int)b);
    }
    offset = start;
}

void Buffer::rsaenc(const RsaKey& key) {
    const std::vector<uint8_t> encrypted = key.encrypt(std::vector<uint8_t>(data.begin(), data.begin() + offset));
    offset = 0;
    p1((int)encrypted.size());
    for (const uint8_t byte : encrypted) p1(byte);
}

int Buffer::g1() { return data.at(offset++) & 0xFF; }
int Buffer::g1add() { return (data.at(offset++) - 128) & 0xFF; }
int Buffer::g1neg() { return -data.at(offset++) & 0xFF; }
int Buffer::g1sub() { return (128 - data.at(offset++)) & 0xFF; }
int8_t Buffer::g1b() { return data.at(offset++); }
int8_t Buffer::g1badd() { return (int8_t)g1add(); }
int8_t Buffer::g1bneg() { return (int8_t)g1neg(); }
int8_t Buffer::g1bsub() { return (int8_t)g1sub(); }

int Buffer::g2() {
    offset += 2;
    return at(offset - 2) << 8 | at(offset - 1);
}

int Buffer::g2add() {
    offset += 2;
    return at(offset - 2) << 8 | ((data.at(offset - 1) - 128) & 0xFF);
}

int Buffer::ig2() {
    offset += 2;
    return at(offset - 1) << 8 | at(offset - 2);
}

int Buffer::ig2add() {
    offset += 2;
    return at(offset - 1) << 8 | ((data.at(offset - 2) - 128) & 0xFF);
}

int Buffer::g2OrNone() {
    const int value = g2();
    return value == 65535 ? -1 : value;
}

UniqueArray<int> Buffer::g2s(int count) {
    UniqueArray<int> values(count);
    for (int& value : values) value = g2();
    return values;
}

int Buffer::g2b() { return (int16_t)g2(); }
int Buffer::g2badd() { return (int16_t)g2add(); }
int Buffer::ig2b() { return (int16_t)ig2(); }
int Buffer::ig2badd() { return (int16_t)ig2add(); }

int Buffer::g3() {
    offset += 3;
    return at(offset - 3) << 16 | at(offset - 2) << 8 | at(offset - 1);
}

int Buffer::ig3() {
    offset += 3;
    // (sic) the highest byte lands eight bits too far up in the original client as well
    return (int)((uint32_t)at(offset - 1) << 24 | at(offset - 2) << 8 | at(offset - 3));
}

int Buffer::g4() {
    offset += 4;
    return (int)((uint32_t)at(offset - 4) << 24 | at(offset - 3) << 16 | at(offset - 2) << 8 | at(offset - 1));
}

int Buffer::ig4() {
    offset += 4;
    return (int)((uint32_t)at(offset - 1) << 24 | at(offset - 2) << 16 | at(offset - 3) << 8 | at(offset - 4));
}

int Buffer::mg4() {
    offset += 4;
    return (int)((uint32_t)at(offset - 3) << 24 | at(offset - 4) << 16 | at(offset - 1) << 8 | at(offset - 2));
}

int Buffer::img4() {
    offset += 4;
    return (int)((uint32_t)at(offset - 2) << 24 | at(offset - 1) << 16 | at(offset - 4) << 8 | at(offset - 3));
}

int64_t Buffer::g8() {
    const uint64_t high = (uint32_t)g4();
    return (int64_t)(high << 32 | (uint32_t)g4());
}

int Buffer::gsmart() { return at(offset) < 128 ? g1() - 64 : g2() - 0xC000; }
int Buffer::gsmarts() { return at(offset) < 128 ? g1() : g2() - 0x8000; }

int Buffer::gVarSmart() {
    int total = 0;
    int part;
    while ((part = gsmarts()) == 32767) total += part;
    return total + part;
}

int Buffer::gVarInt() {
    uint32_t value = 0;
    int next;
    while ((next = g1()) >= 128) value = (value | (next & 0x7F)) << 7;
    return (int)(value | next);
}

int64_t Buffer::gVarLong(int bytes) {
    if (bytes < 1 || bytes > 8) throw ArgumentError();
    uint64_t value = 0;
    for (int i = 0; i < bytes; i++) value = value << 8 | (uint64_t)g1();
    return (int64_t)value;
}

void Buffer::gdata(int length, const Array<int8_t>& dest) {
    for (int i = 0; i < length; i++) dest.at(i) = data.at(offset++);
}

void Buffer::igdata(int length, const Array<int8_t>& dest) {
    for (int i = length - 1; i >= 0; i--) dest.at(i) = data.at(offset++);
}

Text Buffer::gjstr() {
    const int start = offset;
    while (data.at(offset++) != 0) {
    }
    return Text::fromBytes(data, start, offset - start - 1);
}

Text Buffer::gjstr2() {
    if (g1() != 0) throw StateError("Bad version number in gjstr2");
    return gjstr();
}

Text Buffer::fastgjstr() {
    if (data.at(offset) != 0) return gjstr();
    offset++;
    return nullptr;
}

void Buffer::p1(int value) { data.at(offset++) = (int8_t)value; }
void Buffer::p1add(int value) { p1(Wrapping(value) + 128); }
void Buffer::p1sub(int value) { p1(128 - Wrapping(value)); }

void Buffer::p2(int value) {
    p1(value >> 8);
    p1(value);
}

void Buffer::p2add(int value) {
    p1(value >> 8);
    p1add(value);
}

void Buffer::ip2(int value) {
    p1(value);
    p1(value >> 8);
}

void Buffer::ip2add(int value) {
    p1add(value);
    p1(value >> 8);
}

void Buffer::p3(int value) {
    p1(value >> 16);
    p2(value);
}

void Buffer::p4(int value) {
    p2(value >> 16);
    p2(value);
}

void Buffer::ip4(int value) {
    // All four bytes at once when they fit: the HD renderer writes its vertices with this.
    if (offset < 0 || offset > data.length() - 4) {
        ip2(value);
        ip2(value >> 16);
        return;
    }
    int8_t* p = data.data() + offset;
    p[0] = (int8_t)value;
    p[1] = (int8_t)(value >> 8);
    p[2] = (int8_t)(value >> 16);
    p[3] = (int8_t)(value >> 24);
    offset += 4;
}

void Buffer::mp4(int value) {
    ip2(value >> 16);
    ip2(value);
}

void Buffer::imp4(int value) {
    p2(value);
    p2(value >> 16);
}

void Buffer::p8(int64_t value) {
    p4((int)(value >> 32));
    p4((int)value);
}

void Buffer::pFloat(float value) { p4(bitsOf(value)); }
void Buffer::ipFloat(float value) { ip4(bitsOf(value)); }

void Buffer::psmarts(int value) {
    if (value >= 0 && value < 128) p1(value);
    else if (value >= 0 && value < 0x8000) p2(value + 0x8000);
    else throw ArgumentError("psmarts out of range: " + std::to_string(value));
}

void Buffer::pVarInt(int value) {
    for (int shift = 28; shift > 0; shift -= 7) {
        if ((uint32_t)value >> shift != 0) p1((int)((uint32_t)value >> shift) | 0x80);
    }
    p1(value & 0x7F);
}

void Buffer::pVarLong(int bytes, int64_t value) {
    if (bytes < 1 || bytes > 8) throw ArgumentError();
    for (int i = bytes - 1; i >= 0; i--) p1((int)(value >> (i * 8)));
}

void Buffer::pdata(const Array<int8_t>& src, int length) {
    for (int i = 0; i < length; i++) data.at(offset++) = src.at(i);
}

void Buffer::pjstr(const Text& value) {
    for (char c : value.bytes()) p1(c);
    p1(0);
}

void Buffer::psize1(int length) { data.at(offset - length - 1) = (int8_t)length; }

void Buffer::psize4(int length) {
    const int end = offset;
    offset = end - length - 4;
    p4(length);
    offset = end;
}

} // namespace rt4
