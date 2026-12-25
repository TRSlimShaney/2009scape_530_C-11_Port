#include "rt4/ArrayUtils.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

ArrayUtils::ArrayUtils() {
}

ArrayUtils::~ArrayUtils() {
}

void ArrayUtils::copy(jvm::JArray<int64_t> src, int srcOff, jvm::JArray<int64_t> dest, int destOff, int length) {
    int end = 0;
    if (src == dest) {
        if (srcOff == destOff) {
            return;
        }
        if (destOff > srcOff && destOff < srcOff + length) {
            end = length - 1;
            int si = srcOff + end;
            int di = destOff + end;
            end = si - end;
            end += 3;
            while (si >= end) {
                [&]() -> int64_t { int seq1 = di--; return dest[seq1] = src[si--]; }();
                [&]() -> int64_t { int seq2 = di--; return dest[seq2] = src[si--]; }();
                [&]() -> int64_t { int seq3 = di--; return dest[seq3] = src[si--]; }();
                [&]() -> int64_t { int seq4 = di--; return dest[seq4] = src[si--]; }();
            }
            end -= 3;
            while (si >= end) {
                [&]() -> int64_t { int seq5 = di--; return dest[seq5] = src[si--]; }();
            }
            return;
        }
    }
    end = length + srcOff;
    int unrolledEnd = end - 3;
    while (srcOff < unrolledEnd) {
        [&]() -> int64_t { int seq6 = destOff++; return dest[seq6] = src[srcOff++]; }();
        [&]() -> int64_t { int seq7 = destOff++; return dest[seq7] = src[srcOff++]; }();
        [&]() -> int64_t { int seq8 = destOff++; return dest[seq8] = src[srcOff++]; }();
        [&]() -> int64_t { int seq9 = destOff++; return dest[seq9] = src[srcOff++]; }();
    }
    end = unrolledEnd + 3;
    while (srcOff < end) {
        [&]() -> int64_t { int seq10 = destOff++; return dest[seq10] = src[srcOff++]; }();
    }
}

void ArrayUtils::copy(jvm::JArray<int> src, int srcOff, jvm::JArray<int> dest, int destOff, int length) {
    int end = 0;
    if (src == dest) {
        if (srcOff == destOff) {
            return;
        }
        if (destOff > srcOff && destOff < srcOff + length) {
            end = length - 1;
            int si = srcOff + end;
            int di = destOff + end;
            end = si - end;
            end += 7;
            while (si >= end) {
                [&]() -> int { int seq1 = di--; return dest[seq1] = src[si--]; }();
                [&]() -> int { int seq2 = di--; return dest[seq2] = src[si--]; }();
                [&]() -> int { int seq3 = di--; return dest[seq3] = src[si--]; }();
                [&]() -> int { int seq4 = di--; return dest[seq4] = src[si--]; }();
                [&]() -> int { int seq5 = di--; return dest[seq5] = src[si--]; }();
                [&]() -> int { int seq6 = di--; return dest[seq6] = src[si--]; }();
                [&]() -> int { int seq7 = di--; return dest[seq7] = src[si--]; }();
                [&]() -> int { int seq8 = di--; return dest[seq8] = src[si--]; }();
            }
            end -= 7;
            while (si >= end) {
                [&]() -> int { int seq9 = di--; return dest[seq9] = src[si--]; }();
            }
            return;
        }
    }
    end = length + srcOff;
    int unrolledEnd = end - 7;
    while (srcOff < unrolledEnd) {
        [&]() -> int { int seq10 = destOff++; return dest[seq10] = src[srcOff++]; }();
        [&]() -> int { int seq11 = destOff++; return dest[seq11] = src[srcOff++]; }();
        [&]() -> int { int seq12 = destOff++; return dest[seq12] = src[srcOff++]; }();
        [&]() -> int { int seq13 = destOff++; return dest[seq13] = src[srcOff++]; }();
        [&]() -> int { int seq14 = destOff++; return dest[seq14] = src[srcOff++]; }();
        [&]() -> int { int seq15 = destOff++; return dest[seq15] = src[srcOff++]; }();
        [&]() -> int { int seq16 = destOff++; return dest[seq16] = src[srcOff++]; }();
        [&]() -> int { int seq17 = destOff++; return dest[seq17] = src[srcOff++]; }();
    }
    end = unrolledEnd + 7;
    while (srcOff < end) {
        [&]() -> int { int seq18 = destOff++; return dest[seq18] = src[srcOff++]; }();
    }
}

void ArrayUtils::fill(jvm::JArray<int> dest, int off, int length, int value) {
    int unrolledEnd = off + length - 7;
    while (off < unrolledEnd) {
        dest[off++] = value;
        dest[off++] = value;
        dest[off++] = value;
        dest[off++] = value;
        dest[off++] = value;
        dest[off++] = value;
        dest[off++] = value;
        dest[off++] = value;
    }
    unrolledEnd += 7;
    while (off < unrolledEnd) {
        dest[off++] = value;
    }
}

void ArrayUtils::copy(jvm::JArray<float> src, int srcOff, jvm::JArray<float> dest, int destOff, int length) {
    if (src == dest) {
        return;
    }
    int end = length;
    int unrolledEnd = end - 7;
    while (srcOff < unrolledEnd) {
        [&]() -> float { int seq1 = destOff++; return dest[seq1] = src[srcOff++]; }();
        [&]() -> float { int seq2 = destOff++; return dest[seq2] = src[srcOff++]; }();
        [&]() -> float { int seq3 = destOff++; return dest[seq3] = src[srcOff++]; }();
        [&]() -> float { int seq4 = destOff++; return dest[seq4] = src[srcOff++]; }();
        [&]() -> float { int seq5 = destOff++; return dest[seq5] = src[srcOff++]; }();
        [&]() -> float { int seq6 = destOff++; return dest[seq6] = src[srcOff++]; }();
        [&]() -> float { int seq7 = destOff++; return dest[seq7] = src[srcOff++]; }();
        [&]() -> float { int seq8 = destOff++; return dest[seq8] = src[srcOff++]; }();
    }
    end = unrolledEnd + 7;
    while (srcOff < end) {
        [&]() -> float { int seq9 = destOff++; return dest[seq9] = src[srcOff++]; }();
    }
}

void ArrayUtils::copy(jvm::JArray<int16_t> src, int srcOff, jvm::JArray<int16_t> dest, int destOff, int length) {
    int end = 0;
    if (src == dest) {
        if (srcOff == destOff) {
            return;
        }
        if (destOff > srcOff && destOff < srcOff + length) {
            end = length - 1;
            int si = srcOff + end;
            int di = destOff + end;
            end = si - end;
            end += 7;
            while (si >= end) {
                [&]() -> int16_t { int seq1 = di--; return dest[seq1] = src[si--]; }();
                [&]() -> int16_t { int seq2 = di--; return dest[seq2] = src[si--]; }();
                [&]() -> int16_t { int seq3 = di--; return dest[seq3] = src[si--]; }();
                [&]() -> int16_t { int seq4 = di--; return dest[seq4] = src[si--]; }();
                [&]() -> int16_t { int seq5 = di--; return dest[seq5] = src[si--]; }();
                [&]() -> int16_t { int seq6 = di--; return dest[seq6] = src[si--]; }();
                [&]() -> int16_t { int seq7 = di--; return dest[seq7] = src[si--]; }();
                [&]() -> int16_t { int seq8 = di--; return dest[seq8] = src[si--]; }();
            }
            end -= 7;
            while (si >= end) {
                [&]() -> int16_t { int seq9 = di--; return dest[seq9] = src[si--]; }();
            }
            return;
        }
    }
    end = length + srcOff;
    int unrolledEnd = end - 7;
    while (srcOff < unrolledEnd) {
        [&]() -> int16_t { int seq10 = destOff++; return dest[seq10] = src[srcOff++]; }();
        [&]() -> int16_t { int seq11 = destOff++; return dest[seq11] = src[srcOff++]; }();
        [&]() -> int16_t { int seq12 = destOff++; return dest[seq12] = src[srcOff++]; }();
        [&]() -> int16_t { int seq13 = destOff++; return dest[seq13] = src[srcOff++]; }();
        [&]() -> int16_t { int seq14 = destOff++; return dest[seq14] = src[srcOff++]; }();
        [&]() -> int16_t { int seq15 = destOff++; return dest[seq15] = src[srcOff++]; }();
        [&]() -> int16_t { int seq16 = destOff++; return dest[seq16] = src[srcOff++]; }();
        [&]() -> int16_t { int seq17 = destOff++; return dest[seq17] = src[srcOff++]; }();
    }
    end = unrolledEnd + 7;
    while (srcOff < end) {
        [&]() -> int16_t { int seq18 = destOff++; return dest[seq18] = src[srcOff++]; }();
    }
}

void ArrayUtils::copy(jvm::JArray<jvm::Ref<jvm::JObject> > src, int srcOff, jvm::JArray<jvm::Ref<jvm::JObject> > dest, int destOff, int length) {
    int end = 0;
    if (src == dest) {
        if (srcOff == destOff) {
            return;
        }
        if (destOff > srcOff && destOff < srcOff + length) {
            end = length - 1;
            int si = srcOff + end;
            int di = destOff + end;
            end = si - end;
            end += 7;
            while (si >= end) {
                [&]() -> jvm::Ref<jvm::JObject> { int seq1 = di--; return dest[seq1] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { int seq2 = di--; return dest[seq2] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { int seq3 = di--; return dest[seq3] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { int seq4 = di--; return dest[seq4] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { int seq5 = di--; return dest[seq5] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { int seq6 = di--; return dest[seq6] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { int seq7 = di--; return dest[seq7] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { int seq8 = di--; return dest[seq8] = src[si--]; }();
            }
            end -= 7;
            while (si >= end) {
                [&]() -> jvm::Ref<jvm::JObject> { int seq9 = di--; return dest[seq9] = src[si--]; }();
            }
            return;
        }
    }
    end = length + srcOff;
    int unrolledEnd = end - 7;
    while (srcOff < unrolledEnd) {
        [&]() -> jvm::Ref<jvm::JObject> { int seq10 = destOff++; return dest[seq10] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { int seq11 = destOff++; return dest[seq11] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { int seq12 = destOff++; return dest[seq12] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { int seq13 = destOff++; return dest[seq13] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { int seq14 = destOff++; return dest[seq14] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { int seq15 = destOff++; return dest[seq15] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { int seq16 = destOff++; return dest[seq16] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { int seq17 = destOff++; return dest[seq17] = src[srcOff++]; }();
    }
    end = unrolledEnd + 7;
    while (srcOff < end) {
        [&]() -> jvm::Ref<jvm::JObject> { int seq18 = destOff++; return dest[seq18] = src[srcOff++]; }();
    }
}

void ArrayUtils::clear(jvm::JArray<int> dest, int off, int length) {
    int len = length - 7;
    while (off < len) {
        dest[off++] = 0;
        dest[off++] = 0;
        dest[off++] = 0;
        dest[off++] = 0;
        dest[off++] = 0;
        dest[off++] = 0;
        dest[off++] = 0;
        dest[off++] = 0;
    }
    len += 7;
    while (off < len) {
        dest[off++] = 0;
    }
}

void ArrayUtils::sort(jvm::JArray<int64_t> keys, jvm::JArray<int> values) {
    sort(keys, 0, keys.length() - 1, values);
}

void ArrayUtils::sort(jvm::JArray<int64_t> keys, int lo, int hi, jvm::JArray<int> values) {
    if (lo >= hi) {
        return;
    }
    int i = lo;
    int mid = (hi + lo) / 2;
    int64_t pivotKey = keys[mid];
    keys[mid] = keys[hi];
    keys[hi] = pivotKey;
    int pivotValue = values[mid];
    values[mid] = values[hi];
    values[hi] = pivotValue;
    for (int j = lo; j < hi; j++) {
        if (keys[j] < pivotKey + (int64_t)(j & 0x1)) {
            int64_t key = keys[j];
            keys[j] = keys[i];
            keys[i] = key;
            int value = values[j];
            values[j] = values[i];
            values[i++] = value;
        }
    }
    keys[hi] = keys[i];
    keys[i] = pivotKey;
    values[hi] = values[i];
    values[i] = pivotValue;
    sort(keys, lo, i - 1, values);
    sort(keys, i + 1, hi, values);
}

jvm::JArray<int> ArrayUtils::copyOfNullable(jvm::JArray<int> src) {
    if (src == nullptr) {
        return nullptr;
    } else {
        jvm::JArray<int> copy = jvm::JArray<int>(src.length());
        ArrayUtils::copy(src, 0, copy, 0, src.length());
        return copy;
    }
}

jvm::JArray<int16_t> ArrayUtils::copyOfNullable(jvm::JArray<int16_t> src) {
    if (src == nullptr) {
        return nullptr;
    } else {
        jvm::JArray<int16_t> copy = jvm::JArray<int16_t>(src.length());
        ArrayUtils::copy(src, 0, copy, 0, src.length());
        return copy;
    }
}

jvm::JArray<int16_t> ArrayUtils::copyOf(jvm::JArray<int16_t> src, int length) {
    jvm::JArray<int16_t> copy = jvm::JArray<int16_t>(length);
    ArrayUtils::copy(src, 0, copy, 0, length);
    return copy;
}

jvm::JArray<float> ArrayUtils::copyOf(jvm::JArray<float> src, int length) {
    jvm::JArray<float> copy = jvm::JArray<float>(length);
    ArrayUtils::copy(src, 0, copy, 0, length);
    return copy;
}

void ArrayUtils::fillRange(jvm::JArray<int> dest, int from, int to, int value) {
    from--;
    int end = to - 1;
    int unrolledEnd = end - 7;
    while (unrolledEnd > from) {
        int i0 = from + 1;
        dest[i0] = value;
        int i1 = i0 + 1;
        dest[i1] = value;
        int i2 = i1 + 1;
        dest[i2] = value;
        int i3 = i2 + 1;
        dest[i3] = value;
        int i4 = i3 + 1;
        dest[i4] = value;
        int i5 = i4 + 1;
        dest[i5] = value;
        int i6 = i5 + 1;
        dest[i6] = value;
        from = i6 + 1;
        dest[from] = value;
    }
    while (end > from) {
        from++;
        dest[from] = value;
    }
}

void ArrayUtils::sort(jvm::JArray<jvm::Ref<jvm::JObject> > values, int hi, jvm::JArray<int> keys, int lo) {
    if (lo >= hi) {
        return;
    }
    int mid = (lo + hi) / 2;
    int pivotKey = keys[mid];
    int i = lo;
    keys[mid] = keys[hi];
    keys[hi] = pivotKey;
    jvm::Ref<jvm::JObject> pivotValue = values[mid];
    values[mid] = values[hi];
    values[hi] = pivotValue;
    for (int j = lo; j < hi; j++) {
        if ((j & 0x1) + pivotKey > keys[j]) {
            int key = keys[j];
            keys[j] = keys[i];
            keys[i] = key;
            jvm::Ref<jvm::JObject> value = values[j];
            values[j] = values[i];
            values[i++] = value;
        }
    }
    keys[hi] = keys[i];
    keys[i] = pivotKey;
    values[hi] = values[i];
    values[i] = pivotValue;
    sort(values, i - 1, keys, lo);
    sort(values, hi, keys, i + 1);
}

void ArrayUtils::sort(jvm::JArray<int> keys, jvm::JArray<jvm::Ref<jvm::JObject> > values) {
    sort(values, keys.length() - 1, keys, 0);
}

void ArrayUtils::sort(int lo, int hi, jvm::JArray<int> keys, jvm::JArray<int> values) {
    if (lo >= hi) {
        return;
    }
    int mid = (hi + lo) / 2;
    int i = lo;
    int pivotKey = keys[mid];
    keys[mid] = keys[hi];
    keys[hi] = pivotKey;
    int pivotValue = values[mid];
    values[mid] = values[hi];
    values[hi] = pivotValue;
    for (int j = lo; j < hi; j++) {
        if (keys[j] > (j & 0x1) + pivotKey) {
            int key = keys[j];
            keys[j] = keys[i];
            keys[i] = key;
            int value = values[j];
            values[j] = values[i];
            values[i++] = value;
        }
    }
    keys[hi] = keys[i];
    keys[i] = pivotKey;
    values[hi] = values[i];
    values[i] = pivotValue;
    sort(lo, i - 1, keys, values);
    sort(i + 1, hi, keys, values);
}

void ArrayUtils::sort(int hi, jvm::JArray<int64_t> keys, int lo, jvm::JArray<jvm::Ref<jvm::JObject> > values) {
    if (lo >= hi) {
        return;
    }
    int i = lo;
    int mid = (lo + hi) / 2;
    int64_t pivotKey = keys[mid];
    keys[mid] = keys[hi];
    keys[hi] = pivotKey;
    jvm::Ref<jvm::JObject> pivotValue = values[mid];
    values[mid] = values[hi];
    values[hi] = pivotValue;
    for (int j = lo; j < hi; j++) {
        if (pivotKey + (int64_t)(j & 0x1) > keys[j]) {
            int64_t key = keys[j];
            keys[j] = keys[i];
            keys[i] = key;
            jvm::Ref<jvm::JObject> value = values[j];
            values[j] = values[i];
            values[i++] = value;
        }
    }
    keys[hi] = keys[i];
    keys[i] = pivotKey;
    values[hi] = values[i];
    values[i] = pivotValue;
    sort(i - 1, keys, lo, values);
    sort(hi, keys, i + 1, values);
}

void ArrayUtils::sort(jvm::JArray<int64_t> keys, jvm::JArray<jvm::Ref<jvm::JObject> > values) {
    sort(keys.length() - 1, keys, 0, values);
}

} // namespace rt4
