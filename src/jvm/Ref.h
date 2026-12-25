// Ref<T>: an intrusive, nullable, copyable reference that behaves like a Java
// object reference. T must derive from JObject or JSharedObject.
#ifndef RT4_JVM_REF_H
#define RT4_JVM_REF_H

#include <cstddef>
#include <utility>
#include "Exceptions.h"
#include "JObject.h"
#include "JString.h"

namespace jvm {

// Out of line so that operator-> stays small enough to inline.
#if defined(__GNUC__) || defined(__clang__)
#define RT4_COLD __attribute__((noinline, cold))
#else
#define RT4_COLD __declspec(noinline)
#endif
[[noreturn]] RT4_COLD inline void throwNullPointer() { throw NullPointerException(); }

template <typename T>
class Ref {
public:
    constexpr Ref() : p_(0) {}
    constexpr Ref(std::nullptr_t) : p_(0) {}
    Ref(T* p) : p_(p) { if (p_) p_->jvmRetainRef(); }
    Ref(const Ref& o) : p_(o.p_) { if (p_) p_->jvmRetainRef(); }
    Ref(Ref&& o) : p_(o.p_) { o.p_ = 0; }
    template <typename U> Ref(const Ref<U>& o) : p_(o.get()) { if (p_) p_->jvmRetainRef(); }
    ~Ref() { if (p_) p_->jvmReleaseRef(); }

    Ref& operator=(const Ref& o) { Ref(o).swap(*this); return *this; }
    Ref& operator=(Ref&& o) { Ref(std::move(o)).swap(*this); return *this; }
    Ref& operator=(std::nullptr_t) { Ref().swap(*this); return *this; }

    T* get() const { return p_; }
    T& operator*() const { return *check(); }
    T* operator->() const { return check(); }
    explicit operator bool() const { return p_ != 0; }

    bool operator==(const Ref& o) const { return p_ == o.p_; }
    bool operator!=(const Ref& o) const { return p_ != o.p_; }
    bool operator==(std::nullptr_t) const { return p_ == 0; }
    bool operator!=(std::nullptr_t) const { return p_ != 0; }
    bool operator==(const T* o) const { return p_ == o; }
    bool operator!=(const T* o) const { return p_ != o; }

    void swap(Ref& o) { T* t = p_; p_ = o.p_; o.p_ = t; }

private:
    T* check() const {
#ifdef RT4_CHECKED
        if (!p_) throwNullPointer();
#endif
        return p_;
    }
    T* p_;
};

// A Ref that does not own: it costs no reference counting, which is atomic and shows in the renderer's
// loops over the scene, and still throws NullPointerException on null. Only for objects that something
// else keeps alive for as long as it is used.
template <typename T>
class Borrowed {
public:
    constexpr Borrowed() : p_(0) {}
    constexpr Borrowed(std::nullptr_t) : p_(0) {}
    Borrowed(const Ref<T>& r) : p_(r.get()) {}
    explicit Borrowed(T* p) : p_(p) {}

    T* get() const { return p_; }
    T* operator->() const {
#ifdef RT4_CHECKED
        if (!p_) throwNullPointer();
#endif
        return p_;
    }
    template <typename U> operator Ref<U>() const { return Ref<U>(p_); }
    bool operator==(std::nullptr_t) const { return p_ == 0; }
    bool operator!=(std::nullptr_t) const { return p_ != 0; }

private:
    T* p_;
};

// Java has no stack objects: everything is `new`. jnew<T>(...) returns a Ref.
template <typename T, typename... Args>
Ref<T> jnew(Args&&... args) { return Ref<T>(new T(std::forward<Args>(args)...)); }

// `x instanceof U`
template <typename U, typename T>
bool instanceOf(const Ref<T>& r) { return dynamic_cast<U*>(r.get()) != 0; }

// `(U) x`: a checked downcast. null casts to null, a wrong type throws.
template <typename U, typename T>
Ref<U> jcast(const Ref<T>& r) {
    if (!r) return Ref<U>();
    U* u = dynamic_cast<U*>(r.get());
    if (!u) throw ClassCastException();
    return Ref<U>(u);
}

// java.lang.Integer, for the few places the client boxes an int into an Object (script arguments).
// Unboxing is `r->value`, which throws NullPointerException on null as Java's does.
class JInteger : public JObject {
public:
    explicit JInteger(jint v) : value(v) {}
    const jint value;
};

// Integer.valueOf(int) and autoboxing. Java caches -128..127; the client never compares boxed
// Integers by identity, so every call allocates.
inline Ref<JInteger> boxInt(jint v) { return jnew<JInteger>(v); }

// A java.lang.String held as an Object (jvm::String is a value type, not an object reference):
// PrivilegedRequest.result for a reverse DNS lookup. `(String) o` is jcast<JStringBox>(o)->value.
class JStringBox : public JObject {
public:
    explicit JStringBox(const String& v) : value(v) {}
    const String value;
};

inline Ref<JStringBox> boxString(const String& v) { return jnew<JStringBox>(v); }

// C++11 has no std::make_unique.
} // namespace jvm

#include <memory>
namespace jvm {
template <typename T, typename... Args>
std::unique_ptr<T> make_unique(Args&&... args) {
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}
// The raw pointer behind a Ref or a raw back-pointer (Node::previousNode): used where translated
// code stores a reference into a non-owning field.
template <typename T> inline T* rawPtr(const Ref<T>& r) { return r.get(); }
template <typename T> inline T* rawPtr(T* p) { return p; }

// The Java monitor of a reference (synchronized on an object of a class without a monitor member)
template <typename T> inline Monitor& monitorOf(const Ref<T>& r) { return r->javaMonitor(); }
template <typename T> inline Monitor& monitorOf(T* p) { if (!p) throw NullPointerException(); return p->javaMonitor(); }

} // namespace jvm

#endif
