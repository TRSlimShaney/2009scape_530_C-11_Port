#include "rt4/Js5NetRequest.h"

#include "rt4/Buffer.h"
#include "rt4/Js5Request.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Js5NetRequest::Js5NetRequest() {
}

Js5NetRequest::~Js5NetRequest() {
}

int Js5NetRequest::getPercentageComplete() {
    return buffer == nullptr ? 0 : jvm::idiv(buffer->offset * 100, (buffer->data.length() - trailerLen));
}

jvm::JArray<int8_t> Js5NetRequest::getData() {
    if (incomplete || (buffer->offset < buffer->data.length() - trailerLen)) {
        throw jvm::RuntimeException();
    }
    return buffer->data;
}

} // namespace rt4
