// rt4/Js5CacheRequest.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Js5CacheRequest.h"

#include "rt4/Cache.h"
#include "rt4/Js5Request.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Js5CacheRequest -------------------------------------------------------

Js5CacheRequest::Js5CacheRequest() {
}

Js5CacheRequest::~Js5CacheRequest() {
}

// client!c.b (Z)[B
jvm::JArray<jbyte> Js5CacheRequest::getData() {
    if (this->incomplete) {
        throw jvm::RuntimeException();
    }
    return this->data;
}

// client!c.a (Z)I
jint Js5CacheRequest::getPercentageComplete() {
    return this->incomplete ? 0 : 100;
}


} // namespace rt4
