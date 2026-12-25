#include "rt4/ByteArray.h"

#include "rt4/DirectByteArray.h"
#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

bool ByteArray::directBuffersUnsupported = false;

ByteArray::ByteArray() {
}

ByteArray::~ByteArray() {
}

jvm::JArray<int8_t> ByteArray::unwrap(jvm::Ref<jvm::JObject> in, bool copy) {
    if (in == nullptr) {
        return nullptr;
    } else if (JArray<int8_t>::isInstance(in)) {
        JArray<int8_t> bytes = JArray<int8_t>::fromObject(in);
        return copy ? ByteArray::copy(bytes) : bytes;
    } else if (jvm::instanceOf<ByteArray>(in)) {
        Ref<ByteArray> array = jvm::jcast<ByteArray>(in);
        return array->get();
    } else {
        throw jvm::IllegalArgumentException();
    }
}

jvm::JArray<int8_t> ByteArray::copy(jvm::JArray<int8_t> in) {
    int len = in.length();
    JArray<int8_t> out(len);
    JagString::copy(in, 0, out, 0, len);
    return out;
}

jvm::Ref<jvm::JObject> ByteArray::wrap(jvm::JArray<int8_t> bytes) {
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
