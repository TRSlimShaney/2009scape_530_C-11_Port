#ifndef RT4_JS5MASTERINDEX_H
#define RT4_JS5MASTERINDEX_H

#include <vector>

#include "core/Array.h"
#include "core/Object.h"
#include "core/Owned.h"


namespace rt4 {

class Buffer;
class Cache;
class Js5CacheQueue;
class Js5CachedResourceProvider;
class Js5NetQueue;
class Js5NetRequest;

// The server's list of archives, with the checksum and version of each one's index.
class Js5MasterIndex {
public:
    Js5MasterIndex(Borrowed<Js5NetQueue> netQueue, Borrowed<Js5CacheQueue> cacheQueue);
    ~Js5MasterIndex();

    bool isReady();  // asks for the list until it has come
    // Not in the original: makes the list from the indexes on the drive, as if the server had just these. False if one is missing.
    bool makeFrom(Cache& masterCache, int archives);
    Js5CachedResourceProvider& getResourceProvider(int archive, Borrowed<Cache> cache, Borrowed<Cache> masterCache);
    void processResourceProviders();

private:
    void use(const Array<int8_t>& list);

    const Borrowed<Js5NetQueue> netQueue_;
    const Borrowed<Js5CacheQueue> cacheQueue_;
    Ref<Js5NetRequest> request_;
    Owned<Buffer> buffer_;
    std::vector<Owned<Js5CachedResourceProvider>> providers_;
};

} // namespace rt4

#endif
