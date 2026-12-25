#ifndef RT4_DIRECTBYTEARRAY_H
#define RT4_DIRECTBYTEARRAY_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"
#include "core/ByteArray.h"

namespace rt4 {

class DirectByteArray : public ByteArray {
public:
    JArray<int8_t> buffer;  // a direct buffer is just a private byte copy here

    virtual void set(JArray<int8_t> bytes) override;
    virtual JArray<int8_t> get() override;
};

} // namespace rt4

#endif
