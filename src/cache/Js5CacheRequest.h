#ifndef RT4_JS5CACHEREQUEST_H
#define RT4_JS5CACHEREQUEST_H

#include "cache/Cache.h"
#include "cache/Js5Request.h"

namespace rt4 {

// A group to read from the disk, or to write to it.
class Js5CacheRequest : public Js5Request {
public:
    Js5CacheRequest(const Ref<Cache>& cache, int group, bool writes) : cache(cache), group(group), writes(writes) {}

    bool isFromDisk() const override { return true; }
    int getPercentageComplete() const override { return incomplete ? 0 : 100; }
    JArray<int8_t> getData() const override;

    const Ref<Cache> cache;
    const int group;
    const bool writes;
    JArray<int8_t> data;
};

} // namespace rt4

#endif
