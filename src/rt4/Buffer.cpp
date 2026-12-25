// rt4/Buffer.java -> C++11. Hand-ported.
#include "rt4/Buffer.h"

#include "rt4/JagString.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Buffer ----------------------------------------------------------------

jvm::JArray<jvm::JArray<jbyte> > Buffer::allocatedMin;
jvm::JArray<jvm::JArray<jbyte> > Buffer::allocatedMid;
jvm::JArray<jvm::JArray<jbyte> > Buffer::allocatedMax;
jvm::JArray<jint> Buffer::CRC32_TABLE;
jvm::JArray<jlong> Buffer::CRC64_TABLE;
jint Buffer::allocatedMinCount = 0;
jint Buffer::allocatedMidCount = 0;
jint Buffer::allocatedMaxCount = 0;
jvm::Monitor Buffer::classMonitor;

// client!wa.<init> (I)V
Buffer::Buffer(jint size) {
    this->data = allocate(size);
    this->offset = 0;
}

// client!wa.<init> ([B)V
Buffer::Buffer(jvm::JArray<jbyte> src) {
    this->offset = 0;
    this->data = src;
}

Buffer::~Buffer() {
}

// client!sh.a (II)[B
jvm::JArray<jbyte> Buffer::allocate(jint length) {
    JSYNCHRONIZED(classMonitor);
    JArray<jbyte> data;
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
        return JArray<jbyte>(length);
    }
}

// client!nf.a (II[BB)I
jint Buffer::crc32(jint offset, jint size, jvm::JArray<jbyte> src) {
    jint crc = -1;
    for (jint i = offset; i < size; i++) {
        crc = jvm::iushr(crc, 8) ^ CRC32_TABLE[(crc ^ src[i]) & 0xFF];
    }
    return ~crc;
}

// client!fk.a ([BIZ)I
jint Buffer::crc32(jvm::JArray<jbyte> src, jint size) {
    return crc32(0, size, src);
}

// client!wa.c (BI)I
jint Buffer::addcrc(jint off) {
    jint checksum = crc32(off, this->offset, this->data);
    this->p4(checksum);
    return checksum;
}

// client!wa.a ([IIII)V
void Buffer::tinydec(jvm::JArray<jint> key, jint len) {
    using jvm::ishl;
    using jvm::iushr;
    jint start = this->offset;
    this->offset = 5;
    jint blocks = (len - 5) / 8;
    for (jint i = 0; i < blocks; i++) {
        jint sum = (jint)0xc6ef3720;
        jint v0 = this->g4();
        jint v1 = this->g4();
        jint rounds = 32;
        while (rounds-- > 0) {
            v1 -= (key[iushr(sum, 11) & 0x3] + sum) ^ (v0 + (iushr(v0, 5) ^ ishl(v0, 4)));
            sum -= (jint)0x9e3779b9;
            v0 -= ((iushr(v1, 5) ^ ishl(v1, 4)) + v1) ^ (key[sum & 0x3] + sum);
        }
        this->offset -= 8;
        this->p4(v0);
        this->p4(v1);
    }
    this->offset = start;
}

// client!wa.a (Ljava/math/BigInteger;Ljava/math/BigInteger;I)V
void Buffer::rsaenc(jvm::Ref<jext::java_math_BigInteger> exp, jvm::Ref<jext::java_math_BigInteger> mod) {
    jint len = this->offset;
    this->offset = 0;
    jvm::JArray<jbyte> plaintextBytes = jvm::JArray<jbyte>(len);
    this->gdata(len, plaintextBytes);
    jvm::Ref<jext::java_math_BigInteger> plaintext = jvm::jnew<jext::java_math_BigInteger>(plaintextBytes);
    jvm::Ref<jext::java_math_BigInteger> ciphertext = plaintext->modPow(exp, mod);
    jvm::JArray<jbyte> ciphertextBytes = ciphertext->toByteArray();
    this->offset = 0;
    this->p1(ciphertextBytes.length());
    this->pdata(ciphertextBytes, ciphertextBytes.length());
}

// client!wa.p (B)I
jint Buffer::g1() {
    return this->data[this->offset++] & 0xFF;
}

// client!wa.g (B)I
jint Buffer::g1add() {
    return (this->data[this->offset++] - 128) & 0xFF;
}

// client!wa.g (Z)I
jint Buffer::g1neg() {
    return -this->data[this->offset++] & 0xFF;
}

// client!wa.d (Z)B
jbyte Buffer::g1b() {
    return this->data[this->offset++];
}

// client!wa.c (Z)I
jint Buffer::g1sub() {
    return (128 - this->data[this->offset++]) & 0xFF;
}

// client!wa.n (I)B
jbyte Buffer::g1badd() {
    return jvm::i2b(this->data[this->offset++] - 128);
}

// client!wa.i (B)B
jbyte Buffer::g1bneg() {
    return jvm::i2b(-this->data[this->offset++]);
}

// client!wa.b (Z)B
jbyte Buffer::g1bsub() {
    return jvm::i2b(128 - this->data[this->offset++]);
}

// client!wa.c (I)I
jint Buffer::g2() {
    this->offset += 2;
    return ((this->data[this->offset - 2] & 0xFF) << 8) + (this->data[this->offset - 1] & 0xFF);
}

// client!wa.g (I)I
jint Buffer::g2add() {
    this->offset += 2;
    return ((this->data[this->offset - 2] & 0xFF) << 8) + ((this->data[this->offset - 1] - 128) & 0xFF);
}

// client!wa.l (B)I
jint Buffer::g2b() {
    this->offset += 2;
    jint value = ((this->data[this->offset - 2] & 0xFF) << 8) + (this->data[this->offset - 1] & 0xFF);
    if (value > 32767) {
        value -= 0x10000;
    }
    return value;
}

// client!wa.d (I)I
jint Buffer::g2badd() {
    this->offset += 2;
    jint value = ((this->data[this->offset - 2] & 0xFF) << 8) + ((this->data[this->offset - 1] - 128) & 0xFF);
    if (value > 32767) {
        value -= 0x10000;
    }
    return value;
}

// client!wa.i (I)I
jint Buffer::ig2() {
    this->offset += 2;
    return ((this->data[this->offset - 1] & 0xFF) << 8) + (this->data[this->offset - 2] & 0xFF);
}

// client!wa.m (B)I
jint Buffer::ig2b() {
    this->offset += 2;
    jint value = (this->data[this->offset - 2] & 0xFF) + ((this->data[this->offset - 1] & 0xFF) << 8);
    if (value > 32767) {
        value -= 0x10000;
    }
    return value;
}

// client!wa.k (B)I
jint Buffer::ig2add() {
    this->offset += 2;
    return ((this->data[this->offset - 1] & 0xFF) << 8) + ((this->data[this->offset - 2] - 128) & 0xFF);
}

// client!wa.m (I)I
jint Buffer::ig2badd() {
    this->offset += 2;
    jint value = ((this->data[this->offset - 1] & 0xFF) << 8) + ((this->data[this->offset - 2] - 128) & 0xFF);
    if (value > 32767) {
        value -= 0x10000;
    }
    return value;
}

// client!wa.n (B)I
jint Buffer::g3() {
    this->offset += 3;
    return ((this->data[this->offset - 3] & 0xFF) << 16) + ((jvm::ishl(this->data[this->offset - 2], 8) & 0xFF00) + (this->data[this->offset - 1] & 0xFF));
}

// client!wa.h (B)I
jint Buffer::ig3() {
    this->offset += 3;
    return jvm::ishl(((this->data[this->offset - 1] & 0xFF) << 16) + (this->data[this->offset - 2] & 0xFF), 8) + (this->data[this->offset - 3] & 0xFF);
}

// client!wa.e (I)I
jint Buffer::g4() {
    this->offset += 4;
    return jvm::ishl(this->data[this->offset - 4] & 0xFF, 24) + ((this->data[this->offset - 3] & 0xFF) << 16) + ((this->data[this->offset - 2] & 0xFF) << 8) + (this->data[this->offset - 1] & 0xFF);
}

// client!wa.l (I)I
jint Buffer::ig4() {
    this->offset += 4;
    return jvm::ishl(this->data[this->offset - 1] & 0xFF, 24) + ((this->data[this->offset - 2] & 0xFF) << 16) + ((this->data[this->offset - 3] & 0xFF) << 8) + (this->data[this->offset - 4] & 0xFF);
}

// client!wa.o (B)I
jint Buffer::mg4() {
    this->offset += 4;
    return jvm::ishl(this->data[this->offset - 3] & 0xFF, 24) + ((this->data[this->offset - 4] & 0xFF) << 16) + ((this->data[this->offset - 1] & 0xFF) << 8) + (this->data[this->offset - 2] & 0xFF);
}

// client!wa.k (I)I
jint Buffer::img4() {
    this->offset += 4;
    return jvm::ishl(this->data[this->offset - 2] & 0xFF, 24) + ((this->data[this->offset - 1] & 0xFF) << 16) + ((this->data[this->offset - 4] & 0xFF) << 8) + (this->data[this->offset - 3] & 0xFF);
}

// client!wa.a (FB)V
void Buffer::gFloat(jfloat value) {
    // (sic) writes, despite the name
    jint valueInt = jvm::floatToRawIntBits(value);
    this->data[this->offset++] = jvm::i2b(valueInt);
    this->data[this->offset++] = jvm::i2b(valueInt >> 8);
    this->data[this->offset++] = jvm::i2b(valueInt >> 16);
    this->data[this->offset++] = jvm::i2b(valueInt >> 24);
}

// client!wa.f (I)J
jlong Buffer::g8() {
    jlong low = (jlong)this->g4() & 0xFFFFFFFFLL;
    jlong high = (jlong)this->g4() & 0xFFFFFFFFLL;
    return high + jvm::lshl(low, 32);
}

// client!wa.p (I)I
jint Buffer::gsmart() {
    jint value = this->data[this->offset] & 0xFF;
    return value < 128 ? this->g1() - 64 : this->g2() - 0xc000;
}

// client!wa.f (Z)I
jint Buffer::gsmarts() {
    jint value = this->data[this->offset] & 0xFF;
    return value >= 128 ? this->g2() - 0x8000 : this->g1();
}

// client!wa.j (B)I
jint Buffer::gVarSmart() {
    jint value = this->gsmarts();
    jint value2 = 0;
    while (value == 32767) {
        value = this->gsmarts();
        value2 += 32767;
    }
    return value2 + value;
}

// client!wa.d (B)I
jint Buffer::gVarInt() {
    jbyte b = this->data[this->offset++];
    jint value = 0;
    while (b < 0) {
        value = jvm::ishl((b & 0x7F) | value, 7);
        b = this->data[this->offset++];
    }
    return b | value;
}

// client!wa.i (II)J
jlong Buffer::gVarLong(jint len) {
    jint bytes = len - 1;
    if (bytes < 0 || bytes > 7) {
        throw jvm::IllegalArgumentException();
    }
    jlong value = 0LL;
    for (jint shift = bytes * 8; shift >= 0; shift -= 8) {
        value |= jvm::lshl((jlong)this->data[this->offset++] & 0xFFLL, shift);
    }
    return value;
}

// client!wa.a (II[BB)V
void Buffer::gdata(jint len, jvm::JArray<jbyte> dest) {
    for (jint i = 0; i < len; i++) {
        dest[i] = this->data[this->offset++];
    }
}

// client!wa.a (II[BI)V
void Buffer::igdata(jint offset, jvm::JArray<jbyte> dest) {
    for (jint i = offset - 1; i >= 0; i--) {
        dest[i] = this->data[this->offset++];
    }
}

// client!wa.e (Z)Lclient!na;
jvm::Ref<JagString> Buffer::gjstr() {
    jint start = this->offset;
    while (this->data[this->offset++] != 0) {
    }
    return JagString::decodeString(this->data, this->offset - start - 1, start);
}

// client!wa.h (I)Lclient!na;
jvm::Ref<JagString> Buffer::gjstr2() {
    jbyte version = this->data[this->offset++];
    if (version != 0) {
        throw jvm::IllegalStateException("Bad version number in gjstr2");
    }
    jint off = this->offset;
    while (this->data[this->offset++] != 0) {
    }
    return JagString::decodeString(this->data, this->offset - off - 1, off);
}

// client!wa.f (B)Lclient!na;
jvm::Ref<JagString> Buffer::fastgjstr() {
    if (this->data[this->offset] == 0) {
        this->offset++;
        return nullptr;
    } else {
        return this->gjstr();
    }
}

// client!si.a (BLclient!na;)I
jint Buffer::gjstrlen(jvm::Ref<JagString> str) {
    return str->length() + 1;
}

// client!wa.a (BI)V
void Buffer::p1(jint value) {
    this->data[this->offset++] = jvm::i2b(value);
}

// client!wa.m (II)V
void Buffer::p1add(jint value) {
    this->data[this->offset++] = jvm::i2b(value + 128);
}

// client!wa.d (II)V
void Buffer::p1sub(jint value) {
    this->data[this->offset++] = jvm::i2b(128 - value);
}

// client!wa.b (BI)V
void Buffer::psize1(jint length) {
    this->data[this->offset - length - 1] = jvm::i2b(length);
}

// client!wa.o (II)V
void Buffer::p2(jint value) {
    this->data[this->offset++] = jvm::i2b(value >> 8);
    this->data[this->offset++] = jvm::i2b(value);
}

// client!wa.l (II)V
void Buffer::p2add(jint value) {
    this->data[this->offset++] = jvm::i2b(value >> 8);
    this->data[this->offset++] = jvm::i2b(value + 128);
}

// client!wa.n (II)V
void Buffer::ip2(jint value) {
    this->data[this->offset++] = jvm::i2b(value);
    this->data[this->offset++] = jvm::i2b(value >> 8);
}

// client!wa.a (IB)V
void Buffer::ip2add(jint value) {
    this->data[this->offset++] = jvm::i2b(value + 128);
    this->data[this->offset++] = jvm::i2b(value >> 8);
}

// client!wa.k (II)V
void Buffer::p3(jint value) {
    this->data[this->offset++] = jvm::i2b(value >> 16);
    this->data[this->offset++] = jvm::i2b(value >> 8);
    this->data[this->offset++] = jvm::i2b(value);
}

// client!wa.b (II)V
void Buffer::p4(jint value) {
    this->data[this->offset++] = jvm::i2b(value >> 24);
    this->data[this->offset++] = jvm::i2b(value >> 16);
    this->data[this->offset++] = jvm::i2b(value >> 8);
    this->data[this->offset++] = jvm::i2b(value);
}

// client!wa.e (II)V
void Buffer::ip4(jint value) {
    // Not in Java: all four bytes at once when they fit. The HD renderer writes its vertices with this.
    if (this->offset >= 0 && this->offset <= this->data.length() - 4) {
        jbyte* p = this->data.data() + this->offset;
        p[0] = jvm::i2b(value);
        p[1] = jvm::i2b(value >> 8);
        p[2] = jvm::i2b(value >> 16);
        p[3] = jvm::i2b(value >> 24);
        this->offset += 4;
        return;
    }
    this->data[this->offset++] = jvm::i2b(value);
    this->data[this->offset++] = jvm::i2b(value >> 8);
    this->data[this->offset++] = jvm::i2b(value >> 16);
    this->data[this->offset++] = jvm::i2b(value >> 24);
}

// client!wa.f (II)V
void Buffer::mp4(jint value) {
    this->data[this->offset++] = jvm::i2b(value >> 16);
    this->data[this->offset++] = jvm::i2b(value >> 24);
    this->data[this->offset++] = jvm::i2b(value);
    this->data[this->offset++] = jvm::i2b(value >> 8);
}

// client!wa.j (II)V
void Buffer::imp4(jint value) {
    this->data[this->offset++] = jvm::i2b(value >> 8);
    this->data[this->offset++] = jvm::i2b(value);
    this->data[this->offset++] = jvm::i2b(value >> 24);
    this->data[this->offset++] = jvm::i2b(value >> 16);
}

// client!wa.c (II)V
void Buffer::psize4(jint len) {
    this->data[this->offset - len - 4] = jvm::i2b(len >> 24);
    this->data[this->offset - len - 3] = jvm::i2b(len >> 16);
    this->data[this->offset - len - 2] = jvm::i2b(len >> 8);
    this->data[this->offset - len - 1] = jvm::i2b(len);
}

// client!wa.a (IF)V
void Buffer::pFloat(jfloat value) {
    jint floatInt = jvm::floatToRawIntBits(value);
    this->data[this->offset++] = jvm::i2b(floatInt >> 24);
    this->data[this->offset++] = jvm::i2b(floatInt >> 16);
    this->data[this->offset++] = jvm::i2b(floatInt >> 8);
    this->data[this->offset++] = jvm::i2b(floatInt);
}

// client!wa.a (JI)V
void Buffer::p8(jlong value) {
    this->data[this->offset++] = jvm::i2b(jvm::l2i(value >> 56));
    this->data[this->offset++] = jvm::i2b(jvm::l2i(value >> 48));
    this->data[this->offset++] = jvm::i2b(jvm::l2i(value >> 40));
    this->data[this->offset++] = jvm::i2b(jvm::l2i(value >> 32));
    this->data[this->offset++] = jvm::i2b(jvm::l2i(value >> 24));
    this->data[this->offset++] = jvm::i2b(jvm::l2i(value >> 16));
    this->data[this->offset++] = jvm::i2b(jvm::l2i(value >> 8));
    this->data[this->offset++] = jvm::i2b(jvm::l2i(value));
}

// client!wa.h (II)V
void Buffer::pVarInt(jint value) {
    if ((value & (jint)0xffffff80) != 0) {
        if ((value & (jint)0xffffc000) != 0) {
            if ((value & (jint)0xFFE00000) != 0) {
                if ((value & (jint)0xF0000000) != 0) {
                    this->p1(jvm::iushr(value, 28) | 0x80);
                }
                this->p1(jvm::iushr(value, 21) | 0x80);
            }
            this->p1(jvm::iushr(value, 14) | 0x80);
        }
        this->p1(jvm::iushr(value, 7) | 0x80);
    }
    this->p1(value & 0x7F);
}

// client!wa.a (IIJ)V
void Buffer::pVarLong(jint size, jlong value) {
    jint bytes = size - 1;
    if (bytes < 0 || bytes > 7) {
        throw jvm::IllegalArgumentException();
    }
    for (jint shift = bytes * 8; shift >= 0; shift -= 8) {
        this->data[this->offset++] = jvm::i2b(jvm::l2i(jvm::lshr(value, shift)));
    }
}

// client!wa.a (ILclient!na;)V
void Buffer::pjstr(jvm::Ref<JagString> value) {
    this->offset += value->encodeString(this->data, this->offset, value->length());
    this->data[this->offset++] = 0;
}

// client!wa.a ([BIII)V
void Buffer::pdata(jvm::JArray<jbyte> src, jint len) {
    for (jint i = 0; i < len; i++) {
        this->data[this->offset++] = src[i];
    }
}

// client!wa.g (II)V
void Buffer::psmarts(jint value) {
    if (value >= 0 && value < 128) {
        this->p1(value);
    } else if (value >= 0 && value < 0x8000) {
        this->p2(value + 0x8000);
    } else {
        throw jvm::IllegalArgumentException("psmarts out of range: " + jvm::toString(value));
    }
}

// static initializers, in Java's textual order
void Buffer::clinit() {
    allocatedMin = JArray<JArray<jbyte> >(1000);
    allocatedMid = JArray<JArray<jbyte> >(250);
    allocatedMax = JArray<JArray<jbyte> >(50);
    CRC32_TABLE = JArray<jint>(256);
    CRC64_TABLE = JArray<jlong>(256);
    for (jint i = 0; i < 256; i++) {
        jint temp = i;
        for (jint j = 0; j < 8; j++) {
            if ((temp & 0x1) == 1) {
                temp = jvm::iushr(temp, 1) ^ (jint)0xEDB88320;
            } else {
                temp = jvm::iushr(temp, 1);
            }
        }
        CRC32_TABLE[i] = temp;
    }
    for (jint i = 0; i < 256; i++) {
        jlong temp = i;
        for (jint j = 0; j < 8; j++) {
            if ((temp & 0x1LL) == 1LL) {
                temp = jvm::lushr(temp, 1) ^ (jlong)0xC96C5795D7870F42ULL;
            } else {
                temp = jvm::lushr(temp, 1);
            }
        }
        CRC64_TABLE[i] = temp;
    }
}


} // namespace rt4
