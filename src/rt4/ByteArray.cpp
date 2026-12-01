// rt4/ByteArray.java -> C++11. Hand-ported.
#include "rt4/ByteArray.h"

#include "rt4/DirectByteArray.h"
#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ByteArray -------------------------------------------------------------

jboolean ByteArray::directBuffersUnsupported = false;

ByteArray::ByteArray() {
}

ByteArray::~ByteArray() {
}

// client!km.a (ILjava/lang/Object;Z)[B
jvm::JArray<jbyte> ByteArray::unwrap(jvm::Ref<jvm::JObject> in, jboolean copy) {
    if (in == nullptr) {
        return nullptr;
    } else if (JArray<jbyte>::isInstance(in)) {
        JArray<jbyte> bytes = JArray<jbyte>::fromObject(in);
        return copy ? ByteArray::copy(bytes) : bytes;
    } else if (jvm::instanceOf<ByteArray>(in)) {
        Ref<ByteArray> array = jvm::jcast<ByteArray>(in);
        return array->get();
    } else {
        throw jvm::IllegalArgumentException();
    }
}

// client!bm.a (B[B)[B
jvm::JArray<jbyte> ByteArray::copy(jvm::JArray<jbyte> in) {
    jint len = in.length();
    JArray<jbyte> out(len);
    JagString::copy(in, 0, out, 0, len);
    return out;
}

// client!cj.a (ZI[B)Ljava/lang/Object;
jvm::Ref<jvm::JObject> ByteArray::wrap(jvm::JArray<jbyte> bytes) {
    if (bytes == nullptr) {
        return nullptr;
    }
    if (bytes.length() > 136 && !directBuffersUnsupported) {
        try {
            Ref<ByteArray> array = jnew<DirectByteArray>();
            array->set(bytes);
            return array;
        } catch (const jvm::Throwable&) {
            directBuffersUnsupported = true;
        }
    }
    return bytes.toObject();
}


} // namespace rt4
