// rt4/DirectByteArray.java -> C++11. Hand-ported.
#ifndef RT4_DIRECTBYTEARRAY_H
#define RT4_DIRECTBYTEARRAY_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/ByteArray.h"

namespace rt4 {

// client!ua
class DirectByteArray : public ByteArray {  // Java class
public:
    jvm::JArray<jbyte> buffer;  // client!ua.m Ljava/nio/ByteBuffer; a direct buffer is just a private byte copy here

    DirectByteArray();
    virtual ~DirectByteArray();

    virtual void set(jvm::JArray<jbyte> bytes) override;  // client!ua.a (I[B)V
    virtual jvm::JArray<jbyte> get() override;  // client!ua.a (I)[B
};

} // namespace rt4

#endif
