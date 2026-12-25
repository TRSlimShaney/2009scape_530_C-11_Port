#ifndef RT4_ARRAYUTILS_H
#define RT4_ARRAYUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class ArrayUtils : public jvm::JObject {
public:
    ArrayUtils();
    virtual ~ArrayUtils();

    static void copy(jvm::JArray<int64_t> src, int srcOff, jvm::JArray<int64_t> dest, int destOff, int length);
    static void copy(jvm::JArray<int> src, int srcOff, jvm::JArray<int> dest, int destOff, int length);
    static void fill(jvm::JArray<int> dest, int off, int length, int value);
    static void copy(jvm::JArray<float> src, int srcOff, jvm::JArray<float> dest, int destOff, int length);
    static void copy(jvm::JArray<int16_t> src, int srcOff, jvm::JArray<int16_t> dest, int destOff, int length);
    static void copy(jvm::JArray<jvm::Ref<jvm::JObject> > src, int srcOff, jvm::JArray<jvm::Ref<jvm::JObject> > dest, int destOff, int length);
    static void clear(jvm::JArray<int> dest, int off, int length);
    static void sort(jvm::JArray<int64_t> keys, jvm::JArray<int> values);
    static void sort(jvm::JArray<int64_t> keys, int lo, int hi, jvm::JArray<int> values);
    static jvm::JArray<int> copyOfNullable(jvm::JArray<int> src);
    static jvm::JArray<int16_t> copyOfNullable(jvm::JArray<int16_t> src);
    static jvm::JArray<int16_t> copyOf(jvm::JArray<int16_t> src, int length);
    static jvm::JArray<float> copyOf(jvm::JArray<float> src, int length);
    static void fillRange(jvm::JArray<int> dest, int from, int to, int value);
    static void sort(jvm::JArray<jvm::Ref<jvm::JObject> > values, int hi, jvm::JArray<int> keys, int lo);
    static void sort(jvm::JArray<int> keys, jvm::JArray<jvm::Ref<jvm::JObject> > values);
    static void sort(int lo, int hi, jvm::JArray<int> keys, jvm::JArray<int> values);
    static void sort(int hi, jvm::JArray<int64_t> keys, int lo, jvm::JArray<jvm::Ref<jvm::JObject> > values);
    static void sort(jvm::JArray<int64_t> keys, jvm::JArray<jvm::Ref<jvm::JObject> > values);
};

} // namespace rt4

#endif
