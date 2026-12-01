// rt4/DirectByteArray.java -> C++11. Hand-ported.
#include "rt4/DirectByteArray.h"

#include "rt4/ByteArray.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- DirectByteArray -------------------------------------------------------

DirectByteArray::DirectByteArray() {
}

DirectByteArray::~DirectByteArray() {
}

// client!ua.a (I[B)V
void DirectByteArray::set(jvm::JArray<jbyte> bytes) {
    // ByteBuffer.allocateDirect + put: a private copy
    this->buffer = JArray<jbyte>(bytes.length());
    jvm::arraycopy(bytes, 0, this->buffer, 0, bytes.length());
}

// client!ua.a (I)[B
jvm::JArray<jbyte> DirectByteArray::get() {
    // a fresh copy on every call, as ByteBuffer.get(byte[]) gives
    JArray<jbyte> bytes(this->buffer.length());
    jvm::arraycopy(this->buffer, 0, bytes, 0, bytes.length());
    return bytes;
}


} // namespace rt4
