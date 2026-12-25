#include "rt4/Buffer.h"

#include "rt4/JagString.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::JArray<int8_t> > Buffer::allocatedMin;
jvm::JArray<jvm::JArray<int8_t> > Buffer::allocatedMid;
jvm::JArray<jvm::JArray<int8_t> > Buffer::allocatedMax;
jvm::JArray<int> Buffer::CRC32_TABLE;
jvm::JArray<int64_t> Buffer::CRC64_TABLE;
int Buffer::allocatedMinCount = 0;
int Buffer::allocatedMidCount = 0;
int Buffer::allocatedMaxCount = 0;
jvm::Monitor Buffer::classMonitor;

Buffer::Buffer(int size) {
    data = allocate(size);
    offset = 0;
}

Buffer::Buffer(jvm::JArray<int8_t> src) {
    offset = 0;
    data = src;
}

Buffer::~Buffer() {
}

jvm::JArray<int8_t> Buffer::allocate(int length) {
    JSYNCHRONIZED(classMonitor);
    JArray<int8_t> data;
    if (length == 100 && allocatedMinCount > 0) {
        data = allocatedMin[--allocatedMinCount];
        allocatedMin[allocatedMinCount] = nullptr;
        return data;
    } else if (length == 5000 && allocatedMidCount > 0) {
        data = allocatedMid[--allocatedMidCount];
        allocatedMid[allocatedMidCount] = nullptr;
        return data;
    } else if (length == 30000 && allocatedMaxCount > 0) {
        data = allocatedMax[--allocatedMaxCount];
        allocatedMax[allocatedMaxCount] = nullptr;
        return data;
    } else {
        return JArray<int8_t>(length);
    }
}

int Buffer::crc32(int offset, int size, jvm::JArray<int8_t> src) {
    int crc = -1;
    for (int i = offset; i < size; i++) {
        crc = jvm::iushr(crc, 8) ^ CRC32_TABLE[(crc ^ src[i]) & 0xFF];
    }
    return ~crc;
}

int Buffer::crc32(jvm::JArray<int8_t> src, int size) {
    return crc32(0, size, src);
}

int Buffer::addcrc(int off) {
    int checksum = crc32(off, offset, data);
    p4(checksum);
    return checksum;
}

void Buffer::tinydec(jvm::JArray<int> key, int len) {
    using jvm::ishl;
    using jvm::iushr;
    int start = offset;
    offset = 5;
    int blocks = (len - 5) / 8;
    for (int i = 0; i < blocks; i++) {
        int sum = (int)0xc6ef3720;
        int v0 = g4();
        int v1 = g4();
        int rounds = 32;
        while (rounds-- > 0) {
            v1 -= (key[iushr(sum, 11) & 0x3] + sum) ^ (v0 + (iushr(v0, 5) ^ ishl(v0, 4)));
            sum -= (int)0x9e3779b9;
            v0 -= ((iushr(v1, 5) ^ ishl(v1, 4)) + v1) ^ (key[sum & 0x3] + sum);
        }
        offset -= 8;
        p4(v0);
        p4(v1);
    }
    offset = start;
}

void Buffer::rsaenc(jvm::Ref<jext::java_math_BigInteger> exp, jvm::Ref<jext::java_math_BigInteger> mod) {
    int len = offset;
    offset = 0;
    jvm::JArray<int8_t> plaintextBytes = jvm::JArray<int8_t>(len);
    gdata(len, plaintextBytes);
    jvm::Ref<jext::java_math_BigInteger> plaintext = jvm::jnew<jext::java_math_BigInteger>(plaintextBytes);
    jvm::Ref<jext::java_math_BigInteger> ciphertext = plaintext->modPow(exp, mod);
    jvm::JArray<int8_t> ciphertextBytes = ciphertext->toByteArray();
    offset = 0;
    p1(ciphertextBytes.length());
    pdata(ciphertextBytes, ciphertextBytes.length());
}

int Buffer::g1() {
    return data[offset++] & 0xFF;
}

int Buffer::g1add() {
    return (data[offset++] - 128) & 0xFF;
}

int Buffer::g1neg() {
    return -data[offset++] & 0xFF;
}

int8_t Buffer::g1b() {
    return data[offset++];
}

int Buffer::g1sub() {
    return (128 - data[offset++]) & 0xFF;
}

int8_t Buffer::g1badd() {
    return jvm::i2b(data[offset++] - 128);
}

int8_t Buffer::g1bneg() {
    return jvm::i2b(-data[offset++]);
}

int8_t Buffer::g1bsub() {
    return jvm::i2b(128 - data[offset++]);
}

int Buffer::g2() {
    offset += 2;
    return ((data[offset - 2] & 0xFF) << 8) + (data[offset - 1] & 0xFF);
}

int Buffer::g2add() {
    offset += 2;
    return ((data[offset - 2] & 0xFF) << 8) + ((data[offset - 1] - 128) & 0xFF);
}

int Buffer::g2b() {
    offset += 2;
    int value = ((data[offset - 2] & 0xFF) << 8) + (data[offset - 1] & 0xFF);
    if (value > 32767) {
        value -= 0x10000;
    }
    return value;
}

int Buffer::g2badd() {
    offset += 2;
    int value = ((data[offset - 2] & 0xFF) << 8) + ((data[offset - 1] - 128) & 0xFF);
    if (value > 32767) {
        value -= 0x10000;
    }
    return value;
}

int Buffer::ig2() {
    offset += 2;
    return ((data[offset - 1] & 0xFF) << 8) + (data[offset - 2] & 0xFF);
}

int Buffer::ig2b() {
    offset += 2;
    int value = (data[offset - 2] & 0xFF) + ((data[offset - 1] & 0xFF) << 8);
    if (value > 32767) {
        value -= 0x10000;
    }
    return value;
}

int Buffer::ig2add() {
    offset += 2;
    return ((data[offset - 1] & 0xFF) << 8) + ((data[offset - 2] - 128) & 0xFF);
}

int Buffer::ig2badd() {
    offset += 2;
    int value = ((data[offset - 1] & 0xFF) << 8) + ((data[offset - 2] - 128) & 0xFF);
    if (value > 32767) {
        value -= 0x10000;
    }
    return value;
}

int Buffer::g3() {
    offset += 3;
    return ((data[offset - 3] & 0xFF) << 16) + ((jvm::ishl(data[offset - 2], 8) & 0xFF00) + (data[offset - 1] & 0xFF));
}

int Buffer::ig3() {
    offset += 3;
    return jvm::ishl(((data[offset - 1] & 0xFF) << 16) + (data[offset - 2] & 0xFF), 8) + (data[offset - 3] & 0xFF);
}

int Buffer::g4() {
    offset += 4;
    return jvm::ishl(data[offset - 4] & 0xFF, 24) + ((data[offset - 3] & 0xFF) << 16) + ((data[offset - 2] & 0xFF) << 8) + (data[offset - 1] & 0xFF);
}

int Buffer::ig4() {
    offset += 4;
    return jvm::ishl(data[offset - 1] & 0xFF, 24) + ((data[offset - 2] & 0xFF) << 16) + ((data[offset - 3] & 0xFF) << 8) + (data[offset - 4] & 0xFF);
}

int Buffer::mg4() {
    offset += 4;
    return jvm::ishl(data[offset - 3] & 0xFF, 24) + ((data[offset - 4] & 0xFF) << 16) + ((data[offset - 1] & 0xFF) << 8) + (data[offset - 2] & 0xFF);
}

int Buffer::img4() {
    offset += 4;
    return jvm::ishl(data[offset - 2] & 0xFF, 24) + ((data[offset - 1] & 0xFF) << 16) + ((data[offset - 4] & 0xFF) << 8) + (data[offset - 3] & 0xFF);
}

void Buffer::gFloat(float value) {
    // (sic) writes, despite the name
    int valueInt = jvm::floatToRawIntBits(value);
    data[offset++] = jvm::i2b(valueInt);
    data[offset++] = jvm::i2b(valueInt >> 8);
    data[offset++] = jvm::i2b(valueInt >> 16);
    data[offset++] = jvm::i2b(valueInt >> 24);
}

int64_t Buffer::g8() {
    int64_t low = (int64_t)g4() & 0xFFFFFFFFLL;
    int64_t high = (int64_t)g4() & 0xFFFFFFFFLL;
    return high + jvm::lshl(low, 32);
}

int Buffer::gsmart() {
    int value = data[offset] & 0xFF;
    return value < 128 ? g1() - 64 : g2() - 0xc000;
}

int Buffer::gsmarts() {
    int value = data[offset] & 0xFF;
    return value >= 128 ? g2() - 0x8000 : g1();
}

int Buffer::gVarSmart() {
    int value = gsmarts();
    int value2 = 0;
    while (value == 32767) {
        value = gsmarts();
        value2 += 32767;
    }
    return value2 + value;
}

int Buffer::gVarInt() {
    int8_t b = data[offset++];
    int value = 0;
    while (b < 0) {
        value = jvm::ishl((b & 0x7F) | value, 7);
        b = data[offset++];
    }
    return b | value;
}

int64_t Buffer::gVarLong(int len) {
    int bytes = len - 1;
    if (bytes < 0 || bytes > 7) {
        throw jvm::IllegalArgumentException();
    }
    int64_t value = 0LL;
    for (int shift = bytes * 8; shift >= 0; shift -= 8) {
        value |= jvm::lshl((int64_t)data[offset++] & 0xFFLL, shift);
    }
    return value;
}

void Buffer::gdata(int len, jvm::JArray<int8_t> dest) {
    for (int i = 0; i < len; i++) {
        dest[i] = data[offset++];
    }
}

void Buffer::igdata(int offset, jvm::JArray<int8_t> dest) {
    for (int i = offset - 1; i >= 0; i--) {
        dest[i] = data[this->offset++];
    }
}

jvm::Ref<JagString> Buffer::gjstr() {
    int start = offset;
    while (data[offset++] != 0) {
    }
    return JagString::decodeString(data, offset - start - 1, start);
}

jvm::Ref<JagString> Buffer::gjstr2() {
    int8_t version = data[offset++];
    if (version != 0) {
        throw jvm::IllegalStateException("Bad version number in gjstr2");
    }
    int off = offset;
    while (data[offset++] != 0) {
    }
    return JagString::decodeString(data, offset - off - 1, off);
}

jvm::Ref<JagString> Buffer::fastgjstr() {
    if (data[offset] == 0) {
        offset++;
        return nullptr;
    } else {
        return gjstr();
    }
}

int Buffer::gjstrlen(jvm::Ref<JagString> str) {
    return str->length() + 1;
}

void Buffer::p1(int value) {
    data[offset++] = jvm::i2b(value);
}

void Buffer::p1add(int value) {
    data[offset++] = jvm::i2b(value + 128);
}

void Buffer::p1sub(int value) {
    data[offset++] = jvm::i2b(128 - value);
}

void Buffer::psize1(int length) {
    data[offset - length - 1] = jvm::i2b(length);
}

void Buffer::p2(int value) {
    data[offset++] = jvm::i2b(value >> 8);
    data[offset++] = jvm::i2b(value);
}

void Buffer::p2add(int value) {
    data[offset++] = jvm::i2b(value >> 8);
    data[offset++] = jvm::i2b(value + 128);
}

void Buffer::ip2(int value) {
    data[offset++] = jvm::i2b(value);
    data[offset++] = jvm::i2b(value >> 8);
}

void Buffer::ip2add(int value) {
    data[offset++] = jvm::i2b(value + 128);
    data[offset++] = jvm::i2b(value >> 8);
}

void Buffer::p3(int value) {
    data[offset++] = jvm::i2b(value >> 16);
    data[offset++] = jvm::i2b(value >> 8);
    data[offset++] = jvm::i2b(value);
}

void Buffer::p4(int value) {
    data[offset++] = jvm::i2b(value >> 24);
    data[offset++] = jvm::i2b(value >> 16);
    data[offset++] = jvm::i2b(value >> 8);
    data[offset++] = jvm::i2b(value);
}

void Buffer::ip4(int value) {
    // Not in Java: all four bytes at once when they fit. The HD renderer writes its vertices with this.
    if (offset >= 0 && offset <= data.length() - 4) {
        int8_t* p = data.data() + offset;
        p[0] = jvm::i2b(value);
        p[1] = jvm::i2b(value >> 8);
        p[2] = jvm::i2b(value >> 16);
        p[3] = jvm::i2b(value >> 24);
        offset += 4;
        return;
    }
    data[offset++] = jvm::i2b(value);
    data[offset++] = jvm::i2b(value >> 8);
    data[offset++] = jvm::i2b(value >> 16);
    data[offset++] = jvm::i2b(value >> 24);
}

void Buffer::mp4(int value) {
    data[offset++] = jvm::i2b(value >> 16);
    data[offset++] = jvm::i2b(value >> 24);
    data[offset++] = jvm::i2b(value);
    data[offset++] = jvm::i2b(value >> 8);
}

void Buffer::imp4(int value) {
    data[offset++] = jvm::i2b(value >> 8);
    data[offset++] = jvm::i2b(value);
    data[offset++] = jvm::i2b(value >> 24);
    data[offset++] = jvm::i2b(value >> 16);
}

void Buffer::psize4(int len) {
    data[offset - len - 4] = jvm::i2b(len >> 24);
    data[offset - len - 3] = jvm::i2b(len >> 16);
    data[offset - len - 2] = jvm::i2b(len >> 8);
    data[offset - len - 1] = jvm::i2b(len);
}

void Buffer::pFloat(float value) {
    int floatInt = jvm::floatToRawIntBits(value);
    data[offset++] = jvm::i2b(floatInt >> 24);
    data[offset++] = jvm::i2b(floatInt >> 16);
    data[offset++] = jvm::i2b(floatInt >> 8);
    data[offset++] = jvm::i2b(floatInt);
}

void Buffer::p8(int64_t value) {
    data[offset++] = jvm::i2b(jvm::l2i(value >> 56));
    data[offset++] = jvm::i2b(jvm::l2i(value >> 48));
    data[offset++] = jvm::i2b(jvm::l2i(value >> 40));
    data[offset++] = jvm::i2b(jvm::l2i(value >> 32));
    data[offset++] = jvm::i2b(jvm::l2i(value >> 24));
    data[offset++] = jvm::i2b(jvm::l2i(value >> 16));
    data[offset++] = jvm::i2b(jvm::l2i(value >> 8));
    data[offset++] = jvm::i2b(jvm::l2i(value));
}

void Buffer::pVarInt(int value) {
    if ((value & (int)0xffffff80) != 0) {
        if ((value & (int)0xffffc000) != 0) {
            if ((value & (int)0xFFE00000) != 0) {
                if ((value & (int)0xF0000000) != 0) {
                    p1(jvm::iushr(value, 28) | 0x80);
                }
                p1(jvm::iushr(value, 21) | 0x80);
            }
            p1(jvm::iushr(value, 14) | 0x80);
        }
        p1(jvm::iushr(value, 7) | 0x80);
    }
    p1(value & 0x7F);
}

void Buffer::pVarLong(int size, int64_t value) {
    int bytes = size - 1;
    if (bytes < 0 || bytes > 7) {
        throw jvm::IllegalArgumentException();
    }
    for (int shift = bytes * 8; shift >= 0; shift -= 8) {
        data[offset++] = jvm::i2b(jvm::l2i(jvm::lshr(value, shift)));
    }
}

void Buffer::pjstr(jvm::Ref<JagString> value) {
    offset += value->encodeString(data, offset, value->length());
    data[offset++] = 0;
}

void Buffer::pdata(jvm::JArray<int8_t> src, int len) {
    for (int i = 0; i < len; i++) {
        data[offset++] = src[i];
    }
}

void Buffer::psmarts(int value) {
    if (value >= 0 && value < 128) {
        p1(value);
    } else if (value >= 0 && value < 0x8000) {
        p2(value + 0x8000);
    } else {
        throw jvm::IllegalArgumentException("psmarts out of range: " + jvm::toString(value));
    }
}

// static initializers, in Java's textual order
void Buffer::clinit() {
    allocatedMin = JArray<JArray<int8_t> >(1000);
    allocatedMid = JArray<JArray<int8_t> >(250);
    allocatedMax = JArray<JArray<int8_t> >(50);
    CRC32_TABLE = JArray<int>(256);
    CRC64_TABLE = JArray<int64_t>(256);
    for (int i = 0; i < 256; i++) {
        int temp = i;
        for (int j = 0; j < 8; j++) {
            if ((temp & 0x1) == 1) {
                temp = jvm::iushr(temp, 1) ^ (int)0xEDB88320;
            } else {
                temp = jvm::iushr(temp, 1);
            }
        }
        CRC32_TABLE[i] = temp;
    }
    for (int i = 0; i < 256; i++) {
        int64_t temp = i;
        for (int j = 0; j < 8; j++) {
            if ((temp & 0x1LL) == 1LL) {
                temp = jvm::lushr(temp, 1) ^ (int64_t)0xC96C5795D7870F42ULL;
            } else {
                temp = jvm::lushr(temp, 1);
            }
        }
        CRC64_TABLE[i] = temp;
    }
}

} // namespace rt4
