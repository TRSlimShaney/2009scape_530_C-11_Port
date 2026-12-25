#ifndef RT4_JS5CACHEREQUEST_H
#define RT4_JS5CACHEREQUEST_H

#include "jvm/jvm.h"
#include "cache/Js5Request.h"

namespace rt4 {

class Cache;

class Js5CacheRequest : public Js5Request {
public:
    Ref<Cache> cache;
    JArray<int8_t> data;
    int type{};

    Js5CacheRequest();
    virtual ~Js5CacheRequest();

    virtual JArray<int8_t> getData() override;
    virtual int getPercentageComplete() override;
};

} // namespace rt4

#endif
