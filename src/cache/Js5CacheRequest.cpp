#include "cache/Js5CacheRequest.h"

namespace rt4 {

JArray<int8_t> Js5CacheRequest::getData() const {
    if (incomplete) throw jvm::RuntimeException();
    return data;
}

} // namespace rt4
