#ifndef RT4_JS5CACHEDRESOURCEPROVIDER_H
#define RT4_JS5CACHEDRESOURCEPROVIDER_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"
#include "cache/Js5ResourceProvider.h"

namespace rt4 {

class Node;
class Cache;
template <typename T> class HashTable;
class Js5CacheQueue;
class Js5Index;
class Js5NetQueue;
class Js5Request;
template <typename T> class LinkedList;

class Js5CachedResourceProvider : public Js5ResourceProvider {
public:
    static Ref<jext::java_util_zip_CRC32> crc32;  // initializer not ported
    Ref<Js5Index> index;
    JArray<int8_t> groupStatus;
    bool prefetchAll_{};
    int verifiedGroups = 0;
    Ref<HashTable<Js5Request>> requests;
    int group = 0;
    Ref<LinkedList<Node>> prefetchQueue;
    int64_t orphanCheckTime = INT64_C(0);
    int archive{};
    Ref<Cache> cache;
    bool verifyAll{};
    Ref<LinkedList<Node>> groupQueue;
    Ref<Js5CacheQueue> cacheQueue;
    int expectedChecksum{};
    bool discardOrphans{};
    Ref<Cache> masterCache;
    Ref<Js5NetQueue> netQueue;
    int expectedVersion{};
    Ref<Js5Request> indexRequest;

    Js5CachedResourceProvider(int archive, Ref<Cache> cache, Ref<Cache> masterCache, Ref<Js5NetQueue> netQueue, Ref<Js5CacheQueue> cacheQueue, int expectedChecksum, int expectedVersion, bool discardOrphans);
    virtual ~Js5CachedResourceProvider();

    virtual void prefetchGroup(int group) override;
    virtual Ref<Js5Index> fetchIndex() override;
    void prefetchAll();
    int getVerifiedGroups();
    int getTotalVerifiedGroups();
    void loop();
    virtual int getPercentageComplete(int group) override;
    int getIndexSize();
    Ref<Js5Request> fetchGroupInner(int mode, int group);
    void processPrefetchQueue();
    int getIndexPercentageComplete();
    virtual JArray<int8_t> fetchGroup(int group) override;

    static void clinit();
};

} // namespace rt4

#endif
