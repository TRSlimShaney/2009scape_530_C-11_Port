#ifndef RT4_JS5CACHEQUEUE_H
#define RT4_JS5CACHEQUEUE_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

class Cache;
class Js5CacheRequest;
template <typename T> class SecondaryLinkedList;

class Js5CacheQueue : public jext::java_lang_Runnable {
public:
    Ref<SecondaryLinkedList<Js5CacheRequest>> queue;
    int size = 0;
    bool stop = false;
    Ref<jext::java_lang_Thread> thread;

    Js5CacheQueue();
    virtual ~Js5CacheQueue();

    void enqueue(Ref<Js5CacheRequest> request);
    void quit();
    Ref<Js5CacheRequest> write(Ref<Cache> cache, JArray<int8_t> data, int group);
    Ref<Js5CacheRequest> read(int group, Ref<Cache> cache);
    Ref<Js5CacheRequest> readSynchronous(Ref<Cache> cache, int group);
    void run();
};

} // namespace rt4

#endif
