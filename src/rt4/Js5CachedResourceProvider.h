#ifndef RT4_JS5CACHEDRESOURCEPROVIDER_H
#define RT4_JS5CACHEDRESOURCEPROVIDER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/Js5ResourceProvider.h"

namespace rt4 {

class Cache;
class HashTable;
class Js5CacheQueue;
class Js5Index;
class Js5NetQueue;
class Js5Request;
class LinkedList;

class Js5CachedResourceProvider : public Js5ResourceProvider {
public:
    static jvm::Ref<jext::java_util_zip_CRC32> crc32;  // initializer not ported
    jvm::Ref<Js5Index> index;
    jvm::JArray<int8_t> groupStatus;
    bool prefetchAll_{};
    int verifiedGroups = 0;
    jvm::Ref<HashTable> requests;
    int group = 0;
    jvm::Ref<LinkedList> prefetchQueue;
    int64_t orphanCheckTime = INT64_C(0);
    int archive{};
    jvm::Ref<Cache> cache;
    bool verifyAll{};
    jvm::Ref<LinkedList> groupQueue;
    jvm::Ref<Js5CacheQueue> cacheQueue;
    int expectedChecksum{};
    bool discardOrphans{};
    jvm::Ref<Cache> masterCache;
    jvm::Ref<Js5NetQueue> netQueue;
    int expectedVersion{};
    jvm::Ref<Js5Request> indexRequest;

    Js5CachedResourceProvider(int archive, jvm::Ref<Cache> cache, jvm::Ref<Cache> masterCache, jvm::Ref<Js5NetQueue> netQueue, jvm::Ref<Js5CacheQueue> cacheQueue, int expectedChecksum, int expectedVersion, bool discardOrphans);
    virtual ~Js5CachedResourceProvider();

    virtual void prefetchGroup(int group) override;
    virtual jvm::Ref<Js5Index> fetchIndex() override;
    void prefetchAll();
    int getVerifiedGroups();
    int getTotalVerifiedGroups();
    void loop();
    virtual int getPercentageComplete(int group) override;
    int getIndexSize();
    jvm::Ref<Js5Request> fetchGroupInner(int mode, int group);
    void processPrefetchQueue();
    int getIndexPercentageComplete();
    virtual jvm::JArray<int8_t> fetchGroup(int group) override;

    static void clinit();
};

} // namespace rt4

#endif
