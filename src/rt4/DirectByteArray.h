#ifndef RT4_DIRECTBYTEARRAY_H
#define RT4_DIRECTBYTEARRAY_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/ByteArray.h"

namespace rt4 {

class DirectByteArray : public ByteArray {
public:
    jvm::JArray<int8_t> buffer;  // a direct buffer is just a private byte copy here

    DirectByteArray();
    virtual ~DirectByteArray();

    virtual void set(jvm::JArray<int8_t> bytes) override;
    virtual jvm::JArray<int8_t> get() override;
};

} // namespace rt4

#endif
