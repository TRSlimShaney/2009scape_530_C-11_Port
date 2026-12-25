#include "rt4/DirectByteArray.h"

#include "rt4/ByteArray.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

DirectByteArray::DirectByteArray() {
}

DirectByteArray::~DirectByteArray() {
}

void DirectByteArray::set(JArray<int8_t> bytes) {
    // ByteBuffer.allocateDirect + put: a private copy
    buffer = JArray<int8_t>(bytes.length());
    jvm::arraycopy(bytes, 0, buffer, 0, bytes.length());
}

JArray<int8_t> DirectByteArray::get() {
    // a fresh copy on every call, as ByteBuffer.get(byte[]) gives
    JArray<int8_t> bytes(buffer.length());
    jvm::arraycopy(buffer, 0, bytes, 0, bytes.length());
    return bytes;
}

} // namespace rt4
