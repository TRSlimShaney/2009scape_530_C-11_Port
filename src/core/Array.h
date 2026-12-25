#ifndef RT4_CORE_ARRAY_H
#define RT4_CORE_ARRAY_H

#include <algorithm>
#include <initializer_list>
#include <new>
#include <string>

#include "core/Object.h"

namespace rt4 {

// Out of line, so that operator[] stays small enough to inline.
[[noreturn]] RT4_COLD inline void throwIndexOutOfBounds(int index) {
    throw jvm::ArrayIndexOutOfBoundsException(std::to_string(index));
}
[[noreturn]] RT4_COLD inline void throwNullArray() { throw jvm::NullPointerException("array is null"); }

template <typename T>
class ArrayData : public Object {
public:
    explicit ArrayData(int length) : length_(length), data_(nullptr) {
        if (length > 0) {
            data_ = new (std::nothrow) T[length]();
            if (!data_) throw jvm::OutOfMemoryError();
        }
    }
    ~ArrayData() { delete[] data_; }
    ArrayData(const ArrayData&) = delete;
    ArrayData& operator=(const ArrayData&) = delete;

    const int length_;
    T* data_;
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
        if (length < 0) throw jvm::NegativeArraySizeException();
        array_ = makeRef<ArrayData<T>>(length);
    }
    Array(std::initializer_list<T> elements) : array_(makeRef<ArrayData<T>>((int)elements.size())) {
        std::copy(elements.begin(), elements.end(), array_->data_);
    }

    int length() const { return check()->length_; }
    T& operator[](int index) const {
        ArrayData<T>* array = check();
#ifdef RT4_CHECKED
        if ((uint32_t)index >= (uint32_t)array->length_) throwIndexOutOfBounds(index);
#endif
        return array->data_[index];
    }
    // This one always checks.
    T& at(int index) const {
        ArrayData<T>* array = check();
        if ((uint32_t)index >= (uint32_t)array->length_) throwIndexOutOfBounds(index);
        return array->data_[index];
    }
    T* data() const { return array_ ? array_->data_ : nullptr; }
    T* begin() const { return data(); }
    T* end() const { return data() + length(); }

    // An array of its own with the same elements.
    Array clone() const {
        Array copy(length());
        std::copy(begin(), end(), copy.begin());
        return copy;
    }

    // As an Object, and back.
    Ref<Object> toObject() const { return Ref<Object>(array_.get()); }
    static Array fromObject(const Ref<Object>& object) {
        Array array;
        array.array_ = castRef<ArrayData<T>>(object);
        return array;
    }

    explicit operator bool() const { return (bool)array_; }
    bool operator==(const Array& other) const { return array_ == other.array_; }
    bool operator!=(const Array& other) const { return array_ != other.array_; }
    bool operator==(std::nullptr_t) const { return !array_; }
    bool operator!=(std::nullptr_t) const { return (bool)array_; }

private:
    ArrayData<T>* check() const {
        if (!array_) throwNullArray();
        return array_.get();
    }
    Ref<ArrayData<T>> array_;
};

template <typename T>
Array<Array<T>> newArray2D(int a, int b) {
    Array<Array<T>> array(a);
    for (Array<T>& row : array) row = Array<T>(b);
    return array;
}

template <typename T>
Array<Array<Array<T>>> newArray3D(int a, int b, int c) {
    Array<Array<Array<T>>> array(a);
    for (Array<Array<T>>& plane : array) plane = newArray2D<T>(b, c);
    return array;
}

// Copies elements, also within one array where the two ranges overlap.
template <typename T>
void copyElements(const Array<T>& from, int fromIndex, const Array<T>& to, int toIndex, int count) {
    if (!from || !to) throwNullArray();
    if (count < 0 || fromIndex < 0 || toIndex < 0 || fromIndex > from.length() - count || toIndex > to.length() - count) {
        throw jvm::ArrayIndexOutOfBoundsException("copyElements");
    }
    const T* first = from.data() + fromIndex;
    T* target = to.data() + toIndex;
    if (target < first) std::copy(first, first + count, target);
    else if (target > first) std::copy_backward(first, first + count, target + count);
}

} // namespace rt4

#endif
