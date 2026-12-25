#ifndef RT4_ARRAYUTILS_H
#define RT4_ARRAYUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class ArrayUtils : public jvm::JObject {
public:
    ArrayUtils();
    virtual ~ArrayUtils();

    static void copy(JArray<int64_t> src, int srcOff, JArray<int64_t> dest, int destOff, int length);
    static void copy(JArray<int> src, int srcOff, JArray<int> dest, int destOff, int length);
    static void fill(JArray<int> dest, int off, int length, int value);
    static void copy(JArray<float> src, int srcOff, JArray<float> dest, int destOff, int length);
    static void copy(JArray<int16_t> src, int srcOff, JArray<int16_t> dest, int destOff, int length);
    static void copy(JArray<Ref<jvm::JObject>> src, int srcOff, JArray<Ref<jvm::JObject>> dest, int destOff, int length);
    static void clear(JArray<int> dest, int off, int length);
    static void sort(JArray<int64_t> keys, JArray<int> values);
    static void sort(JArray<int64_t> keys, int lo, int hi, JArray<int> values);
    static JArray<int> copyOfNullable(JArray<int> src);
    static JArray<int16_t> copyOfNullable(JArray<int16_t> src);
    static JArray<int16_t> copyOf(JArray<int16_t> src, int length);
    static JArray<float> copyOf(JArray<float> src, int length);
    static void fillRange(JArray<int> dest, int from, int to, int value);
    static void sort(JArray<Ref<jvm::JObject>> values, int hi, JArray<int> keys, int lo);
    static void sort(JArray<int> keys, JArray<Ref<jvm::JObject>> values);
    static void sort(int lo, int hi, JArray<int> keys, JArray<int> values);
    static void sort(int hi, JArray<int64_t> keys, int lo, JArray<Ref<jvm::JObject>> values);
    static void sort(JArray<int64_t> keys, JArray<Ref<jvm::JObject>> values);
};

} // namespace rt4

#endif
