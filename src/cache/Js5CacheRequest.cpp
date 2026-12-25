#include "cache/Js5CacheRequest.h"

namespace rt4 {

Array<int8_t> Js5CacheRequest::getData() const {
    if (incomplete) throw jvm::RuntimeException();
    return data;
}

} // namespace rt4
