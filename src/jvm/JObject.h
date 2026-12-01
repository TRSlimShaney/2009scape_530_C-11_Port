// Base of every heap object the port shares by reference (replacing the GC).
// See PORTING_PLAN.md section 4.3.
#ifndef RT4_JVM_JOBJECT_H
#define RT4_JVM_JOBJECT_H

#include <atomic>
#include <cstdint>

namespace jvm {

// Single-threaded refcount: the default for game objects.
class JObject {
public:
    JObject() : refs_(0) {}
    JObject(const JObject&) : refs_(0) {}             // copies start unshared
    JObject& operator=(const JObject&) { return *this; }
    virtual ~JObject() {}

    void retain() const { ++refs_; }
    void release() const { if (--refs_ == 0) delete this; }
    void unretain() const { --refs_; }   // drop a reference without deleting (CtorGuard)
    int32_t refCount() const { return refs_; }

private:
    mutable int32_t refs_;
};

// For objects handed between threads (JS5 requests, audio streams, sockets).
class JSharedObject {
public:
    JSharedObject() : refs_(0) {}
    JSharedObject(const JSharedObject&) : refs_(0) {}
    JSharedObject& operator=(const JSharedObject&) { return *this; }
    virtual ~JSharedObject() {}

    void retain() const { refs_.fetch_add(1, std::memory_order_relaxed); }
    void release() const {
        if (refs_.fetch_sub(1, std::memory_order_acq_rel) == 1) delete this;
    }
    void unretain() const { refs_.fetch_sub(1, std::memory_order_acq_rel); }
    int32_t refCount() const { return refs_.load(std::memory_order_relaxed); }

private:
    mutable std::atomic<int32_t> refs_;
};

// Keeps an object alive while its constructor hands out `this` (Java code does that freely):
// a Ref made from `this` while the count is still 0 would otherwise delete the object when it
// goes away. The guard's reference is dropped without deleting when the constructor ends.
class CtorGuard {
public:
    explicit CtorGuard(const JObject* p) : o_(p), s_(0) { o_->retain(); }
    explicit CtorGuard(const JSharedObject* p) : o_(0), s_(p) { s_->retain(); }
    ~CtorGuard() { if (o_) o_->unretain(); else s_->unretain(); }
private:
    CtorGuard(const CtorGuard&);
    CtorGuard& operator=(const CtorGuard&);
    const JObject* o_;
    const JSharedObject* s_;
};

} // namespace jvm

#endif
