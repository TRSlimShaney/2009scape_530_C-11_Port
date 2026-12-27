#ifndef RT4_CORE_UNIQUEARRAY_H
#define RT4_CORE_UNIQUEARRAY_H

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <type_traits>
#include <vector>

#include "core/Array.h"

namespace rt4 {

inline void checkIndex(int index, int length) {
#ifdef RT4_CHECKED
    if ((uint32_t)index >= (uint32_t)length) throwMissedIndex(index);
#else
    (void)index;
    (void)length;
#endif
}

// A list of elements with one owner. It can be moved, and copied only by asking for a clone. It starts
// out empty, and its elements zero. An index outside it throws in a build with RT4_CHECKED.
template <typename T>
class UniqueArray {
public:
    typedef T value_type;

    UniqueArray() : length_(0) {}
    explicit UniqueArray(int length) : length_(length) {
        if (length < 0) throw SizeError();
        if (length > 0) elements_.reset(new T[length]());
    }
    UniqueArray(std::initializer_list<T> elements) : UniqueArray((int)elements.size()) { std::copy(elements.begin(), elements.end(), begin()); }
    UniqueArray(UniqueArray&& other) noexcept : length_(other.length_), elements_(std::move(other.elements_)) { other.length_ = 0; }
    UniqueArray& operator=(UniqueArray&& other) noexcept {
        elements_ = std::move(other.elements_);
        length_ = other.length_;
        other.length_ = 0;
        return *this;
    }

    int length() const { return length_; }
    bool empty() const { return length_ == 0; }
    void clear() { *this = UniqueArray(); }

    T& operator[](int index) { checkIndex(index, length_); return elements_[index]; }
    const T& operator[](int index) const { checkIndex(index, length_); return elements_[index]; }

    // These always check.
    T& at(int index) { return elements_[verified(index)]; }
    const T& at(int index) const { return elements_[verified(index)]; }

    T* data() { return elements_.get(); }
    const T* data() const { return elements_.get(); }
    T* begin() { return data(); }
    T* end() { return data() + length_; }
    const T* begin() const { return data(); }
    const T* end() const { return data() + length_; }

    UniqueArray clone() const {
        UniqueArray copy(length_);
        std::copy(begin(), end(), copy.begin());
        return copy;
    }

private:
    int verified(int index) const {
        if ((uint32_t)index >= (uint32_t)length_) throwIndexOutOfBounds(index);
        return index;
    }
    int length_;
    std::unique_ptr<T[]> elements_;
};

// A std::array that checks an index like the others
template <typename T, int N>
class FixedArray : public std::array<T, N> {
public:
    typedef std::array<T, N> Base;
    int length() const { return N; }
    T& operator[](int index) { checkIndex(index, N); return Base::operator[](index); }
    const T& operator[](int index) const { checkIndex(index, N); return Base::operator[](index); }

    // These always check.
    T& at(int index) { return const_cast<T&>(static_cast<const FixedArray*>(this)->at(index)); }
    const T& at(int index) const {
        if ((uint32_t)index >= (uint32_t)N) throwIndexOutOfBounds(index);
        return Base::operator[](index);
    }
};

// Looks at elements that something else keeps: for parameters. ArrayView<const T> doesn't change them.
template <typename T>
class ArrayView {
    typedef typename std::remove_const<T>::type Element;
    typedef typename std::conditional<std::is_const<T>::value, const UniqueArray<Element>, UniqueArray<Element>>::type VectorType;
    typedef typename std::conditional<std::is_const<T>::value, const std::vector<Element>, std::vector<Element>>::type StdVector;

public:
    ArrayView() : first_(nullptr), length_(0) {}
    ArrayView(T* first, int length) : first_(first), length_(length) {}
    ArrayView(const Array<Element>& array) : first_(array.data()), length_(array ? array.length() : 0) {}
    ArrayView(VectorType& vector) : first_(vector.data()), length_(vector.length()) {}
    ArrayView(StdVector& vector) : first_(vector.data()), length_((int)vector.size()) {}
    template <int N> ArrayView(FixedArray<Element, N>& array) : first_(array.data()), length_(N) {}
    template <int N> ArrayView(const FixedArray<Element, N>& array) : first_(array.data()), length_(N) {}
    template <int N> ArrayView(T (&array)[N]) : first_(array), length_(N) {}
    template <typename U, typename = typename std::enable_if<std::is_same<const U, T>::value>::type>
    ArrayView(const ArrayView<U>& other) : first_(other.data()), length_(other.length()) {}

    int length() const { return length_; }
    bool empty() const { return length_ == 0; }
    UniqueArray<Element> clone() const {
        UniqueArray<Element> copy(length_);
        std::copy(begin(), end(), copy.begin());
        return copy;
    }
    T& operator[](int index) const { checkIndex(index, length_); return first_[index]; }
    T& at(int index) const {  // always checks
        if ((uint32_t)index >= (uint32_t)length_) throwIndexOutOfBounds(index);
        return first_[index];
    }
    T* data() const { return first_; }
    T* begin() const { return first_; }
    T* end() const { return first_ + length_; }

private:
    T* first_;
    int length_;
};

} // namespace rt4

#endif
