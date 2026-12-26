#ifndef RT4_JS5CACHEREQUEST_H
#define RT4_JS5CACHEREQUEST_H

#include <cstdint>

#include "cache/Cache.h"
#include "cache/Js5Request.h"
#include "core/Array.h"

namespace rt4 {

// A group to read from the disk, or to write to it.
class Js5CacheRequest : public Js5Request {
public:
    Js5CacheRequest(Borrowed<Cache> cache, int group, bool writes) : cache(cache), group(group), writes(writes) {}

    bool isFromDisk() const override { return true; }
    int getPercentageComplete() const override { return incomplete ? 0 : 100; }
    Array<int8_t> getData() const override;

    const Borrowed<Cache> cache;
    const int group;
    const bool writes;
    Array<int8_t> data;
};

} // namespace rt4

#endif
