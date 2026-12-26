#include "cache/Js5MasterIndex.h"

#include "core/Errors.h"
#include "cache/Cache.h"
#include "cache/Js5CacheQueue.h"
#include "cache/Js5CachedResourceProvider.h"
#include "cache/Js5NetQueue.h"
#include "cache/Js5NetRequest.h"
#include "core/Buffer.h"
#include "core/Object.h"

namespace rt4 {

namespace {
const int START = 5;  // how the list is packed and its length, as before any group
const int ENTRY = 8;
}

Js5MasterIndex::Js5MasterIndex(const Ref<Js5NetQueue>& netQueue, const Ref<Js5CacheQueue>& cacheQueue)
    : netQueue_(netQueue), cacheQueue_(cacheQueue) {
    isReady();
}

Js5MasterIndex::~Js5MasterIndex() = default;

bool Js5MasterIndex::isReady() {
    if (buffer_ != nullptr) return true;
    if (request_ == nullptr) {
        if (netQueue_->isUrgentRequestQueueFull()) return false;
        request_ = netQueue_->read(255, 0, 255, true);
    }
    if (request_->incomplete) return false;
    buffer_ = makeRef<Buffer>(request_->getData());
    providers_.resize((size_t)((buffer_->data.length() - START) / ENTRY));
    return true;
}

Ref<Js5CachedResourceProvider> Js5MasterIndex::getResourceProvider(int archive, const Ref<Cache>& cache, const Ref<Cache>& masterCache) {
    if (buffer_ == nullptr || archive < 0 || (size_t)archive >= providers_.size()) throw Error();
    Ref<Js5CachedResourceProvider>& provider = providers_[(size_t)archive];
    if (provider == nullptr) {
        buffer_->offset = START + archive * ENTRY;
        const int checksum = buffer_->g4();
        const int version = buffer_->g4();
        provider = makeRef<Js5CachedResourceProvider>(archive, cache, masterCache, netQueue_, cacheQueue_, checksum, version);
    }
    return provider;
}

void Js5MasterIndex::processResourceProviders() {
    for (const Ref<Js5CachedResourceProvider>& provider : providers_) {
        if (provider != nullptr) provider->processPrefetchQueue();
    }
    for (const Ref<Js5CachedResourceProvider>& provider : providers_) {
        if (provider != nullptr) provider->loop();
    }
}

} // namespace rt4
