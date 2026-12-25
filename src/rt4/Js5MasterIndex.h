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
    jvm::Ref<Buffer> buffer;
    jvm::JArray<jvm::Ref<Js5CachedResourceProvider> > resourceProviders;
    jvm::Ref<Js5CacheQueue> cacheQueue;
    jvm::Ref<Js5NetQueue> netQueue;
    jvm::Ref<Js5NetRequest> request;

    Js5MasterIndex(jvm::Ref<Js5NetQueue> netQueue, jvm::Ref<Js5CacheQueue> cacheQueue);
    virtual ~Js5MasterIndex();

    bool isReady();
    void processResourceProviders();
    jvm::Ref<Js5CachedResourceProvider> getResourceProvider(int archive, jvm::Ref<Cache> cache, jvm::Ref<Cache> masterCache);
    jvm::Ref<Js5CachedResourceProvider> createResourceProvider(jvm::Ref<Cache> masterCache, int archive, jvm::Ref<Cache> cache);
};

} // namespace rt4

#endif
