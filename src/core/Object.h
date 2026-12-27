#ifndef RT4_CORE_OBJECT_H
#define RT4_CORE_OBJECT_H

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "core/Errors.h"


#if defined(__GNUC__) || defined(__clang__)
#define RT4_COLD __attribute__((noinline, cold))
#else
#define RT4_COLD __declspec(noinline)
#endif

namespace rt4 {

// An object that counts its references, for what several owners share. The count is atomic, since
// some go from one thread to another.
class Object {
public:
    Object() : references_(0) {}
    Object(const Object&) : references_(0) {}  // a copy is an object of its own
    Object& operator=(const Object&) { return *this; }
    virtual ~Object() {}

    void addReference() const { references_.fetch_add(1, std::memory_order_relaxed); }
    void dropReference() const {
        if (references_.fetch_sub(1, std::memory_order_acq_rel) == 1) delete this;
    }
    int references() const { return references_.load(std::memory_order_relaxed); }

private:
    friend class ConstructionGuard;
    mutable std::atomic<int32_t> references_;
};

// Keeps an object alive while its own constructor hands out references to it, which would otherwise
// delete it as they go.
class ConstructionGuard {
public:
    explicit ConstructionGuard(const Object* object) : object_(object) { object->addReference(); }
    ~ConstructionGuard() { object_->references_.fetch_sub(1, std::memory_order_acq_rel); }
    ConstructionGuard(const ConstructionGuard&) = delete;
    ConstructionGuard& operator=(const ConstructionGuard&) = delete;

private:
    const Object* object_;
};

// Out of line, so that operator-> stays small enough to inline.
[[noreturn]] RT4_COLD inline void throwNullPointer() {
    noteMissedCheck();
    throw NullError("missed");
}

// A shared reference to an Object, or null. Using a null one throws in a build with RT4_CHECKED.
template <typename T>
class Ref {
public:
    constexpr Ref() : object_(nullptr) {}
    constexpr Ref(std::nullptr_t) : object_(nullptr) {}
    Ref(T* object) : object_(object) { if (object_) object_->addReference(); }
    Ref(const Ref& other) : object_(other.object_) { if (object_) object_->addReference(); }
    Ref(Ref&& other) : object_(other.object_) { other.object_ = nullptr; }
    template <typename U> Ref(const Ref<U>& other) : object_(other.get()) { if (object_) object_->addReference(); }
    ~Ref() { if (object_) object_->dropReference(); }

    Ref& operator=(const Ref& other) { Ref(other).swap(*this); return *this; }
    Ref& operator=(Ref&& other) { Ref(std::move(other)).swap(*this); return *this; }
    Ref& operator=(std::nullptr_t) { Ref().swap(*this); return *this; }

    T* get() const { return object_; }
    T& operator*() const { return *check(); }
    T* operator->() const { return check(); }

    explicit operator bool() const { return object_ != nullptr; }
    bool operator==(const Ref& other) const { return object_ == other.object_; }
    bool operator!=(const Ref& other) const { return object_ != other.object_; }
    bool operator==(std::nullptr_t) const { return object_ == nullptr; }
    bool operator!=(std::nullptr_t) const { return object_ != nullptr; }
    bool operator==(const T* other) const { return object_ == other; }
    bool operator!=(const T* other) const { return object_ != other; }

    void swap(Ref& other) { std::swap(object_, other.object_); }

private:
    T* check() const {
#ifdef RT4_CHECKED
        if (!object_) throwNullPointer();
#endif
        return object_;
    }
    T* object_;
};

// A Ref that does not own, and so costs no counting: that shows in the renderer's loops over the
// scene. Only for objects that something else keeps alive for as long as it is used.
template <typename T>
class Borrowed {
public:
    constexpr Borrowed() : object_(nullptr) {}
    constexpr Borrowed(std::nullptr_t) : object_(nullptr) {}
    Borrowed(const Ref<T>& ref) : object_(ref.get()) {}
    Borrowed(T& object) : object_(&object) {}
    template <typename U> Borrowed(const Borrowed<U>& other) : object_(other.get()) {}
    explicit Borrowed(T* object) : object_(object) {}

    T* get() const { return object_; }
    T* operator->() const {
#ifdef RT4_CHECKED
        if (!object_) throwNullPointer();
#endif
        return object_;
    }
    T& operator*() const { return *operator->(); }
    operator T&() const { return *operator->(); }  // for a function that takes a T&
    template <typename U> operator Ref<U>() const { return Ref<U>(object_); }
    bool operator==(const Borrowed& other) const { return object_ == other.object_; }
    bool operator!=(const Borrowed& other) const { return object_ != other.object_; }
    bool operator==(std::nullptr_t) const { return object_ == nullptr; }
    bool operator!=(std::nullptr_t) const { return object_ != nullptr; }

private:
    T* object_;
};

// The object, where bad data can mean that there is none: this one always checks.
template <typename T>
T& need(const Ref<T>& ref) {
    if (!ref) throw NullError("needed");
    return *ref.get();
}

template <typename T, typename... Args>
Ref<T> makeRef(Args&&... args) { return Ref<T>(new T(std::forward<Args>(args)...)); }

template <typename U, typename T>
bool instanceOf(const Ref<T>& ref) { return dynamic_cast<U*>(ref.get()) != nullptr; }

// The same object as the U it has to be (or null): throws if it is something else.
template <typename U, typename T>
Ref<U> castRef(const Ref<T>& ref) {
    if (!ref) return Ref<U>();
    U* object = dynamic_cast<U*>(ref.get());
    if (!object) throw CastError();
    return Ref<U>(object);
}

} // namespace rt4

#endif
