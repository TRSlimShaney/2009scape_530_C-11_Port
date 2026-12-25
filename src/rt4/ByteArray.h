#ifndef RT4_BYTEARRAY_H
#define RT4_BYTEARRAY_H

#include "jvm/jvm.h"

namespace rt4 {

class ByteArray : public jvm::JObject {  // Java abstract class
public:
    static bool directBuffersUnsupported;

    ByteArray();
    virtual ~ByteArray();

    static JArray<int8_t> unwrap(Ref<jvm::JObject> in, bool copy);
    static JArray<int8_t> copy(JArray<int8_t> in);
    static Ref<jvm::JObject> wrap(JArray<int8_t> bytes);
    virtual JArray<int8_t> get() = 0;
    virtual void set(JArray<int8_t> bytes) = 0;
};

} // namespace rt4

#endif
