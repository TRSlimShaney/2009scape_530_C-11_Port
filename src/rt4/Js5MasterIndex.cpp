// rt4/Js5MasterIndex.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Js5MasterIndex --------------------------------------------------------

// client!al.<init> (Lclient!jb;Lclient!k;)V
Js5MasterIndex::Js5MasterIndex(jvm::Ref<Js5NetQueue> netQueue, jvm::Ref<Js5CacheQueue> cacheQueue) {
    this->cacheQueue = cacheQueue;
    this->netQueue = netQueue;
    if (!this->netQueue->isUrgentRequestQueueFull()) {
        this->request = this->netQueue->read(255, (jbyte)0, 255, true);
    }
}

Js5MasterIndex::~Js5MasterIndex() {
}

// client!al.b (I)Z
jboolean Js5MasterIndex::isReady() {
    if (this->buffer != nullptr) {
        return true;
    }
    if (this->request == nullptr) {
        if (this->netQueue->isUrgentRequestQueueFull()) {
            return false;
        }
        this->request = this->netQueue->read(255, (jbyte)0, 255, true);
    }
    if (this->request->incomplete) {
        return false;
    } else {
        this->buffer = jvm::jnew<Buffer>(this->request->getData());
        this->resourceProviders = jvm::JArray<jvm::Ref<Js5CachedResourceProvider> >((this->buffer->data.length() - 5) / 8);
        return true;
    }
}

// client!al.a (B)V
void Js5MasterIndex::processResourceProviders() {
    if (this->resourceProviders == nullptr) {
        return;
    }
    jint i = 0;
    for (i = 0; i < this->resourceProviders.length(); i++) {
        if (this->resourceProviders[i] != nullptr) {
            this->resourceProviders[i]->processPrefetchQueue();
        }
    }
    for (i = 0; i < this->resourceProviders.length(); i++) {
        if (this->resourceProviders[i] != nullptr) {
            this->resourceProviders[i]->loop();
        }
    }
}

// client!al.a (IILclient!ge;Lclient!ge;)Lclient!bg;
jvm::Ref<Js5CachedResourceProvider> Js5MasterIndex::getResourceProvider(jint archive, jvm::Ref<Cache> cache, jvm::Ref<Cache> masterCache) {
    return this->createResourceProvider(masterCache, archive, cache);
}

// client!al.a (Lclient!ge;IIZLclient!ge;)Lclient!bg;
jvm::Ref<Js5CachedResourceProvider> Js5MasterIndex::createResourceProvider(jvm::Ref<Cache> masterCache, jint archive, jvm::Ref<Cache> cache) {
    if (this->buffer == nullptr) {
        throw jvm::RuntimeException();
    }
    this->buffer->offset = archive * 8 + 5;
    if (this->buffer->data.length() <= this->buffer->offset) {
        throw jvm::RuntimeException();
    } else if (this->resourceProviders[archive] == nullptr) {
        jint expectedChecksum = this->buffer->g4();
        jint expectedVersion = this->buffer->g4();
        jvm::Ref<Js5CachedResourceProvider> provider = jvm::jnew<Js5CachedResourceProvider>(archive, masterCache, cache, this->netQueue, this->cacheQueue, expectedChecksum, expectedVersion, true);
        this->resourceProviders[archive] = provider;
        return provider;
    } else {
        return this->resourceProviders[archive];
    }
}


} // namespace rt4
