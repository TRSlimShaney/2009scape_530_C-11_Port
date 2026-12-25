#include "rt4/Js5Compression.h"

#include "rt4/Buffer.h"
#include "rt4/Bzip2Decompressor.h"
#include "rt4/GzipDecompressor.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<GzipDecompressor> Js5Compression::GZIP_DECOMPRESSOR;
constexpr int Js5Compression::MAX_LENGTH;

Js5Compression::Js5Compression() {
}

Js5Compression::~Js5Compression() {
}

jvm::JArray<int8_t> Js5Compression::uncompress(jvm::JArray<int8_t> in) {
    Ref<Buffer> buffer = jnew<Buffer>(in);
    int type = buffer->g1();
    int len = buffer->g4();
    if (len < 0 || (MAX_LENGTH != 0 && MAX_LENGTH < len)) {
        throw jvm::RuntimeException();
    } else if (type == 0) {
        JArray<int8_t> bytes(len);
        buffer->gdata(len, bytes);
        return bytes;
    } else {
        int uncompressedLen = buffer->g4();
        if (uncompressedLen < 0 || (MAX_LENGTH != 0 && MAX_LENGTH < uncompressedLen)) {
            throw jvm::RuntimeException();
        }
        JArray<int8_t> out(uncompressedLen);
        if (type == 1) {
            Bzip2Decompressor::bunzip2(out, uncompressedLen, in, len);
        } else {
            GZIP_DECOMPRESSOR->decompress(out, buffer);
        }
        return out;
    }
}

// static initializers, in Java's textual order
void Js5Compression::clinit() {
    GZIP_DECOMPRESSOR = jvm::jnew<GzipDecompressor>();
}

} // namespace rt4
