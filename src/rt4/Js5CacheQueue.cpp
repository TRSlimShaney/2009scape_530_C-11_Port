#include "rt4/Js5CacheQueue.h"

#include "rt4/Cache.h"
#include "rt4/GameShell.h"
#include "rt4/Js5CacheRequest.h"
#include "rt4/Js5Request.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/SecondaryLinkedList.h"
#include "rt4/SecondaryNode.h"
#include "rt4/SignLink.h"
#include "rt4/ThreadUtils.h"
#include "rt4/TracingException.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Js5CacheQueue::Js5CacheQueue() {
    jvm::CtorGuard ctorGuard_(this);  // `this` escapes during construction
    queue = jvm::jnew<SecondaryLinkedList>();
    jvm::Ref<PrivilegedRequest> request = GameShell::signLink->startThread(5, jvm::Ref<jext::java_lang_Runnable>(this));
    while (request->status == 0) {
        ThreadUtils::sleep(INT64_C(10));
    }
    if (request->status == 2) {
        throw jvm::RuntimeException();
    }
    thread = jvm::jcast<jext::java_lang_Thread>(request->result);
}

Js5CacheQueue::~Js5CacheQueue() {
}

void Js5CacheQueue::enqueue(jvm::Ref<Js5CacheRequest> request) {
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

jvm::Ref<Js5CacheRequest> Js5CacheQueue::write(jvm::Ref<Cache> cache, jvm::JArray<int8_t> data, int group) {
    jvm::Ref<Js5CacheRequest> request = jvm::jnew<Js5CacheRequest>();
    request->data = data;
    request->urgent = false;
    request->secondaryKey = (int64_t)group;
    request->cache = cache;
    request->type = 2;
    enqueue(request);
    return request;
}

jvm::Ref<Js5CacheRequest> Js5CacheQueue::read(int group, jvm::Ref<Cache> cache) {
    jvm::Ref<Js5CacheRequest> request = jvm::jnew<Js5CacheRequest>();
    request->cache = cache;
    request->type = 3;
    request->urgent = false;
    request->secondaryKey = (int64_t)group;
    enqueue(request);
    return request;
}

jvm::Ref<Js5CacheRequest> Js5CacheQueue::readSynchronous(jvm::Ref<Cache> cache, int group) {
    jvm::Ref<Js5CacheRequest> request = jvm::jnew<Js5CacheRequest>();
    request->type = 1;
    {
        JSYNCHRONIZED(jvm::monitorOf(queue));
        jvm::Ref<Js5CacheRequest> queued = jvm::jcast<Js5CacheRequest>(queue->head());
        while (true) {
            if (queued == nullptr) {
                break;
            }
            if (queued->secondaryKey == (int64_t)group && queued->cache == cache && queued->type == 2) {
                request->data = queued->data;
                request->incomplete = false;
                return request;
            }
            queued = jvm::jcast<Js5CacheRequest>(queue->next());
        }
    }
    request->data = cache->read(group);
    request->incomplete = false;
    request->urgent = true;
    return request;
}

void Js5CacheQueue::run() {
    while (!stop) {
        jvm::Ref<Js5CacheRequest> request;
        {
            JSYNCHRONIZED(jvm::monitorOf(queue));
            request = jvm::jcast<Js5CacheRequest>(queue->removeHead());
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
