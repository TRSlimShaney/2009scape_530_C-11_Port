// Base of every heap object the port shares by reference (replacing the GC).
// The refcount methods have names the Java client never uses: a Java method called
// release() (MidiNote, MidiDecoder) would otherwise hide them, and Ref would call it instead.
// See PORTING_PLAN.md section 4.3.
#ifndef RT4_JVM_JOBJECT_H
#define RT4_JVM_JOBJECT_H

#include <atomic>
#include <cstdint>
#include "Monitor.h"

namespace jvm {

// The refcount is atomic: the client hands objects between threads freely (JS5 requests, audio
// streams, sockets, signlink requests, listener events), as Java's GC allowed it to.
class JObject {
public:
    JObject() : refs_(0), monitor_(nullptr) {}
    JObject(const JObject&) : refs_(0), monitor_(nullptr) {}             // copies start unshared
    JObject& operator=(const JObject&) { return *this; }
    virtual ~JObject() { delete monitor_.load(std::memory_order_acquire); }

    // The object's Java monitor (synchronized(x), x.wait(), x.notify()), created on first use.
    // Classes with synchronized methods have their own `monitor` member and use that instead.
    Monitor& javaMonitor() const {
        Monitor* m = monitor_.load(std::memory_order_acquire);
        if (m) return *m;
        Monitor* fresh = new Monitor();
        if (monitor_.compare_exchange_strong(m, fresh, std::memory_order_acq_rel)) return *fresh;
        delete fresh;
        return *m;
    }

    void jvmRetainRef() const { refs_.fetch_add(1, std::memory_order_relaxed); }
    void jvmReleaseRef() const { if (refs_.fetch_sub(1, std::memory_order_acq_rel) == 1) delete this; }
    void jvmUnretainRef() const { refs_.fetch_sub(1, std::memory_order_acq_rel); }   // drop without deleting (CtorGuard)
    int32_t jvmRefCount() const { return refs_.load(std::memory_order_relaxed); }

private:
    mutable std::atomic<int32_t> refs_;
    mutable std::atomic<Monitor*> monitor_;
};

// For objects handed between threads (JS5 requests, audio streams, sockets).
class JSharedObject {
public:
    JSharedObject() : refs_(0) {}
    JSharedObject(const JSharedObject&) : refs_(0) {}
    JSharedObject& operator=(const JSharedObject&) { return *this; }
    virtual ~JSharedObject() {}

    void jvmRetainRef() const { refs_.fetch_add(1, std::memory_order_relaxed); }
    void jvmReleaseRef() const {
        if (refs_.fetch_sub(1, std::memory_order_acq_rel) == 1) delete this;
    }
    void jvmUnretainRef() const { refs_.fetch_sub(1, std::memory_order_acq_rel); }
    int32_t jvmRefCount() const { return refs_.load(std::memory_order_relaxed); }

private:
    mutable std::atomic<int32_t> refs_;
};

// Keeps an object alive while its constructor hands out `this` (Java code does that freely):
// a Ref made from `this` while the count is still 0 would otherwise delete the object when it
// goes away. The guard's reference is dropped without deleting when the constructor ends.
class CtorGuard {
public:
    explicit CtorGuard(const JObject* p) : o_(p), s_(0) { o_->jvmRetainRef(); }
    explicit CtorGuard(const JSharedObject* p) : o_(0), s_(p) { s_->jvmRetainRef(); }
    ~CtorGuard() { if (o_) o_->jvmUnretainRef(); else s_->jvmUnretainRef(); }
private:
    CtorGuard(const CtorGuard&);
    CtorGuard& operator=(const CtorGuard&);
    const JObject* o_;
    const JSharedObject* s_;
};

} // namespace jvm

#endif
