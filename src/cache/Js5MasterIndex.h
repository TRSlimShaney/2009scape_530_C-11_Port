#ifndef RT4_JS5MASTERINDEX_H
#define RT4_JS5MASTERINDEX_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Cache;
class Js5CacheQueue;
class Js5CachedResourceProvider;
class Js5NetQueue;
class Js5NetRequest;

class Js5MasterIndex : public jvm::JObject {
public:
    Ref<Buffer> buffer;
    JArray<Ref<Js5CachedResourceProvider>> resourceProviders;
    Ref<Js5CacheQueue> cacheQueue;
    Ref<Js5NetQueue> netQueue;
    Ref<Js5NetRequest> request;

    Js5MasterIndex(Ref<Js5NetQueue> netQueue, Ref<Js5CacheQueue> cacheQueue);
    virtual ~Js5MasterIndex();

    bool isReady();
    void processResourceProviders();
    Ref<Js5CachedResourceProvider> getResourceProvider(int archive, Ref<Cache> cache, Ref<Cache> masterCache);
    Ref<Js5CachedResourceProvider> createResourceProvider(Ref<Cache> masterCache, int archive, Ref<Cache> cache);
};

} // namespace rt4

#endif
