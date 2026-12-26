#ifndef RT4_CORE_OWNED_H
#define RT4_CORE_OWNED_H

#include <memory>
#include <utility>

#include "core/Object.h"

namespace rt4 {

// The one owner of an object, or null: a std::unique_ptr that throws in a build with RT4_CHECKED when it is
// used without an object. Others that use the object have it as a T&, or as a Borrowed<T> if it can be missing.
template <typename T>
class Owned : public std::unique_ptr<T> {
public:
    typedef std::unique_ptr<T> Base;
    using Base::Base;
    Owned() {}
    Owned(Owned&& other) noexcept : Base(std::move(other)) {}
    template <typename U> Owned(Owned<U>&& other) noexcept : Base(std::move(other)) {}
    Owned& operator=(Owned&& other) noexcept { Base::operator=(std::move(other)); return *this; }
    Owned& operator=(std::nullptr_t) noexcept { Base::reset(); return *this; }

    T* operator->() const { return check(); }
    T& operator*() const { return *check(); }
    template <typename U> operator Borrowed<U>() const { return Borrowed<U>(this->get()); }

private:
    T* check() const {
        T* const object = this->get();
#ifdef RT4_CHECKED
        if (!object) throwNullPointer();
#endif
        return object;
    }
};

template <typename T, typename... Args>
Owned<T> makeOwned(Args&&... args) { return Owned<T>(new T(std::forward<Args>(args)...)); }

} // namespace rt4

#endif
