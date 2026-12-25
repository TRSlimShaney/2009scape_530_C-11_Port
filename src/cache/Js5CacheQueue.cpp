#include "cache/Js5CacheQueue.h"

#include "cache/Cache.h"
#include "cache/Js5CacheRequest.h"
#include "cache/Js5Request.h"
#include "client/GameShell.h"
#include "core/SecondaryLinkedList.h"
#include "core/SecondaryNode.h"
#include "core/ThreadUtils.h"
#include "core/TracingException.h"
#include "net/PrivilegedRequest.h"
#include "net/SignLink.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Js5CacheQueue::Js5CacheQueue() {
    jvm::CtorGuard ctorGuard_(this);  // `this` escapes during construction
    queue = jnew<SecondaryLinkedList>();
    Ref<PrivilegedRequest> request = GameShell::signLink->startThread(5, Ref<jext::java_lang_Runnable>(this));
    while (request->status == 0) {
        ThreadUtils::sleep(INT64_C(10));
    }
    if (request->status == 2) {
        throw jvm::RuntimeException();
    }
    thread = jcast<jext::java_lang_Thread>(request->result);
}

Js5CacheQueue::~Js5CacheQueue() = default;

void Js5CacheQueue::enqueue(Ref<Js5CacheRequest> request) {
    {
        JSYNCHRONIZED(jvm::monitorOf(queue));
        queue->addTail(request);
        size++;
        jvm::monitorOf(queue).notifyAll();
    }
}

void Js5CacheQueue::quit() {
    stop = true;
    {
        JSYNCHRONIZED(jvm::monitorOf(queue));
        jvm::monitorOf(queue).notifyAll();
    }
    try {
        thread->join();
    } catch (const jvm::InterruptedException&) {
    }
    thread = nullptr;
}

Ref<Js5CacheRequest> Js5CacheQueue::write(Ref<Cache> cache, JArray<int8_t> data, int group) {
    Ref<Js5CacheRequest> request = jnew<Js5CacheRequest>();
    request->data = data;
    request->urgent = false;
    request->secondaryKey = (int64_t)group;
    request->cache = cache;
    request->type = 2;
    enqueue(request);
    return request;
}

Ref<Js5CacheRequest> Js5CacheQueue::read(int group, Ref<Cache> cache) {
    Ref<Js5CacheRequest> request = jnew<Js5CacheRequest>();
    request->cache = cache;
    request->type = 3;
    request->urgent = false;
    request->secondaryKey = (int64_t)group;
    enqueue(request);
    return request;
}

Ref<Js5CacheRequest> Js5CacheQueue::readSynchronous(Ref<Cache> cache, int group) {
    Ref<Js5CacheRequest> request = jnew<Js5CacheRequest>();
    request->type = 1;
    {
        JSYNCHRONIZED(jvm::monitorOf(queue));
        Ref<Js5CacheRequest> queued = jcast<Js5CacheRequest>(queue->head());
        while (true) {
            if (queued == nullptr) {
                break;
            }
            if (queued->secondaryKey == (int64_t)group && queued->cache == cache && queued->type == 2) {
                request->data = queued->data;
                request->incomplete = false;
                return request;
            }
            queued = jcast<Js5CacheRequest>(queue->next());
        }
    }
    request->data = cache->read(group);
    request->incomplete = false;
    request->urgent = true;
    return request;
}

void Js5CacheQueue::run() {
    while (!stop) {
        Ref<Js5CacheRequest> request;
        {
            JSYNCHRONIZED(jvm::monitorOf(queue));
            request = jcast<Js5CacheRequest>(queue->removeHead());
            if (request == nullptr) {
                try {
                    jvm::monitorOf(queue).wait();
                } catch (const jvm::InterruptedException&) {
                }
                continue;
            }
            size--;
        }
        try {
            if (request->type == 2) {
                request->cache->write((int)request->secondaryKey, request->data.length(), request->data);
            } else if (request->type == 3) {
                request->data = request->cache->read((int)request->secondaryKey);
            }
        } catch (const jvm::Exception& ex) {
            TracingException::report(nullptr, ex);
        }
        request->incomplete = false;
    }
}

} // namespace rt4
