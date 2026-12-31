#ifndef RT4_JS5CACHEDRESOURCEPROVIDER_H
#define RT4_JS5CACHEDRESOURCEPROVIDER_H

#include <cstdint>
#include <deque>
#include <unordered_map>
#include <vector>

#include "cache/Js5ResourceProvider.h"
#include "core/Array.h"
#include "core/Owned.h"

namespace rt4 {

class Cache;
class Js5CacheQueue;
class Js5NetQueue;
class Js5Request;

// Gets an archive from the cache on disk as far as that is sound, and the rest from the server, writing
// it to the disk. Without a cache everything comes from the server.
class Js5CachedResourceProvider : public Js5ResourceProvider {
public:
    Js5CachedResourceProvider(int archive, Borrowed<Cache> cache, Borrowed<Cache> masterCache, Borrowed<Js5NetQueue> netQueue,
                              Borrowed<Js5CacheQueue> cacheQueue, int expectedChecksum, int expectedVersion);
    ~Js5CachedResourceProvider();

    Borrowed<Js5Index> fetchIndex() override;
    Array<int8_t> fetchGroup(int group) override;
    void prefetchGroup(int group) override;
    int getPercentageComplete(int group) override;
    bool isOnDisk(int group) const override { return cache_ != nullptr && (status_[(size_t)group] == SOUND || status_[(size_t)group] == ELSEWHERE); }

    void prefetchAll();  // fetches every group ahead, once it is known which ones the disk has
    void processPrefetchQueue();
    void loop();

    int getIndexPercentageComplete();
    int getIndexSize() const;
    int getVerifiedGroups() const { return verifiedGroups_; }
    int getTotalVerifiedGroups() const;

private:
    enum Status : int8_t { UNKNOWN, SOUND, WRITTEN, NOT_ON_DISK, ELSEWHERE };  // WRITTEN: given to the disk, and sound, but not read from it yet
    enum Purpose { NOW, VERIFY, AHEAD };  // for the game, to see if the disk's copy is sound, or to have it on disk

    Ref<Js5Request> request(int group, Purpose purpose);  // null while it hasn't come
    void requestIndex();
    void retry(int group, const Ref<Js5Request>& failed);
    void setSound(int group, Status how);
    bool isSound(int group) const { const Status how = status_[(size_t)group]; return how == SOUND || how == WRITTEN || how == ELSEWHERE; }
    void walk();
    bool walk(Purpose purpose);
    void dropOrphans();

    const int archive_;
    const Borrowed<Cache> cache_, masterCache_;
    const Borrowed<Js5NetQueue> netQueue_;
    const Borrowed<Js5CacheQueue> cacheQueue_;
    const int expectedChecksum_, expectedVersion_;

    Owned<Js5Index> index_;
    Ref<Js5Request> indexRequest_;
    std::vector<Status> status_;  // of each group, if there is a cache
    int verifiedGroups_ = 0;
    std::unordered_map<int, Ref<Js5Request>> requests_;
    std::deque<int> prefetches_;  // asked for with prefetchGroup

    // The walk over all groups: first to verify those on disk, then to fetch the others if wanted.
    bool walking_, verifyAll_;
    bool prefetchAll_ = false;
    int nextGroup_ = 0;
    std::deque<int> begun_;  // those that hadn't come when the walk got to them

    int64_t orphanCheckTime_ = 0;
};

} // namespace rt4

#endif
