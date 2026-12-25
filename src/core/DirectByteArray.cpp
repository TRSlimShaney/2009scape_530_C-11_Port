#include "core/DirectByteArray.h"

#include "core/ByteArray.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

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
