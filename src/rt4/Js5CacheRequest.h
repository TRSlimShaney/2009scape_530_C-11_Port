#ifndef RT4_JS5CACHEREQUEST_H
#define RT4_JS5CACHEREQUEST_H

#include "jvm/jvm.h"
#include "rt4/Js5Request.h"

namespace rt4 {

class Cache;

class Js5CacheRequest : public Js5Request {
public:
    jvm::Ref<Cache> cache;
    jvm::JArray<int8_t> data;
    int type{};

    Js5CacheRequest();
    virtual ~Js5CacheRequest();

    virtual jvm::JArray<int8_t> getData() override;
    virtual int getPercentageComplete() override;
};

} // namespace rt4

#endif
