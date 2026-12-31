#include "cache/Js5CacheQueue.h"

#include <cstdint>

#include "cache/Cache.h"
#include "cache/Js5CacheRequest.h"
#include "core/Array.h"
#include "core/ErrorLog.h"
#include "core/Errors.h"
#include "core/MonotonicClock.h"
#include "core/OneThread.h"

namespace rt4 {

namespace {
const int64_t WORK_TIME = 4000000;  // nanoseconds, of the 20 milliseconds that a step of the game has
} // namespace

Js5CacheQueue::Js5CacheQueue() {
    if (!OneThread::isOn()) thread_ = std::thread(&Js5CacheQueue::run, this);
}

Js5CacheQueue::~Js5CacheQueue() {
    quit();
}

void Js5CacheQueue::quit() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }
    changed_.notify_all();
    if (thread_.joinable()) thread_.join();
}

int Js5CacheQueue::size() {
    std::lock_guard<std::mutex> lock(mutex_);
    return (int)waiting_.size();
}

void Js5CacheQueue::enqueue(const Ref<Js5CacheRequest>& request) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        waiting_.push_back(request);
    }
    changed_.notify_all();
}

Ref<Js5CacheRequest> Js5CacheQueue::read(Borrowed<Cache> cache, int group) {
    Ref<Js5CacheRequest> request = makeRef<Js5CacheRequest>(cache, group, false);
    enqueue(request);
    return request;
}

Ref<Js5CacheRequest> Js5CacheQueue::write(Borrowed<Cache> cache, int group, const Array<int8_t>& data) {
    Ref<Js5CacheRequest> request = makeRef<Js5CacheRequest>(cache, group, true);
    request->data = data;
    enqueue(request);
    return request;
}

Ref<Js5CacheRequest> Js5CacheQueue::readSynchronous(Borrowed<Cache> cache, int group) {
    Ref<Js5CacheRequest> request = makeRef<Js5CacheRequest>(cache, group, false);
    {
        // it may still be waiting to be written
        std::lock_guard<std::mutex> lock(mutex_);
        for (const Ref<Js5CacheRequest>& other : waiting_) {
            if (other->writes && other->group == group && other->cache == cache) {
                request->data = other->data;
                request->incomplete = false;
                return request;
            }
        }
    }
    request->data = cache->read(group);
    request->incomplete = false;
    request->urgent = true;
    return request;
}

void Js5CacheQueue::run() {
    while (true) {
        Ref<Js5CacheRequest> request;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            changed_.wait(lock, [this] { return stop_ || !waiting_.empty(); });
            if (stop_) return;
            request = waiting_.front();
            waiting_.pop_front();
        }
        handle(*request);
    }
}

void Js5CacheQueue::work() {
    if (!OneThread::isOn()) return;
    const int64_t start = MonotonicClock::nanoseconds();
    while (!waiting_.empty() && !stop_) {
        const Ref<Js5CacheRequest> request = waiting_.front();
        waiting_.pop_front();
        handle(*request);
        if (MonotonicClock::nanoseconds() - start >= WORK_TIME) return;
    }
}

void Js5CacheQueue::handle(Js5CacheRequest& request) {
    try {
        if (request.writes) {
            request.cache->write(request.group, request.data);
        } else {
            request.data = request.cache->read(request.group);
        }
    } catch (const Error& error) {
        reportError(error);
    }
    request.incomplete = false;
}

} // namespace rt4
