// rt4/Js5CachedResourceProvider.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Js5CachedResourceProvider ---------------------------------------------

jvm::Ref<jext::java_util_zip_CRC32> Js5CachedResourceProvider::crc32;

// client!bg.<init> (ILclient!ge;Lclient!ge;Lclient!jb;Lclient!k;IIZ)V
Js5CachedResourceProvider::Js5CachedResourceProvider(jint archive, jvm::Ref<Cache> cache, jvm::Ref<Cache> masterCache, jvm::Ref<Js5NetQueue> netQueue, jvm::Ref<Js5CacheQueue> cacheQueue, jint expectedChecksum, jint expectedVersion, jboolean discardOrphans) {
    this->requests = jvm::jnew<HashTable>(16);  // field initializer
    this->prefetchQueue = jvm::jnew<LinkedList>();  // field initializer
    this->archive = archive;
    this->cache = cache;
    if (this->cache == nullptr) {
        this->verifyAll = false;
    } else {
        this->verifyAll = true;
        this->groupQueue = jvm::jnew<LinkedList>();
    }
    this->cacheQueue = cacheQueue;
    this->expectedChecksum = expectedChecksum;
    this->discardOrphans = discardOrphans;
    this->masterCache = masterCache;
    this->netQueue = netQueue;
    this->expectedVersion = expectedVersion;
    if (this->masterCache != nullptr) {
        this->indexRequest = this->cacheQueue->readSynchronous(this->masterCache, this->archive);
    }
}

Js5CachedResourceProvider::~Js5CachedResourceProvider() {
}

// client!bg.a (II)V
void Js5CachedResourceProvider::prefetchGroup(jint group) {
    if (this->cache == nullptr) {
        return;
    }
    jvm::Ref<Node> node;
    for (node = this->prefetchQueue->head(); node != nullptr; node = this->prefetchQueue->next()) {
        if (node->key == (jlong)group) {
            return;
        }
    }
    node = jvm::jnew<Node>();
    node->key = (jlong)group;
    this->prefetchQueue->addTail(node);
}

// client!bg.b (I)Lclient!ii;
jvm::Ref<Js5Index> Js5CachedResourceProvider::fetchIndex() {
    if (this->index != nullptr) {
        return this->index;
    }
    if (this->indexRequest == nullptr) {
        if (this->netQueue->isUrgentRequestQueueFull()) {
            return nullptr;
        }
        this->indexRequest = this->netQueue->read(255, (jbyte)0, this->archive, true);
    }
    if (this->indexRequest->incomplete) {
        return nullptr;
    }
    jvm::JArray<jbyte> data = this->indexRequest->getData();
    if (jvm::instanceOf<Js5CacheRequest>(this->indexRequest)) {
        try {
            if (data == nullptr) {
                throw jvm::RuntimeException();
            }
            this->index = jvm::jnew<Js5Index>(data, this->expectedChecksum);
            if (this->expectedVersion != this->index->version) {
                throw jvm::RuntimeException();
            }
        } catch (const jvm::RuntimeException&) {
            this->index = nullptr;
            if (this->netQueue->isUrgentRequestQueueFull()) {
                this->indexRequest = nullptr;
            } else {
                this->indexRequest = this->netQueue->read(255, (jbyte)0, this->archive, true);
            }
            return nullptr;
        }
    } else {
        try {
            if (data == nullptr) {
                throw jvm::RuntimeException();
            }
            this->index = jvm::jnew<Js5Index>(data, this->expectedChecksum);
        } catch (const jvm::RuntimeException&) {
            this->netQueue->rekey();
            this->index = nullptr;
            if (this->netQueue->isUrgentRequestQueueFull()) {
                this->indexRequest = nullptr;
            } else {
                this->indexRequest = this->netQueue->read(255, (jbyte)0, this->archive, true);
            }
            return nullptr;
        }
        if (this->masterCache != nullptr) {
            this->cacheQueue->write(this->masterCache, data, this->archive);
        }
    }
    if (this->cache != nullptr) {
        this->groupStatus = jvm::JArray<jbyte>(this->index->capacity);
        this->verifiedGroups = 0;
    }
    this->indexRequest = nullptr;
    return this->index;
}

// client!bg.a (Z)V
void Js5CachedResourceProvider::prefetchAll() {
    if (this->cache != nullptr) {
        this->prefetchAll_ = true;
        if (this->groupQueue == nullptr) {
            this->groupQueue = jvm::jnew<LinkedList>();
        }
    }
}

// client!bg.c (I)I
jint Js5CachedResourceProvider::getVerifiedGroups() {
    return this->verifiedGroups;
}

// client!bg.d (I)I
jint Js5CachedResourceProvider::getTotalVerifiedGroups() {
    if (this->index == nullptr) {
        return 0;
    } else if (this->verifyAll) {
        jvm::Ref<Node> node = this->groupQueue->head();
        return node == nullptr ? 0 : (jint)node->key;
    } else {
        return this->index->size;
    }
}

// client!bg.c (Z)V
void Js5CachedResourceProvider::loop() {
    if (this->groupQueue != nullptr) {
        if (this->fetchIndex() == nullptr) {
            return;
        }
        jboolean complete = false;
        jvm::Ref<Node> node;
        jint groupId = 0;
        if (this->verifyAll) {
            complete = true;
            for (node = this->groupQueue->head(); node != nullptr; node = this->groupQueue->next()) {
                groupId = (jint)node->key;
                if (this->groupStatus[groupId] == 0) {
                    this->fetchGroupInner(1, groupId);
                }
                if (this->groupStatus[groupId] == 0) {
                    complete = false;
                } else {
                    node->unlink();
                }
            }
            while (this->index->groupSizes.length() > this->group) {
                if (this->index->groupSizes[this->group] == 0) {
                    this->group++;
                } else {
                    if (this->cacheQueue->size >= 250) {
                        complete = false;
                        break;
                    }
                    if (this->groupStatus[this->group] == 0) {
                        this->fetchGroupInner(1, this->group);
                    }
                    if (this->groupStatus[this->group] == 0) {
                        complete = false;
                        node = jvm::jnew<Node>();
                        node->key = (jlong)this->group;
                        this->groupQueue->addTail(node);
                    }
                    this->group++;
                }
            }
            if (complete) {
                this->verifyAll = false;
                this->group = 0;
            }
        } else if (this->prefetchAll_) {
            complete = true;
            for (node = this->groupQueue->head(); node != nullptr; node = this->groupQueue->next()) {
                groupId = (jint)node->key;
                if (this->groupStatus[groupId] != 1) {
                    this->fetchGroupInner(2, groupId);
                }
                if (this->groupStatus[groupId] == 1) {
                    node->unlink();
                } else {
                    complete = false;
                }
            }
            while (this->index->groupSizes.length() > this->group) {
                if (this->index->groupSizes[this->group] == 0) {
                    this->group++;
                } else {
                    if (this->netQueue->isPrefetchRequestQueueFull()) {
                        complete = false;
                        break;
                    }
                    if (this->groupStatus[this->group] != 1) {
                        this->fetchGroupInner(2, this->group);
                    }
                    if (this->groupStatus[this->group] != 1) {
                        node = jvm::jnew<Node>();
                        node->key = (jlong)this->group;
                        this->groupQueue->addTail(node);
                        complete = false;
                    }
                    this->group++;
                }
            }
            if (complete) {
                this->group = 0;
                this->prefetchAll_ = false;
            }
        } else {
            this->groupQueue = nullptr;
        }
    }
    if (!this->discardOrphans || (this->orphanCheckTime > MonotonicClock::currentTimeMillis())) {
        return;
    }
    for (jvm::Ref<Js5Request> request = jvm::jcast<Js5Request>(this->requests->head()); request != nullptr; request = jvm::jcast<Js5Request>(this->requests->next())) {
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
    this->orphanCheckTime = MonotonicClock::currentTimeMillis() + INT64_C(1000);
}

// client!bg.b (II)I
jint Js5CachedResourceProvider::getPercentageComplete(jint group) {
    jvm::Ref<Js5Request> request = jvm::jcast<Js5Request>(this->requests->get((jlong)group));
    return request == nullptr ? 0 : request->getPercentageComplete();
}

// client!bg.b (B)I
jint Js5CachedResourceProvider::getIndexSize() {
    return this->index == nullptr ? 0 : this->index->size;
}

// client!bg.a (III)Lclient!il;
jvm::Ref<Js5Request> Js5CachedResourceProvider::fetchGroupInner(jint mode, jint group) {
    RT4_NOT_PORTED("Js5CachedResourceProvider.fetchGroupInner(int, int)");
    /* Java:
    {
        Js5Request request = (Js5Request) this.requests.get(group);
        if (request != null && mode == 0 && !request.urgent && request.incomplete) {
            request.unlink();
            request = null;
        }
        if (request == null) {
            if (mode == 0) {
                if (this.cache == null || this.groupStatus[group] == -1) {
                    if (this.netQueue.isUrgentRequestQueueFull()) {
                        return null;
                    }
                    request = this.netQueue.read(this.archive, (byte) 2, group, true);
                } else {
                    request = this.cacheQueue.readSynchronous(this.cache, group);
                }
            } else if (mode == 1) {
                if (this.cache == null) {
                    throw new RuntimeException();
                }
                request = this.cacheQueue.read(group, this.cache);
            } else if (mode == 2) {
                if (this.cache == null) {
                    throw new RuntimeException();
                }
                if (this.groupStatus[group] != -1) {
                    throw new RuntimeException();
                }
                if (this.netQueue.isPrefetchRequestQueueFull()) {
                    return null;
                }
                request = this.netQueue.read(this.archive, (byte) 2, group, false);
            } else {
                throw new RuntimeException();
            }
            this.requests.put(request, group);
        }
        if (request.incomplete) {
            return null;
        }
        byte[] data = request.getData();
        int crcValue;
        Js5NetRequest retryRequest;
        if (!(request instanceof Js5CacheRequest)) {
            try {
                if (data == null || data.length <= 2) {
                    throw new RuntimeException();
                }
                crc32.reset();
                crc32.update(data, 0, data.length - 2);
                crcValue = (int) crc32.getValue();
                if (this.index.groupChecksums[group] != crcValue) {
                    throw new RuntimeException();
                }
                this.netQueue.errors = 0;
                this.netQueue.response = 0;
            } catch (RuntimeException ex) {
                this.netQueue.rekey();
                request.unlink();
                if (request.urgent && !this.netQueue.isUrgentRequestQueueFull()) {
                    retryRequest = this.netQueue.read(this.archive, (byte) 2, group, true);
                    this.requests.put(retryRequest, group);
                }
                return null;
            }
            data[data.length - 2] = (byte) (this.index.groupVersions[group] >>> 8);
            data[data.length - 1] = (byte) this.index.groupVersions[group];
            if (this.cache != null) {
                this.cacheQueue.write(this.cache, data, group);
                if (this.groupStatus[group] != 1) {
                    this.verifiedGroups++;
                    this.groupStatus[group] = 1;
                }
            }
            if (!request.urgent) {
                request.unlink();
            }
            return request;
        }
        try {
            if (data == null || data.length <= 2) {
                throw new RuntimeException();
            }
            crc32.reset();
            crc32.update(data, 0, data.length - 2);
            crcValue = (int) crc32.getValue();
            if (this.index.groupChecksums[group] != crcValue) {
                throw new RuntimeException();
            }
            int version = ((data[data.length - 2] & 0xFF) << 8) + (data[data.length - 1] & 0xFF);
            if (version != (this.index.groupVersions[group] & 0xFFFF)) {
                throw new RuntimeException();
            }
            if (this.groupStatus[group] != 1) {
                if (this.groupStatus[group] != 0) {
                }
                this.verifiedGroups++;
                this.groupStatus[group] = 1;
            }
            if (!request.urgent) {
                request.unlink();
            }
            return request;
        } catch (Exception ex) {
            this.groupStatus[group] = -1;
            request.unlink();
            if (request.urgent && !this.netQueue.isUrgentRequestQueueFull()) {
                retryRequest = this.netQueue.read(this.archive, (byte) 2, group, true);
                this.requests.put(retryRequest, group);
            }
            return null;
        }
    }
    */
}

// client!bg.e (I)V
void Js5CachedResourceProvider::processPrefetchQueue() {
    if ((this->groupQueue == nullptr) || (this->fetchIndex() == nullptr)) {
        return;
    }
    for (jvm::Ref<Node> node = this->prefetchQueue->head(); node != nullptr; node = this->prefetchQueue->next()) {
        jint groupId = (jint)node->key;
        if ((groupId < 0) || (this->index->capacity <= groupId) || (this->index->groupSizes[groupId] == 0)) {
            node->unlink();
        } else {
            if (this->groupStatus[groupId] == 0) {
                this->fetchGroupInner(1, groupId);
            }
            if (this->groupStatus[groupId] == -1) {
                this->fetchGroupInner(2, groupId);
            }
            if (this->groupStatus[groupId] == 1) {
                node->unlink();
            }
        }
    }
}

// client!bg.f (I)I
jint Js5CachedResourceProvider::getIndexPercentageComplete() {
    if (this->fetchIndex() == nullptr) {
        return this->indexRequest == nullptr ? 0 : this->indexRequest->getPercentageComplete();
    } else {
        return 100;
    }
}

// client!bg.c (II)[B
jvm::JArray<jbyte> Js5CachedResourceProvider::fetchGroup(jint group) {
    jvm::Ref<Js5Request> request = this->fetchGroupInner(0, group);
    if (request == nullptr) {
        return nullptr;
    } else {
        jvm::JArray<jbyte> data = request->getData();
        request->unlink();
        return data;
    }
}

// static initializers, in Java's textual order
void Js5CachedResourceProvider::clinit() {
    RT4_NOT_PORTED("Js5CachedResourceProvider.<clinit>");
    /* Java (remaining static initializers):
    crc32 = new CRC32();
    */
}


} // namespace rt4
