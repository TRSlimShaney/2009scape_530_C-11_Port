#include "cache/Js5MasterIndex.h"

#include "cache/Cache.h"
#include "cache/Js5CachedResourceProvider.h"
#include "cache/Js5CacheQueue.h"
#include "cache/Js5NetQueue.h"
#include "cache/Js5NetRequest.h"
#include "cache/Js5Request.h"
#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Js5MasterIndex::Js5MasterIndex(Ref<Js5NetQueue> netQueue, Ref<Js5CacheQueue> cacheQueue) {
    this->cacheQueue = cacheQueue;
    this->netQueue = netQueue;
    if (!this->netQueue->isUrgentRequestQueueFull()) {
        request = this->netQueue->read(255, (int8_t)0, 255, true);
    }
}

Js5MasterIndex::~Js5MasterIndex() = default;

bool Js5MasterIndex::isReady() {
    if (buffer != nullptr) {
        return true;
    }
    if (request == nullptr) {
        if (netQueue->isUrgentRequestQueueFull()) {
            return false;
        }
        request = netQueue->read(255, (int8_t)0, 255, true);
    }
    if (request->incomplete) {
        return false;
    } else {
        buffer = jnew<Buffer>(request->getData());
        resourceProviders = JArray<Ref<Js5CachedResourceProvider>>((buffer->data.length() - 5) / 8);
        return true;
    }
}

void Js5MasterIndex::processResourceProviders() {
    if (resourceProviders == nullptr) {
        return;
    }
    int i = 0;
    for (i = 0; i < resourceProviders.length(); i++) {
        if (resourceProviders[i] != nullptr) {
            resourceProviders[i]->processPrefetchQueue();
        }
    }
    for (i = 0; i < resourceProviders.length(); i++) {
        if (resourceProviders[i] != nullptr) {
            resourceProviders[i]->loop();
        }
    }
}

Ref<Js5CachedResourceProvider> Js5MasterIndex::getResourceProvider(int archive, Ref<Cache> cache, Ref<Cache> masterCache) {
    return createResourceProvider(masterCache, archive, cache);
}

Ref<Js5CachedResourceProvider> Js5MasterIndex::createResourceProvider(Ref<Cache> masterCache, int archive, Ref<Cache> cache) {
    if (buffer == nullptr) {
        throw jvm::RuntimeException();
    }
    buffer->offset = archive * 8 + 5;
    if (buffer->data.length() <= buffer->offset) {
        throw jvm::RuntimeException();
    } else if (resourceProviders[archive] == nullptr) {
        int expectedChecksum = buffer->g4();
        int expectedVersion = buffer->g4();
        Ref<Js5CachedResourceProvider> provider = jnew<Js5CachedResourceProvider>(archive, masterCache, cache, netQueue, cacheQueue, expectedChecksum, expectedVersion, true);
        resourceProviders[archive] = provider;
        return provider;
    } else {
        return resourceProviders[archive];
    }
}

} // namespace rt4
