#ifndef RT4_JS5CACHEQUEUE_H
#define RT4_JS5CACHEQUEUE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class Cache;
class Js5CacheRequest;
class SecondaryLinkedList;

class Js5CacheQueue : public jext::java_lang_Runnable {
public:
    jvm::Ref<SecondaryLinkedList> queue;
    int size = 0;
    bool stop = false;
    jvm::Ref<jext::java_lang_Thread> thread;

    Js5CacheQueue();
    virtual ~Js5CacheQueue();

    void enqueue(jvm::Ref<Js5CacheRequest> request);
    void quit();
    jvm::Ref<Js5CacheRequest> write(jvm::Ref<Cache> cache, jvm::JArray<int8_t> data, int group);
    jvm::Ref<Js5CacheRequest> read(int group, jvm::Ref<Cache> cache);
    jvm::Ref<Js5CacheRequest> readSynchronous(jvm::Ref<Cache> cache, int group);
    void run();
};

} // namespace rt4

#endif
