#include "cache/Js5NetRequest.h"

#include <cstdint>

#include "core/Array.h"
#include "core/Errors.h"
#include "core/Buffer.h"

namespace rt4 {

Js5NetRequest::Js5NetRequest(int archive, int group, int trailerLength, bool urgent)
    : key(archive << 16 | group), trailerLength(trailerLength) {
    this->urgent = urgent;
}

int Js5NetRequest::getPercentageComplete() const {
    return buffer == nullptr ? 0 : (int)((int64_t)buffer->offset * 100 / (buffer->data.length() - trailerLength));
}

Array<int8_t> Js5NetRequest::getData() const {
    if (incomplete) throw Error();
    return buffer->data;
}

} // namespace rt4
