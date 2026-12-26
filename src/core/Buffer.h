// Bytes with a position: files of the cache and packets are read from one and written to one.
//
// The names are the original client's. g gets and p puts; the number is the size in bytes; then
//   i  in front: the lowest byte first (little endian)      m  in front: bytes in the order 2 1 4 3
//   b  at the end: signed                                  add, neg, sub: disguised as x + 128, -x, 128 - x
// A smart takes one byte or two, depending on the value. jstr is text that ends with a zero byte.
#ifndef RT4_BUFFER_H
#define RT4_BUFFER_H

#include <cstdint>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Node.h"
#include "core/Text.h"

namespace rt4 {

class RsaKey;

class Buffer : public Node {
public:
    explicit Buffer(int size) : data(size) {}
    explicit Buffer(const Array<int8_t>& bytes) : data(bytes) {}

    Array<int8_t> data;
    int offset = 0;

    int at(int index) const { return data[index] & 0xFF; }  // a byte anywhere, without moving
    int g1();
    int g1add();
    int g1neg();
    int g1sub();
    int8_t g1b();
    int8_t g1badd();
    int8_t g1bneg();
    int8_t g1bsub();
    int g2();
    int g2OrNone();  // -1 for 65535
    UniqueArray<int> g2s(int count);
    int g2add();
    int g2b();
    int g2badd();
    int ig2();
    int ig2add();
    int ig2b();
    int ig2badd();
    int g3();
    int ig3();
    int g4();
    int ig4();
    int mg4();
    int img4();
    int64_t g8();
    int gsmart();                 // -64 to 16383
    int gsmarts();                // 0 to 32767
    int gVarSmart();              // any size: smarts of 32767 mean there is more
    int gVarInt();                // seven bits a byte
    int64_t gVarLong(int bytes);  // 1 to 8 bytes
    void gdata(int length, const Array<int8_t>& dest);
    void igdata(int length, const Array<int8_t>& dest);  // last byte first
    Text gjstr();
    Text gjstr2();     // with a version byte in front, which must be zero
    Text fastgjstr();  // a missing Text when it is empty

    void p1(int value);
    void p1add(int value);
    void p1sub(int value);
    void p2(int value);
    void p2add(int value);
    void ip2(int value);
    void ip2add(int value);
    void p3(int value);
    void p4(int value);
    void ip4(int value);
    void mp4(int value);
    void imp4(int value);
    void p8(int64_t value);
    void pFloat(float value);
    void ipFloat(float value);
    void psmarts(int value);
    void pVarInt(int value);
    void pVarLong(int bytes, int64_t value);
    void pdata(const Array<int8_t>& src, int length);
    void pjstr(const Text& value);
    void psize1(int length);  // the size of the last length bytes, into the byte kept free in front of them
    void psize4(int length);

    int addcrc(int from);                             // puts the checksum of everything after from, and returns it
    void tinydec(ArrayView<const int> key, int length);  // undoes the XTEA encryption of map files
    void rsaenc(const RsaKey& key);  // all that was written so far

    static int crc32(const Array<int8_t>& bytes, int size) { return crc32(0, size, bytes); }
    static int crc32(int from, int to, const Array<int8_t>& bytes);
    static int gjstrlen(const Text& text) { return text.length() + 1; }

};

} // namespace rt4

#endif
