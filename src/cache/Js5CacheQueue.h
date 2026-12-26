#ifndef RT4_JS5CACHEQUEUE_H
#define RT4_JS5CACHEQUEUE_H

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <thread>

#include "core/Array.h"


namespace rt4 {

class Cache;
class Js5CacheRequest;

// Reads and writes groups of the cache on a thread of its own.
class Js5CacheQueue : public Object {
public:
    Js5CacheQueue();
    ~Js5CacheQueue();

    Ref<Js5CacheRequest> read(const Ref<Cache>& cache, int group);
    Ref<Js5CacheRequest> write(const Ref<Cache>& cache, int group, const Array<int8_t>& data);
    Ref<Js5CacheRequest> readSynchronous(const Ref<Cache>& cache, int group);  // at once, on the caller's thread

    int size();  // how many are waiting
    void quit();

private:
    void enqueue(const Ref<Js5CacheRequest>& request);
    void run();

    std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<Ref<Js5CacheRequest>> waiting_;
    bool stop_ = false;
    std::thread thread_;
};

} // namespace rt4

#endif
