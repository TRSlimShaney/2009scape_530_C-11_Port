#ifndef RT4_JS5MASTERINDEX_H
#define RT4_JS5MASTERINDEX_H

#include <vector>

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Cache;
class Js5CacheQueue;
class Js5CachedResourceProvider;
class Js5NetQueue;
class Js5NetRequest;

// The server's list of archives, with the checksum and version of each one's index.
class Js5MasterIndex : public jvm::JObject {
public:
    Js5MasterIndex(const Ref<Js5NetQueue>& netQueue, const Ref<Js5CacheQueue>& cacheQueue);
    ~Js5MasterIndex();

    bool isReady();  // asks for the list until it has come
    Ref<Js5CachedResourceProvider> getResourceProvider(int archive, const Ref<Cache>& cache, const Ref<Cache>& masterCache);
    void processResourceProviders();

private:
    const Ref<Js5NetQueue> netQueue_;
    const Ref<Js5CacheQueue> cacheQueue_;
    Ref<Js5NetRequest> request_;
    Ref<Buffer> buffer_;
    std::vector<Ref<Js5CachedResourceProvider>> providers_;
};

} // namespace rt4

#endif
