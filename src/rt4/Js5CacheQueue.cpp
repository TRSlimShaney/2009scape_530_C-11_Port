// rt4/Js5CacheQueue.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Js5CacheQueue ---------------------------------------------------------

// client!k.<init> ()V
Js5CacheQueue::Js5CacheQueue() {
    jvm::CtorGuard ctorGuard_(this);  // `this` escapes during construction
    this->queue = jvm::jnew<SecondaryLinkedList>();  // field initializer
    jvm::Ref<PrivilegedRequest> request = GameShell::signLink->startThread(5, jvm::Ref<jext::java_lang_Runnable>(this));
    while (request->status == 0) {
        ThreadUtils::sleep(INT64_C(10));
    }
    if (request->status == 2) {
        throw jvm::RuntimeException();
    }
    this->thread = jvm::jcast<jext::java_lang_Thread>(request->result);
}

Js5CacheQueue::~Js5CacheQueue() {
}

// client!k.a (Lclient!c;I)V
void Js5CacheQueue::enqueue(jvm::Ref<Js5CacheRequest> request) {
    {
        JSYNCHRONIZED(jvm::monitorOf(this->queue));
        this->queue->addTail(request);
        this->size++;
        jvm::monitorOf(this->queue).notifyAll();
    }
}

// client!k.a (I)V
void Js5CacheQueue::quit() {
    this->stop = true;
    {
        JSYNCHRONIZED(jvm::monitorOf(this->queue));
        jvm::monitorOf(this->queue).notifyAll();
    }
    try {
        this->thread->join();
    } catch (const jvm::InterruptedException&) {
    }
    this->thread = nullptr;
}

// client!k.a (Lclient!ge;I[BI)Lclient!c;
jvm::Ref<Js5CacheRequest> Js5CacheQueue::write(jvm::Ref<Cache> cache, jvm::JArray<jbyte> data, jint group) {
    jvm::Ref<Js5CacheRequest> request = jvm::jnew<Js5CacheRequest>();
    request->data = data;
    request->urgent = false;
    request->secondaryKey = (jlong)group;
    request->cache = cache;
    request->type = 2;
    this->enqueue(request);
    return request;
}

// client!k.a (IILclient!ge;)Lclient!c;
jvm::Ref<Js5CacheRequest> Js5CacheQueue::read(jint group, jvm::Ref<Cache> cache) {
    jvm::Ref<Js5CacheRequest> request = jvm::jnew<Js5CacheRequest>();
    request->cache = cache;
    request->type = 3;
    request->urgent = false;
    request->secondaryKey = (jlong)group;
    this->enqueue(request);
    return request;
}

// client!k.a (Lclient!ge;BI)Lclient!c;
jvm::Ref<Js5CacheRequest> Js5CacheQueue::readSynchronous(jvm::Ref<Cache> cache, jint group) {
    jvm::Ref<Js5CacheRequest> request = jvm::jnew<Js5CacheRequest>();
    request->type = 1;
    {
        JSYNCHRONIZED(jvm::monitorOf(this->queue));
        jvm::Ref<Js5CacheRequest> queued = jvm::jcast<Js5CacheRequest>(this->queue->head());
        while (true) {
            if (queued == nullptr) {
                break;
            }
            if (queued->secondaryKey == (jlong)group && queued->cache == cache && queued->type == 2) {
                request->data = queued->data;
                request->incomplete = false;
                return request;
            }
            queued = jvm::jcast<Js5CacheRequest>(this->queue->next());
        }
    }
    request->data = cache->read(group);
    request->incomplete = false;
    request->urgent = true;
    return request;
}

// client!k.run ()V
void Js5CacheQueue::run() {
    while (!this->stop) {
        jvm::Ref<Js5CacheRequest> request;
        {
            JSYNCHRONIZED(jvm::monitorOf(this->queue));
            request = jvm::jcast<Js5CacheRequest>(this->queue->removeHead());
            if (request == nullptr) {
                try {
                    jvm::monitorOf(this->queue).wait();
                } catch (const jvm::InterruptedException&) {
                }
                continue;
            }
            this->size--;
        }
        try {
            if (request->type == 2) {
                request->cache->write((jint)request->secondaryKey, request->data.length(), request->data);
            } else if (request->type == 3) {
                request->data = request->cache->read((jint)request->secondaryKey);
            }
        } catch (const jvm::Exception& ex) {
            TracingException::report(nullptr, ex);
        }
        request->incomplete = false;
    }
}


} // namespace rt4
