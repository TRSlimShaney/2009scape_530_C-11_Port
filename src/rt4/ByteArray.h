// rt4/ByteArray.java -> C++11. Hand-ported.
#ifndef RT4_BYTEARRAY_H
#define RT4_BYTEARRAY_H

#include "jvm/jvm.h"

namespace rt4 {

// client!u
class ByteArray : public jvm::JObject {  // Java abstract class
public:
    static jboolean directBuffersUnsupported;  // client!gk.g Z

    ByteArray();
    virtual ~ByteArray();

    static jvm::JArray<jbyte> unwrap(jvm::Ref<jvm::JObject> in, jboolean copy);  // client!km.a (ILjava/lang/Object;Z)[B
    static jvm::JArray<jbyte> copy(jvm::JArray<jbyte> in);  // client!bm.a (B[B)[B
    static jvm::Ref<jvm::JObject> wrap(jvm::JArray<jbyte> bytes);  // client!cj.a (ZI[B)Ljava/lang/Object;
    virtual jvm::JArray<jbyte> get() = 0;  // client!u.a (I)[B
    virtual void set(jvm::JArray<jbyte> bytes) = 0;  // client!u.a (I[B)V
};

} // namespace rt4

#endif
