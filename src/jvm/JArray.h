// JArray<T>: a Java array. A nullable, shared, fixed-length, zero-initialised
// heap block. `a.length` in Java becomes `a.length()`. Hot loops can take `a.data()`.
// Builds with RT4_CHECKED bounds-check every operator[] and throw like Java.
#ifndef RT4_JVM_JARRAY_H
#define RT4_JVM_JARRAY_H

#include <cstring>
#include <initializer_list>
#include <new>
#include <type_traits>
#include <vector>
#include "Exceptions.h"
#include "JObject.h"
#include "Ref.h"
#include "jtypes.h"

namespace jvm {

// The throws are kept out of line: building the message inside operator[] made it too big to inline,
// and every array access in the game then cost two calls.
[[noreturn]] RT4_COLD inline void throwIndexOutOfBounds(jint i) { throw ArrayIndexOutOfBoundsException(std::to_string(i)); }
[[noreturn]] RT4_COLD inline void throwNullArray() { throw NullPointerException("array is null"); }

template <typename T>
class JArrayData : public JObject {
public:
    // Java throws OutOfMemoryError (an Error, not an Exception) when an array cannot be allocated.
    explicit JArrayData(jint n) : length_(n), data_(0) {
        if (n > 0) {
            data_ = new (std::nothrow) T[n]();
            if (!data_) throw OutOfMemoryError();
        }
    }
    ~JArrayData() { delete[] data_; }
    jint length_;
    T* data_;
private:
    JArrayData(const JArrayData&);
    JArrayData& operator=(const JArrayData&);
};

template <typename T>
class JArray {
public:
    typedef T value_type;

    constexpr JArray() : d_() {}
    constexpr JArray(std::nullptr_t) : d_() {}
    // `new T[n]`
    explicit JArray(jint n) {
        if (n < 0) throw NegativeArraySizeException();
        d_ = Ref<JArrayData<T> >(new JArrayData<T>(n));
    }
    // `new T[] { a, b, c }`
    JArray(std::initializer_list<T> init) {
        d_ = Ref<JArrayData<T> >(new JArrayData<T>((jint)init.size()));
        jint i = 0;
        for (typename std::initializer_list<T>::const_iterator it = init.begin(); it != init.end(); ++it)
            d_->data_[i++] = *it;
    }

    // An existing array seen through an Object reference (see toObject/fromObject).
    explicit JArray(const Ref<JArrayData<T> >& d) : d_(d) {}

    jint length() const { return checkNull()->length_; }

    T& operator[](jint i) const {
        JArrayData<T>* d = checkNull();
#ifdef RT4_CHECKED
        if ((uint32_t)i >= (uint32_t)d->length_) throwIndexOutOfBounds(i);
#endif
        return d->data_[i];
    }

    // Always bounds-checked: for the few sites that catch AIOOBE as control flow.
    T& at(jint i) const {
        JArrayData<T>* d = checkNull();
        if ((uint32_t)i >= (uint32_t)d->length_) throwIndexOutOfBounds(i);
        return d->data_[i];
    }

    T* data() const { return d_ ? d_->data_ : 0; }
    T* begin() const { return data(); }
    T* end() const { return data() + length(); }

    // `a.clone()`: shallow, like Java.
    JArray clone() const {
        JArray c(length());
        for (jint i = 0; i < c.length(); ++i) c.d_->data_[i] = d_->data_[i];
        return c;
    }

    // Java arrays are Objects: `Object o = arr;` / `(T[]) o` / `o instanceof T[]`.
    Ref<JObject> toObject() const { return Ref<JObject>(d_.get()); }
    static bool isInstance(const Ref<JObject>& o) { return dynamic_cast<JArrayData<T>*>(o.get()) != 0; }
    static JArray fromObject(const Ref<JObject>& o) {
        if (!o) return JArray();
        JArrayData<T>* d = dynamic_cast<JArrayData<T>*>(o.get());
        if (!d) throw ClassCastException("not an array of this type");
        return JArray(Ref<JArrayData<T> >(d));
    }

    explicit operator bool() const { return (bool)d_; }
    bool operator==(const JArray& o) const { return d_ == o.d_; }
    bool operator!=(const JArray& o) const { return d_ != o.d_; }
    bool operator==(std::nullptr_t) const { return !d_; }
    bool operator!=(std::nullptr_t) const { return (bool)d_; }

private:
    JArrayData<T>* checkNull() const {
        if (!d_) throwNullArray();
        return d_.get();
    }
    Ref<JArrayData<T> > d_;
};

// `new T[a][b]` and `new T[a][b][c]`
template <typename T>
JArray<JArray<T> > newArray2D(jint a, jint b) {
    JArray<JArray<T> > r(a);
    for (jint i = 0; i < a; ++i) r[i] = JArray<T>(b);
    return r;
}
template <typename T>
JArray<JArray<JArray<T> > > newArray3D(jint a, jint b, jint c) {
    JArray<JArray<JArray<T> > > r(a);
    for (jint i = 0; i < a; ++i) r[i] = newArray2D<T>(b, c);
    return r;
}

// System.arraycopy. Overlapping copies within one array behave like memmove, as in Java.
template <typename T>
void arraycopy(const JArray<T>& src, jint srcPos, const JArray<T>& dst, jint dstPos, jint len) {
    if (!src || !dst) throw NullPointerException("arraycopy");
    if (len < 0 || srcPos < 0 || dstPos < 0 || srcPos > src.length() - len || dstPos > dst.length() - len)
        throw ArrayIndexOutOfBoundsException("arraycopy");
    if (len == 0) return;
    T* s = src.data() + srcPos;
    T* d = dst.data() + dstPos;
    if (std::is_trivially_copyable<T>::value) {
        std::memmove((void*)d, (const void*)s, sizeof(T) * (size_t)len);
    } else if (d < s) {
        for (jint i = 0; i < len; ++i) d[i] = s[i];
    } else {
        for (jint i = len - 1; i >= 0; --i) d[i] = s[i];
    }
}

// Java array covariance (`Base[] b = derivedArray;`): a new array holding the same objects. Only
// equivalent where neither array is stored into afterwards; each use is checked by hand.
template <typename Base, typename Derived>
JArray<Ref<Base> > upcastArray(const JArray<Ref<Derived> >& a) {
    if (!a) return JArray<Ref<Base> >();
    JArray<Ref<Base> > r(a.length());
    for (jint i = 0; i < a.length(); ++i) r[i] = a[i];
    return r;
}

// A Derived[] passed where a method takes Base[] (Object[] for ArrayUtils.copy/sort on JagString[],
// Node[] for HashTable.toArray on GlTile[]). The element types differ in C++, so the call sees a
// temporary Base[] copy; when the full expression ends, elements the callee changed are written
// back into the caller's array, as if it had stored into the shared Java array. Snapshot comparison
// keeps `copy(a, 1, a, 0, n)` right: the unchanged source temporary writes nothing back. Java would
// throw ArrayStoreException on a wrong-typed store; the write-back throws ClassCastException
// instead. The callee must not keep the array.
template <typename Derived, typename Base = JObject>
class CovariantArray {
public:
    explicit CovariantArray(const JArray<Ref<Derived> >& a) : orig_(a) {
        if (!a) return;
        obj_ = JArray<Ref<Base> >(a.length());
        snap_.resize((size_t)a.length());
        for (jint i = 0; i < a.length(); ++i) {
            obj_[i] = a[i];
            snap_[(size_t)i] = obj_[i].get();
        }
    }
    ~CovariantArray() noexcept(false) {
        if (!orig_) return;
        for (jint i = 0; i < obj_.length(); ++i) {
            Base* now = obj_[i].get();
            if (now == snap_[(size_t)i]) continue;
            Derived* d = now ? dynamic_cast<Derived*>(now) : 0;
            if (now && !d) throw ClassCastException("array store");
            orig_[i] = Ref<Derived>(d);
        }
    }
    operator JArray<Ref<Base> >() const { return obj_; }
    CovariantArray(const CovariantArray&) = delete;
    CovariantArray& operator=(const CovariantArray&) = delete;

private:
    JArray<Ref<Derived> > orig_;
    JArray<Ref<Base> > obj_;
    std::vector<Base*> snap_;
};

// Arrays.fill
template <typename T>
void fill(const JArray<T>& a, jint from, jint to, const T& v) {
    if (from < 0 || to > a.length() || from > to) throw ArrayIndexOutOfBoundsException("fill");
    T* p = a.data();
    for (jint i = from; i < to; ++i) p[i] = v;
}
template <typename T>
void fill(const JArray<T>& a, const T& v) { fill(a, 0, a.length(), v); }

} // namespace jvm

#endif
