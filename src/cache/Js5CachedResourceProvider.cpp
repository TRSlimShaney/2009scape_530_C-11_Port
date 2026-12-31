#include "cache/Js5CachedResourceProvider.h"

#include <algorithm>
#include <cstdint>
#include <functional>

#include "core/Array.h"
#include "core/Errors.h"
#include "cache/Cache.h"
#include "cache/Js5CacheQueue.h"
#include "cache/Js5CacheRequest.h"
#include "cache/Js5Index.h"
#include "cache/Js5NetQueue.h"
#include "cache/Js5NetRequest.h"
#include "core/Buffer.h"
#include "core/MonotonicClock.h"

namespace rt4 {

namespace {

const int INDEX_ARCHIVE = 255;
const int VERSION = 2;  // bytes behind each group on disk
const int MAX_DISK_REQUESTS = 250;

bool isIntact(const Array<int8_t>& data, int checksum) {
    return data != nullptr && data.length() > VERSION && Buffer::crc32(data, data.length() - VERSION) == checksum;
}

} // namespace

Js5CachedResourceProvider::Js5CachedResourceProvider(int archive, Borrowed<Cache> cache, Borrowed<Cache> masterCache,
                                                     Borrowed<Js5NetQueue> netQueue, Borrowed<Js5CacheQueue> cacheQueue,
                                                     int expectedChecksum, int expectedVersion)
    : archive_(archive), cache_(cache), masterCache_(masterCache), netQueue_(netQueue), cacheQueue_(cacheQueue),
      expectedChecksum_(expectedChecksum), expectedVersion_(expectedVersion), walking_(cache != nullptr), verifyAll_(cache != nullptr) {
    if (masterCache_ != nullptr) indexRequest_ = cacheQueue_->readSynchronous(masterCache_, archive_);
}

Js5CachedResourceProvider::~Js5CachedResourceProvider() = default;

void Js5CachedResourceProvider::requestIndex() {
    indexRequest_ = nullptr;
    if (!netQueue_->isUrgentRequestQueueFull()) indexRequest_ = netQueue_->read(INDEX_ARCHIVE, 0, archive_, true);
}

Borrowed<Js5Index> Js5CachedResourceProvider::fetchIndex() {
    if (index_ != nullptr) return index_;
    if (indexRequest_ == nullptr) requestIndex();
    if (indexRequest_ == nullptr || indexRequest_->incomplete) return nullptr;

    const Array<int8_t> data = indexRequest_->getData();
    const bool fromDisk = indexRequest_->isFromDisk();
    try {
        if (data != nullptr) index_ = makeOwned<Js5Index>(data, expectedChecksum_);
        if (fromDisk && index_ != nullptr && index_->version != expectedVersion_) index_ = nullptr;
    } catch (const Error&) {
        index_ = nullptr;
    }
    if (index_ == nullptr) {
        if (!fromDisk) netQueue_->rekey();
        requestIndex();
        return nullptr;
    }
    if (!fromDisk && masterCache_ != nullptr) cacheQueue_->write(masterCache_, archive_, data);
    if (cache_ != nullptr) {
        status_.assign((size_t)index_->capacity, UNKNOWN);
        verifiedGroups_ = 0;
    }
    indexRequest_ = nullptr;
    return index_;
}

int Js5CachedResourceProvider::getIndexPercentageComplete() {
    if (fetchIndex() != nullptr) return 100;
    return indexRequest_ == nullptr ? 0 : indexRequest_->getPercentageComplete();
}

int Js5CachedResourceProvider::getIndexSize() const {
    return index_ == nullptr ? 0 : index_->size;
}

int Js5CachedResourceProvider::getTotalVerifiedGroups() const {
    if (index_ == nullptr) return 0;
    if (!verifyAll_) return index_->size;
    return begun_.empty() ? 0 : begun_.front();
}

Array<int8_t> Js5CachedResourceProvider::fetchGroup(int group) {
    const Ref<Js5Request> done = request(group, NOW);
    if (done == nullptr) return nullptr;
    requests_.erase(group);
    return done->getData();
}

int Js5CachedResourceProvider::getPercentageComplete(int group) {
    const auto found = requests_.find(group);
    return found == requests_.end() ? 0 : found->second->getPercentageComplete();
}

void Js5CachedResourceProvider::setSound(int group, Status how) {
    if (!isSound(group)) verifiedGroups_++;
    status_[(size_t)group] = how;
}

void Js5CachedResourceProvider::retry(int group, const Ref<Js5Request>& failed) {
    requests_.erase(group);
    if (failed->urgent && !netQueue_->isUrgentRequestQueueFull()) {
        requests_[group] = netQueue_->read(archive_, VERSION, group, true);
    }
}

Ref<Js5Request> Js5CachedResourceProvider::request(int group, Purpose purpose) {
    Ref<Js5Request> request;
    const auto found = requests_.find(group);
    if (found != requests_.end()) request = found->second;
    // the game doesn't wait behind what is fetched ahead
    if (request != nullptr && purpose == NOW && !request->urgent && request->incomplete) request = nullptr;
    if (request == nullptr) {
        requests_.erase(group);
        const bool onDisk = cache_ != nullptr && status_[(size_t)group] != NOT_ON_DISK;
        if (purpose != NOW && cache_ == nullptr) throw Error();
        if (purpose == VERIFY) {
            request = cacheQueue_->read(cache_, group);
        } else if (purpose == AHEAD) {
            if (onDisk) throw Error();
            if (netQueue_->isPrefetchRequestQueueFull()) return nullptr;
            request = netQueue_->read(archive_, VERSION, group, false);
        } else if (onDisk) {
            request = cacheQueue_->readSynchronous(cache_, group);
        } else {
            if (netQueue_->isUrgentRequestQueueFull()) return nullptr;
            request = netQueue_->read(archive_, VERSION, group, true);
        }
        requests_[group] = request;
    }
    if (request->incomplete) return nullptr;

    Array<int8_t> data = request->getData();
    const int version = index_->groupVersions.at(group) & 0xFFFF;
    bool sound = isIntact(data, index_->groupChecksums.at(group));
    if (request->isFromDisk()) {
        if (sound) sound = ((data[data.length() - 2] & 0xFF) << 8 | (data[data.length() - 1] & 0xFF)) == version;
        if (!sound) {
            status_[(size_t)group] = NOT_ON_DISK;
            retry(group, request);
            return nullptr;
        }
        if (foundSound && status_[(size_t)group] == UNKNOWN) foundSound(group);
        setSound(group, SOUND);
    } else {
        if (!sound) {
            netQueue_->rekey();
            retry(group, request);
            return nullptr;
        }
        netQueue_->errors = 0;
        netQueue_->response = 0;
        data[data.length() - 2] = (int8_t)(version >> 8);
        data[data.length() - 1] = (int8_t)version;
        if (cache_ != nullptr) {
            cacheQueue_->write(cache_, group, data);
            setSound(group, WRITTEN);
        }
    }
    if (!request->urgent) requests_.erase(group);
    return request;
}

void Js5CachedResourceProvider::prefetchGroup(int group) {
    if (cache_ == nullptr || std::find(prefetches_.begin(), prefetches_.end(), group) != prefetches_.end()) return;
    prefetches_.push_back(group);
}

void Js5CachedResourceProvider::processPrefetchQueue() {
    if (!walking_ || fetchIndex() == nullptr) return;
    prefetches_.erase(std::remove_if(prefetches_.begin(), prefetches_.end(), [this](int group) {
        if (group < 0 || group >= index_->capacity || index_->groupSizes.at(group) == 0) return true;
        if (status_[(size_t)group] == UNKNOWN) request(group, VERIFY);
        if (status_[(size_t)group] == NOT_ON_DISK) request(group, AHEAD);
        return isSound(group);
    }), prefetches_.end());
}

void Js5CachedResourceProvider::prefetchAll() {
    if (cache_ == nullptr) return;
    prefetchAll_ = true;
    walking_ = true;
}

void Js5CachedResourceProvider::loop() {
    if (walking_) {
        if (fetchIndex() == nullptr) return;
        walk();
    }
    dropOrphans();
}

void Js5CachedResourceProvider::walk() {
    if (verifyAll_) {
        const auto forEachUsed = [this](const std::function<void(int)>& use) { for (int group = 0; group < index_->capacity; group++) if (index_->groupSizes.at(group) != 0) use(group); };
        if (nextGroup_ == 0 && begun_.empty() && areAllElsewhere && areAllElsewhere()) {
            forEachUsed([this](int group) { if (status_[(size_t)group] == UNKNOWN) setSound(group, ELSEWHERE); });
            verifyAll_ = false;
        } else if (walk(VERIFY)) {
            verifyAll_ = false;
            bool all = true;  // of the others, some are only on their way to the disk
            forEachUsed([&](int group) { all &= status_[(size_t)group] == SOUND || status_[(size_t)group] == ELSEWHERE; });
            if (all && foundAllSound) foundAllSound();
        }
    } else if (prefetchAll_) {
        if (walk(AHEAD)) prefetchAll_ = false;
    } else {
        walking_ = false;
        begun_.clear();
    }
}

// Goes on with the walk as far as the queue takes requests. True at its end.
bool Js5CachedResourceProvider::walk(Purpose purpose) {
    const auto advance = [this, purpose](int group) {
        const auto isDone = [this, purpose, group] {
            return purpose == VERIFY ? status_[(size_t)group] != UNKNOWN : isSound(group);
        };
        if (status_[(size_t)group] == UNKNOWN && isElsewhere && isElsewhere(group)) setSound(group, ELSEWHERE);
        if (!isDone()) request(group, purpose);
        return isDone();
    };
    begun_.erase(std::remove_if(begun_.begin(), begun_.end(), advance), begun_.end());
    for (; nextGroup_ < index_->capacity; nextGroup_++) {
        if (index_->groupSizes.at(nextGroup_) == 0) continue;
        if (purpose == VERIFY ? cacheQueue_->size() >= MAX_DISK_REQUESTS : netQueue_->isPrefetchRequestQueueFull()) return false;
        if (!advance(nextGroup_)) begun_.push_back(nextGroup_);
    }
    if (!begun_.empty()) return false;
    nextGroup_ = 0;
    return true;
}

// Once a second, forgets what has come and wasn't taken since the time before.
void Js5CachedResourceProvider::dropOrphans() {
    const int64_t now = MonotonicClock::currentTimeMillis();
    if (orphanCheckTime_ > now) return;
    for (auto it = requests_.begin(); it != requests_.end();) {
        Js5Request& request = *it->second;
        if (!request.incomplete && request.orphan) {
            if (!request.urgent) throw Error();
            it = requests_.erase(it);
            continue;
        }
        if (!request.incomplete) request.orphan = true;
        ++it;
    }
    orphanCheckTime_ = now + 1000;
}

} // namespace rt4
