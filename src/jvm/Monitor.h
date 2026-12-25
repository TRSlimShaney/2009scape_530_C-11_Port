// A Java object monitor: a reentrant lock plus wait/notify.
// std::condition_variable_any over std::recursive_mutex is not enough here,
// because Object.wait() must release *every* nested hold, not just one.
//
//   synchronized (x) { ... }   ->   { JSYNCHRONIZED(x.monitor); ... }
//   x.wait(ms) / x.notify()    ->   x.monitor.wait(ms) / x.monitor.notify()
#ifndef RT4_JVM_MONITOR_H
#define RT4_JVM_MONITOR_H

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include "Exceptions.h"
#include "jtypes.h"

namespace jvm {

class Monitor {
public:
    Monitor() : count_(0) {}

    void enter() {
        std::unique_lock<std::mutex> l(m_);
        std::thread::id me = std::this_thread::get_id();
        if (count_ > 0 && owner_ == me) { ++count_; return; }
        free_.wait(l, [this] { return count_ == 0; });
        owner_ = me;
        count_ = 1;
    }

    void exit() {
        std::unique_lock<std::mutex> l(m_);
        requireOwner();
        if (--count_ == 0) {
            owner_ = std::thread::id();
            free_.notify_one();
        }
    }

    // Object.wait(millis). millis == 0 waits until notified (or spuriously woken, as Java allows).
    void wait(int64_t millis = 0) {
        std::unique_lock<std::mutex> l(m_);
        requireOwner();
        int saved = count_;
        count_ = 0;
        owner_ = std::thread::id();
        free_.notify_one();
        if (millis <= 0) waiters_.wait(l);
        else waiters_.wait_for(l, std::chrono::milliseconds(millis));
        free_.wait(l, [this] { return count_ == 0; });
        owner_ = std::this_thread::get_id();
        count_ = saved;
    }

    void notify()    { std::lock_guard<std::mutex> l(m_); requireOwner(); waiters_.notify_one(); }
    void notifyAll() { std::lock_guard<std::mutex> l(m_); requireOwner(); waiters_.notify_all(); }

private:
    void requireOwner() const {
        if (count_ == 0 || owner_ != std::this_thread::get_id()) throw IllegalMonitorStateException();
    }
    Monitor(const Monitor&);
    Monitor& operator=(const Monitor&);

    std::mutex m_;
    std::condition_variable free_;
    std::condition_variable waiters_;
    std::thread::id owner_;
    int count_;
};

class MonitorGuard {
public:
    explicit MonitorGuard(Monitor& m) : m_(m) { m_.enter(); }
    ~MonitorGuard() { m_.exit(); }
private:
    MonitorGuard(const MonitorGuard&);
    MonitorGuard& operator=(const MonitorGuard&);
    Monitor& m_;
};

} // namespace jvm

#define RT4_CAT2(a, b) a##b
#define RT4_CAT(a, b) RT4_CAT2(a, b)
#define JSYNCHRONIZED(mon) ::jvm::MonitorGuard RT4_CAT(rt4_sync_, __LINE__)(mon)

#endif
