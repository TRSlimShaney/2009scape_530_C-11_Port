#ifndef RT4_CORE_ARRAY_H
#define RT4_CORE_ARRAY_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <new>
#include <string>

#include "core/Errors.h"
#include "core/Object.h"
#include "core/Workspace.h"

namespace rt4 {

// Out of line, so that operator[] stays small enough to inline.
[[noreturn]] RT4_COLD inline void throwIndexOutOfBounds(int index) {
    throw BoundsError(std::to_string(index));
}
[[noreturn]] RT4_COLD inline void throwMissedIndex(int index) {
    noteMissedCheck();
    throw BoundsError("missed: " + std::to_string(index));
}
[[noreturn]] RT4_COLD inline void throwNullArray() { throw NullError("array is null"); }

// The elements follow it in the same block of memory: a map has thousands of small arrays.
template <typename T>
class alignas(std::max_align_t) ArrayData : public Object {
public:
    static Ref<ArrayData> create(int length) { return Ref<ArrayData>(new ((size_t)length) ArrayData(length)); }
    ~ArrayData() {
        for (int i = length_; i-- > 0;) data()[i].~T();
    }
    ArrayData(const ArrayData&) = delete;
    ArrayData& operator=(const ArrayData&) = delete;

    static void* operator new(size_t size, size_t length) {
        static_assert(alignof(T) <= alignof(std::max_align_t), "elements that need a wider alignment");
        if (length > (SIZE_MAX - size) / sizeof(T)) throw std::bad_alloc();
        const size_t all = size + length * sizeof(T);
        void* const aside = Workspace::take(all);
        return aside != nullptr ? aside : ::operator new(all);
    }
    static void operator delete(void* block) { if (!Workspace::give(block)) ::operator delete(block); }
    static void operator delete(void* block, size_t) { operator delete(block); }  // after a constructor that threw

    T* data() const { return reinterpret_cast<T*>(const_cast<ArrayData*>(this) + 1); }

    const int length_;

private:
    explicit ArrayData(int length) : length_(length) {
        T* const first = data();
        for (int i = 0; i < length; i++) new (first + i) T();
    }
};

// A shared array of a fixed length, or null: copying an Array shares the elements. They start out
// zero. An index outside it throws in a build with RT4_CHECKED.
template <typename T>
class Array {
public:
    typedef T value_type;

    constexpr Array() : array_() {}
    constexpr Array(std::nullptr_t) : array_() {}
    explicit Array(int length) {
        if (length < 0) throw SizeError();
        array_ = ArrayData<T>::create(length);
    }
    Array(std::initializer_list<T> elements) : array_(ArrayData<T>::create((int)elements.size())) {
        std::copy(elements.begin(), elements.end(), array_->data());
    }

    int length() const { return array_->length_; }
    T& operator[](int index) const {
        ArrayData<T>* array = array_.operator->();
#ifdef RT4_CHECKED
        if ((uint32_t)index >= (uint32_t)array->length_) throwMissedIndex(index);
#endif
        return array->data()[index];
    }
    // This one always checks.
    T& at(int index) const {
        if (!array_) throwNullArray();
        ArrayData<T>* array = array_.get();
        if ((uint32_t)index >= (uint32_t)array->length_) throwIndexOutOfBounds(index);
        return array->data()[index];
    }
    T* data() const { return array_ && array_->length_ > 0 ? array_->data() : nullptr; }
    T* begin() const { return data(); }
    T* end() const { return data() + length(); }

    // An array of its own with the same elements.
    Array clone() const {
        Array copy(length());
        std::copy(begin(), end(), copy.begin());
        return copy;
    }

    int references() const { return array_->references(); }

    explicit operator bool() const { return (bool)array_; }
    bool operator==(const Array& other) const { return array_ == other.array_; }
    bool operator!=(const Array& other) const { return array_ != other.array_; }
    bool operator==(std::nullptr_t) const { return !array_; }
    bool operator!=(std::nullptr_t) const { return (bool)array_; }

private:
    Ref<ArrayData<T>> array_;
};

// Copies elements, also within one array where the two ranges overlap.
template <typename T>
void copyElements(const Array<T>& from, int fromIndex, const Array<T>& to, int toIndex, int count) {
    if (!from || !to) throwNullArray();
    if (count < 0 || fromIndex < 0 || toIndex < 0 || fromIndex > from.length() - count || toIndex > to.length() - count) {
        throw BoundsError("copyElements");
    }
    const T* first = from.data() + fromIndex;
    T* target = to.data() + toIndex;
    if (target < first) std::copy(first, first + count, target);
    else if (target > first) std::copy_backward(first, first + count, target + count);
}

} // namespace rt4

#endif
