#ifndef RT4_BYTEARRAY_H
#define RT4_BYTEARRAY_H

#include "jvm/jvm.h"

namespace rt4 {

class ByteArray : public jvm::JObject {  // Java abstract class
public:
    static bool directBuffersUnsupported;

    ByteArray();
    virtual ~ByteArray();

    static jvm::JArray<int8_t> unwrap(jvm::Ref<jvm::JObject> in, bool copy);
    static jvm::JArray<int8_t> copy(jvm::JArray<int8_t> in);
    static jvm::Ref<jvm::JObject> wrap(jvm::JArray<int8_t> bytes);
    virtual jvm::JArray<int8_t> get() = 0;
    virtual void set(jvm::JArray<int8_t> bytes) = 0;
};

} // namespace rt4

#endif
