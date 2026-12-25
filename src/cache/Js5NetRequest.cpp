#include "cache/Js5NetRequest.h"

#include "cache/Js5Request.h"
#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Js5NetRequest::Js5NetRequest() = default;
Js5NetRequest::~Js5NetRequest() = default;

int Js5NetRequest::getPercentageComplete() {
    return buffer == nullptr ? 0 : jvm::idiv(buffer->offset * 100, (buffer->data.length() - trailerLen));
}

JArray<int8_t> Js5NetRequest::getData() {
    if (incomplete || (buffer->offset < buffer->data.length() - trailerLen)) {
        throw jvm::RuntimeException();
    }
    return buffer->data;
}

} // namespace rt4
