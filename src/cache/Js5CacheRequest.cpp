#include "cache/Js5CacheRequest.h"

#include <cstdint>

#include "core/Array.h"
#include "core/Errors.h"

namespace rt4 {

Array<int8_t> Js5CacheRequest::getData() const {
    if (incomplete) throw Error();
    return data;
}

} // namespace rt4
