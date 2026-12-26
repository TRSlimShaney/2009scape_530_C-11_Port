// Filling, copying and sorting arrays.
#ifndef RT4_CORE_ARRAYS_H
#define RT4_CORE_ARRAYS_H

#include <algorithm>

#include "core/Array.h"


namespace rt4 {

// Sets the elements from "from" up to, not including, "to"; none when "to" doesn't come after it.
template <typename T>
void fillSpan(const Array<T>& array, int from, int to, T value) {
    if (from < to) std::fill(array.begin() + from, array.begin() + to, value);
}

// A copy with the same or another length; missing when the array is.
template <typename T>
Array<T> copyOf(const Array<T>& array) {
    return array == nullptr ? Array<T>() : array.clone();
}
template <typename T>
Array<T> copyOf(const Array<T>& array, int length) {
    Array<T> result(length);
    copyElements(array, 0, result, 0, length);
    return result;
}

// Sorts keys[from..to] and moves the values along. Elements with equal keys end up in an order that
// depends on this exact quicksort, and what is drawn first depends on that order: don't replace it.
template <typename Key, typename Value, typename Before>
void quickSort(const Array<Key>& keys, const Array<Value>& values, int from, int to, Before before) {
    if (from >= to) return;
    const int middle = (from + to) / 2;
    const Key pivot = keys[middle];
    std::swap(keys[middle], keys[to]);
    std::swap(values[middle], values[to]);
    int next = from;
    for (int i = from; i < to; i++) {
        if (before(keys[i], (Key)(pivot + (i & 1)))) {
            std::swap(keys[i], keys[next]);
            std::swap(values[i], values[next]);
            next++;
        }
    }
    std::swap(keys[to], keys[next]);
    std::swap(values[to], values[next]);
    quickSort(keys, values, from, next - 1, before);
    quickSort(keys, values, next + 1, to, before);
}

template <typename Key, typename Value>
void sortByKey(const Array<Key>& keys, const Array<Value>& values) {
    quickSort(keys, values, 0, keys.length() - 1, [](Key a, Key b) { return a < b; });
}

// The first count keys only, largest first.
template <typename Key, typename Value>
void sortByKeyDescending(const Array<Key>& keys, const Array<Value>& values, int count) {
    quickSort(keys, values, 0, count - 1, [](Key a, Key b) { return a > b; });
}

} // namespace rt4

#endif
