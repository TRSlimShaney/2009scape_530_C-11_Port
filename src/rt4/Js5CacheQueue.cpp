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
    this->queue = jvm::jnew<SecondaryLinkedList>();  // field initializer
    RT4_NOT_PORTED("Js5CacheQueue.<init>()");
    /* Java:
    {
        PrivilegedRequest request = GameShell.signLink.startThread(5, this);
        while (request.status == 0) {
            ThreadUtils.sleep(10L);
        }
        if (request.status == 2) {
            throw new RuntimeException();
        }
        this.thread = (Thread) request.result;
    }
    */
}

Js5CacheQueue::~Js5CacheQueue() {
}

// client!k.a (Lclient!c;I)V
void Js5CacheQueue::enqueue(jvm::Ref<Js5CacheRequest> request) {
    RT4_NOT_PORTED("Js5CacheQueue.enqueue(Js5CacheRequest)");
    /* Java:
    {
        synchronized (this.queue) {
            this.queue.addTail(request);
            this.size++;
            this.queue.notifyAll();
        }
    }
    */
}

// client!k.a (I)V
void Js5CacheQueue::quit() {
    RT4_NOT_PORTED("Js5CacheQueue.quit()");
    /* Java:
    {
        this.stop = true;
        synchronized (this.queue) {
            this.queue.notifyAll();
        }
        try {
            this.thread.join();
        } catch (InterruptedException ignored) {
        }
        this.thread = null;
    }
    */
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
    RT4_NOT_PORTED("Js5CacheQueue.readSynchronous(Cache, int)");
    /* Java:
    {
        Js5CacheRequest request = new Js5CacheRequest();
        request.type = 1;
        synchronized (this.queue) {
            Js5CacheRequest queued = (Js5CacheRequest) this.queue.head();
            while (true) {
                if (queued == null) {
                    break;
                }
                if (queued.secondaryKey == (long) group && queued.cache == cache && queued.type == 2) {
                    request.data = queued.data;
                    request.incomplete = false;
                    return request;
                }
                queued = (Js5CacheRequest) this.queue.next();
            }
        }
        request.data = cache.read(group);
        request.incomplete = false;
        request.urgent = true;
        return request;
    }
    */
}

// client!k.run ()V
void Js5CacheQueue::run() {
    RT4_NOT_PORTED("Js5CacheQueue.run()");
    /* Java:
    {
        while (!this.stop) {
            Js5CacheRequest request;
            synchronized (this.queue) {
                request = (Js5CacheRequest) this.queue.removeHead();
                if (request == null) {
                    try {
                        this.queue.wait();
                    } catch (InterruptedException ignored) {
                    }
                    continue;
                }
                this.size--;
            }
            try {
                if (request.type == 2) {
                    request.cache.write((int) request.secondaryKey, request.data.length, request.data);
                } else if (request.type == 3) {
                    request.data = request.cache.read((int) request.secondaryKey);
                }
            } catch (Exception ex) {
                TracingException.report(null, ex);
            }
            request.incomplete = false;
        }
    }
    */
}


} // namespace rt4
