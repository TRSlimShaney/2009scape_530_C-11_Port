#include "rt4/Js5CacheRequest.h"

#include "rt4/Cache.h"
#include "rt4/Js5Request.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Js5CacheRequest::Js5CacheRequest() {
}

Js5CacheRequest::~Js5CacheRequest() {
}

jvm::JArray<int8_t> Js5CacheRequest::getData() {
    if (incomplete) {
        throw jvm::RuntimeException();
    }
    return data;
}

int Js5CacheRequest::getPercentageComplete() {
    return incomplete ? 0 : 100;
}

} // namespace rt4
