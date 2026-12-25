#include "cache/Js5CacheRequest.h"

#include "cache/Cache.h"
#include "cache/Js5Request.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Js5CacheRequest::Js5CacheRequest() = default;
Js5CacheRequest::~Js5CacheRequest() = default;

JArray<int8_t> Js5CacheRequest::getData() {
    if (incomplete) {
        throw jvm::RuntimeException();
    }
    return data;
}

int Js5CacheRequest::getPercentageComplete() {
    return incomplete ? 0 : 100;
}

} // namespace rt4
