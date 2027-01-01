#include "cache/Js5MasterIndex.h"

#include "core/Errors.h"
#include "cache/Cache.h"
#include "cache/Js5CacheQueue.h"
#include "cache/Js5CachedResourceProvider.h"
#include "cache/Js5Index.h"
#include "cache/Js5NetQueue.h"
#include "cache/Js5NetRequest.h"
#include "core/Buffer.h"
#include "core/Object.h"

namespace rt4 {

namespace {
const int START = 5;  // how the list is packed and its length, as before any group
const int ENTRY = 8;
}

Js5MasterIndex::Js5MasterIndex(Borrowed<Js5NetQueue> netQueue, Borrowed<Js5CacheQueue> cacheQueue)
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
    use(request_->getData());
    return true;
}

void Js5MasterIndex::use(const Array<int8_t>& list) {
    buffer_ = makeOwned<Buffer>(list);
    providers_.resize((size_t)((list.length() - START) / ENTRY));
}

bool Js5MasterIndex::makeFrom(Cache& masterCache, int archives) {
    Buffer list(START + archives * ENTRY);
    list.offset = START;
    try {
        for (int i = 0; i < archives; i++) {
            const Array<int8_t> data = masterCache.read(i);
            if (data == nullptr) return false;
            const int checksum = Buffer::crc32(data, data.length());
            list.p4(checksum);
            list.p4(Js5Index(data, checksum).version);
        }
    } catch (const Error&) {
        return false;
    }
    use(list.data);
    return true;
}

Js5CachedResourceProvider& Js5MasterIndex::getResourceProvider(int archive, Borrowed<Cache> cache, Borrowed<Cache> masterCache) {
    if (buffer_ == nullptr || archive < 0 || (size_t)archive >= providers_.size()) throw Error();
    Owned<Js5CachedResourceProvider>& provider = providers_[(size_t)archive];
    if (provider == nullptr) {
        buffer_->offset = START + archive * ENTRY;
        const int checksum = buffer_->g4();
        const int version = buffer_->g4();
        provider = makeOwned<Js5CachedResourceProvider>(archive, cache, masterCache, netQueue_, cacheQueue_, checksum, version);
    }
    return *provider;
}

void Js5MasterIndex::processResourceProviders() {
    for (const Owned<Js5CachedResourceProvider>& provider : providers_) {
        if (provider != nullptr) provider->processPrefetchQueue();
    }
    for (const Owned<Js5CachedResourceProvider>& provider : providers_) {
        if (provider != nullptr) provider->loop();
    }
}

} // namespace rt4
