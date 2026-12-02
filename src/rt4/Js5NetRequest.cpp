// rt4/Js5NetRequest.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Js5NetRequest.h"

#include "rt4/Buffer.h"
#include "rt4/Js5Request.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Js5NetRequest ---------------------------------------------------------

Js5NetRequest::Js5NetRequest() {
}

Js5NetRequest::~Js5NetRequest() {
}

// client!pm.a (Z)I
jint Js5NetRequest::getPercentageComplete() {
    return this->buffer == nullptr ? 0 : jvm::idiv(this->buffer->offset * 100, (this->buffer->data.length() - this->trailerLen));
}

// client!pm.b (Z)[B
jvm::JArray<jbyte> Js5NetRequest::getData() {
    if (this->incomplete || (this->buffer->offset < this->buffer->data.length() - this->trailerLen)) {
        throw jvm::RuntimeException();
    }
    return this->buffer->data;
}


} // namespace rt4
