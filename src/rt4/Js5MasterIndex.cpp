#include "rt4/Js5MasterIndex.h"

#include "rt4/Buffer.h"
#include "rt4/Cache.h"
#include "rt4/Js5CacheQueue.h"
#include "rt4/Js5CachedResourceProvider.h"
#include "rt4/Js5NetQueue.h"
#include "rt4/Js5NetRequest.h"
#include "rt4/Js5Request.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Js5MasterIndex::Js5MasterIndex(jvm::Ref<Js5NetQueue> netQueue, jvm::Ref<Js5CacheQueue> cacheQueue) {
    this->cacheQueue = cacheQueue;
    this->netQueue = netQueue;
    if (!this->netQueue->isUrgentRequestQueueFull()) {
        request = this->netQueue->read(255, (int8_t)0, 255, true);
    }
}

Js5MasterIndex::~Js5MasterIndex() {
}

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
        buffer = jvm::jnew<Buffer>(request->getData());
        resourceProviders = jvm::JArray<jvm::Ref<Js5CachedResourceProvider> >((buffer->data.length() - 5) / 8);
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

jvm::Ref<Js5CachedResourceProvider> Js5MasterIndex::getResourceProvider(int archive, jvm::Ref<Cache> cache, jvm::Ref<Cache> masterCache) {
    return createResourceProvider(masterCache, archive, cache);
}

jvm::Ref<Js5CachedResourceProvider> Js5MasterIndex::createResourceProvider(jvm::Ref<Cache> masterCache, int archive, jvm::Ref<Cache> cache) {
    if (buffer == nullptr) {
        throw jvm::RuntimeException();
    }
    buffer->offset = archive * 8 + 5;
    if (buffer->data.length() <= buffer->offset) {
        throw jvm::RuntimeException();
    } else if (resourceProviders[archive] == nullptr) {
        int expectedChecksum = buffer->g4();
        int expectedVersion = buffer->g4();
        jvm::Ref<Js5CachedResourceProvider> provider = jvm::jnew<Js5CachedResourceProvider>(archive, masterCache, cache, netQueue, cacheQueue, expectedChecksum, expectedVersion, true);
        resourceProviders[archive] = provider;
        return provider;
    } else {
        return resourceProviders[archive];
    }
}

} // namespace rt4
