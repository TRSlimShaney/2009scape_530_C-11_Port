#include "rt4/Js5CachedResourceProvider.h"

#include "rt4/Cache.h"
#include "rt4/HashTable.h"
#include "rt4/Js5CacheQueue.h"
#include "rt4/Js5CacheRequest.h"
#include "rt4/Js5Index.h"
#include "rt4/Js5NetQueue.h"
#include "rt4/Js5NetRequest.h"
#include "rt4/Js5Request.h"
#include "rt4/Js5ResourceProvider.h"
#include "rt4/LinkedList.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<jext::java_util_zip_CRC32> Js5CachedResourceProvider::crc32;

Js5CachedResourceProvider::Js5CachedResourceProvider(int archive, jvm::Ref<Cache> cache, jvm::Ref<Cache> masterCache, jvm::Ref<Js5NetQueue> netQueue, jvm::Ref<Js5CacheQueue> cacheQueue, int expectedChecksum, int expectedVersion, bool discardOrphans) {
    requests = jvm::jnew<HashTable>(16);
    prefetchQueue = jvm::jnew<LinkedList>();
    this->archive = archive;
    this->cache = cache;
    if (this->cache == nullptr) {
        verifyAll = false;
    } else {
        verifyAll = true;
        groupQueue = jvm::jnew<LinkedList>();
    }
    this->cacheQueue = cacheQueue;
    this->expectedChecksum = expectedChecksum;
    this->discardOrphans = discardOrphans;
    this->masterCache = masterCache;
    this->netQueue = netQueue;
    this->expectedVersion = expectedVersion;
    if (this->masterCache != nullptr) {
        indexRequest = this->cacheQueue->readSynchronous(this->masterCache, this->archive);
    }
}

Js5CachedResourceProvider::~Js5CachedResourceProvider() {
}

void Js5CachedResourceProvider::prefetchGroup(int group) {
    if (cache == nullptr) {
        return;
    }
    jvm::Ref<Node> node;
    for (node = prefetchQueue->head(); node != nullptr; node = prefetchQueue->next()) {
        if (node->key == (int64_t)group) {
            return;
        }
    }
    node = jvm::jnew<Node>();
    node->key = (int64_t)group;
    prefetchQueue->addTail(node);
}

jvm::Ref<Js5Index> Js5CachedResourceProvider::fetchIndex() {
    if (index != nullptr) {
        return index;
    }
    if (indexRequest == nullptr) {
        if (netQueue->isUrgentRequestQueueFull()) {
            return nullptr;
        }
        indexRequest = netQueue->read(255, (int8_t)0, archive, true);
    }
    if (indexRequest->incomplete) {
        return nullptr;
    }
    jvm::JArray<int8_t> data = indexRequest->getData();
    if (jvm::instanceOf<Js5CacheRequest>(indexRequest)) {
        try {
            if (data == nullptr) {
                throw jvm::RuntimeException();
            }
            index = jvm::jnew<Js5Index>(data, expectedChecksum);
            if (expectedVersion != index->version) {
                throw jvm::RuntimeException();
            }
        } catch (const jvm::RuntimeException&) {
            index = nullptr;
            if (netQueue->isUrgentRequestQueueFull()) {
                indexRequest = nullptr;
            } else {
                indexRequest = netQueue->read(255, (int8_t)0, archive, true);
            }
            return nullptr;
        }
    } else {
        try {
            if (data == nullptr) {
                throw jvm::RuntimeException();
            }
            index = jvm::jnew<Js5Index>(data, expectedChecksum);
        } catch (const jvm::RuntimeException&) {
            netQueue->rekey();
            index = nullptr;
            if (netQueue->isUrgentRequestQueueFull()) {
                indexRequest = nullptr;
            } else {
                indexRequest = netQueue->read(255, (int8_t)0, archive, true);
            }
            return nullptr;
        }
        if (masterCache != nullptr) {
            cacheQueue->write(masterCache, data, archive);
        }
    }
    if (cache != nullptr) {
        groupStatus = jvm::JArray<int8_t>(index->capacity);
        verifiedGroups = 0;
    }
    indexRequest = nullptr;
    return index;
}

void Js5CachedResourceProvider::prefetchAll() {
    if (cache != nullptr) {
        prefetchAll_ = true;
        if (groupQueue == nullptr) {
            groupQueue = jvm::jnew<LinkedList>();
        }
    }
}

int Js5CachedResourceProvider::getVerifiedGroups() {
    return verifiedGroups;
}

int Js5CachedResourceProvider::getTotalVerifiedGroups() {
    if (index == nullptr) {
        return 0;
    } else if (verifyAll) {
        jvm::Ref<Node> node = groupQueue->head();
        return node == nullptr ? 0 : (int)node->key;
    } else {
        return index->size;
    }
}

void Js5CachedResourceProvider::loop() {
    if (groupQueue != nullptr) {
        if (fetchIndex() == nullptr) {
            return;
        }
        bool complete = false;
        jvm::Ref<Node> node;
        int groupId = 0;
        if (verifyAll) {
            complete = true;
            for (node = groupQueue->head(); node != nullptr; node = groupQueue->next()) {
                groupId = (int)node->key;
                if (groupStatus[groupId] == 0) {
                    fetchGroupInner(1, groupId);
                }
                if (groupStatus[groupId] == 0) {
                    complete = false;
                } else {
                    node->unlink();
                }
            }
            while (index->groupSizes.length() > group) {
                if (index->groupSizes[group] == 0) {
                    group++;
                } else {
                    if (cacheQueue->size >= 250) {
                        complete = false;
                        break;
                    }
                    if (groupStatus[group] == 0) {
                        fetchGroupInner(1, group);
                    }
                    if (groupStatus[group] == 0) {
                        complete = false;
                        node = jvm::jnew<Node>();
                        node->key = (int64_t)group;
                        groupQueue->addTail(node);
                    }
                    group++;
                }
            }
            if (complete) {
                verifyAll = false;
                group = 0;
            }
        } else if (prefetchAll_) {
            complete = true;
            for (node = groupQueue->head(); node != nullptr; node = groupQueue->next()) {
                groupId = (int)node->key;
                if (groupStatus[groupId] != 1) {
                    fetchGroupInner(2, groupId);
                }
                if (groupStatus[groupId] == 1) {
                    node->unlink();
                } else {
                    complete = false;
                }
            }
            while (index->groupSizes.length() > group) {
                if (index->groupSizes[group] == 0) {
                    group++;
                } else {
                    if (netQueue->isPrefetchRequestQueueFull()) {
                        complete = false;
                        break;
                    }
                    if (groupStatus[group] != 1) {
                        fetchGroupInner(2, group);
                    }
                    if (groupStatus[group] != 1) {
                        node = jvm::jnew<Node>();
                        node->key = (int64_t)group;
                        groupQueue->addTail(node);
                        complete = false;
                    }
                    group++;
                }
            }
            if (complete) {
                group = 0;
                prefetchAll_ = false;
            }
        } else {
            groupQueue = nullptr;
        }
    }
    if (!discardOrphans || (orphanCheckTime > MonotonicClock::currentTimeMillis())) {
        return;
    }
    for (jvm::Ref<Js5Request> request = jvm::jcast<Js5Request>(requests->head()); request != nullptr; request = jvm::jcast<Js5Request>(requests->next())) {
        if (!request->incomplete) {
            if (request->orphan) {
                if (!request->urgent) {
                    throw jvm::RuntimeException();
                }
                request->unlink();
            } else {
                request->orphan = true;
            }
        }
    }
    orphanCheckTime = MonotonicClock::currentTimeMillis() + INT64_C(1000);
}

int Js5CachedResourceProvider::getPercentageComplete(int group) {
    jvm::Ref<Js5Request> request = jvm::jcast<Js5Request>(requests->get((int64_t)group));
    return request == nullptr ? 0 : request->getPercentageComplete();
}

int Js5CachedResourceProvider::getIndexSize() {
    return index == nullptr ? 0 : index->size;
}

jvm::Ref<Js5Request> Js5CachedResourceProvider::fetchGroupInner(int mode, int group) {
    jvm::Ref<Js5Request> request = jvm::jcast<Js5Request>(requests->get((int64_t)group));
    if (request != nullptr && mode == 0 && !request->urgent && request->incomplete) {
        request->unlink();
        request = nullptr;
    }
    if (request == nullptr) {
        if (mode == 0) {
            if ((cache == nullptr) || (groupStatus[group] == -1)) {
                if (netQueue->isUrgentRequestQueueFull()) {
                    return nullptr;
                }
                request = netQueue->read(archive, (int8_t)2, group, true);
            } else {
                request = cacheQueue->readSynchronous(cache, group);
            }
        } else if (mode == 1) {
            if (cache == nullptr) {
                throw jvm::RuntimeException();
            }
            request = cacheQueue->read(group, cache);
        } else if (mode == 2) {
            if (cache == nullptr) {
                throw jvm::RuntimeException();
            }
            if (groupStatus[group] != -1) {
                throw jvm::RuntimeException();
            }
            if (netQueue->isPrefetchRequestQueueFull()) {
                return nullptr;
            }
            request = netQueue->read(archive, (int8_t)2, group, false);
        } else {
            throw jvm::RuntimeException();
        }
        requests->put(request, (int64_t)group);
    }
    if (request->incomplete) {
        return nullptr;
    }
    jvm::JArray<int8_t> data = request->getData();
    int crcValue = 0;
    jvm::Ref<Js5NetRequest> retryRequest;
    if (!(jvm::instanceOf<Js5CacheRequest>(request))) {
        try {
            if ((data == nullptr) || (data.length() <= 2)) {
                throw jvm::RuntimeException();
            }
            crc32->reset();
            crc32->update(data, 0, data.length() - 2);
            crcValue = (int)crc32->getValue();
            if (index->groupChecksums[group] != crcValue) {
                throw jvm::RuntimeException();
            }
            netQueue->errors = 0;
            netQueue->response = 0;
        } catch (const jvm::RuntimeException&) {
            netQueue->rekey();
            request->unlink();
            if (request->urgent && !netQueue->isUrgentRequestQueueFull()) {
                retryRequest = netQueue->read(archive, (int8_t)2, group, true);
                requests->put(retryRequest, (int64_t)group);
            }
            return nullptr;
        }
        data[data.length() - 2] = (int8_t)(jvm::iushr(index->groupVersions[group], 8));
        data[data.length() - 1] = (int8_t)index->groupVersions[group];
        if (cache != nullptr) {
            cacheQueue->write(cache, data, group);
            if (groupStatus[group] != 1) {
                verifiedGroups++;
                groupStatus[group] = (int8_t)1;
            }
        }
        if (!request->urgent) {
            request->unlink();
        }
        return request;
    }
    try {
        if ((data == nullptr) || (data.length() <= 2)) {
            throw jvm::RuntimeException();
        }
        crc32->reset();
        crc32->update(data, 0, data.length() - 2);
        crcValue = (int)crc32->getValue();
        if (index->groupChecksums[group] != crcValue) {
            throw jvm::RuntimeException();
        }
        int version = ((data[data.length() - 2] & 0xFF) << 8) + (data[data.length() - 1] & 0xFF);
        if (version != (index->groupVersions[group] & 0xFFFF)) {
            throw jvm::RuntimeException();
        }
        if (groupStatus[group] != 1) {
            if (groupStatus[group] != 0) {
            }
            verifiedGroups++;
            groupStatus[group] = (int8_t)1;
        }
        if (!request->urgent) {
            request->unlink();
        }
        return request;
    } catch (const jvm::Exception&) {
        groupStatus[group] = (int8_t)-1;
        request->unlink();
        if (request->urgent && !netQueue->isUrgentRequestQueueFull()) {
            retryRequest = netQueue->read(archive, (int8_t)2, group, true);
            requests->put(retryRequest, (int64_t)group);
        }
        return nullptr;
    }
}

void Js5CachedResourceProvider::processPrefetchQueue() {
    if ((groupQueue == nullptr) || (fetchIndex() == nullptr)) {
        return;
    }
    for (jvm::Ref<Node> node = prefetchQueue->head(); node != nullptr; node = prefetchQueue->next()) {
        int groupId = (int)node->key;
        if ((groupId < 0) || (index->capacity <= groupId) || (index->groupSizes[groupId] == 0)) {
            node->unlink();
        } else {
            if (groupStatus[groupId] == 0) {
                fetchGroupInner(1, groupId);
            }
            if (groupStatus[groupId] == -1) {
                fetchGroupInner(2, groupId);
            }
            if (groupStatus[groupId] == 1) {
                node->unlink();
            }
        }
    }
}

int Js5CachedResourceProvider::getIndexPercentageComplete() {
    if (fetchIndex() == nullptr) {
        return indexRequest == nullptr ? 0 : indexRequest->getPercentageComplete();
    } else {
        return 100;
    }
}

jvm::JArray<int8_t> Js5CachedResourceProvider::fetchGroup(int group) {
    jvm::Ref<Js5Request> request = fetchGroupInner(0, group);
    if (request == nullptr) {
        return nullptr;
    } else {
        jvm::JArray<int8_t> data = request->getData();
        request->unlink();
        return data;
    }
}

// static initializers, in Java's textual order
void Js5CachedResourceProvider::clinit() {
    crc32 = jvm::jnew<jext::java_util_zip_CRC32>();
}

} // namespace rt4
