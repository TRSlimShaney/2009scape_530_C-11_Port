// rt4/ArrayUtils.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ArrayUtils.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ArrayUtils ------------------------------------------------------------

ArrayUtils::ArrayUtils() {
}

ArrayUtils::~ArrayUtils() {
}

// client!kg.a ([JI[JII)V
void ArrayUtils::copy(jvm::JArray<jlong> src, jint srcOff, jvm::JArray<jlong> dest, jint destOff, jint length) {
    jint end = 0;
    if (src == dest) {
        if (srcOff == destOff) {
            return;
        }
        if (destOff > srcOff && destOff < srcOff + length) {
            end = length - 1;
            jint si = srcOff + end;
            jint di = destOff + end;
            end = si - end;
            end += 3;
            while (si >= end) {
                [&]() -> jlong { jint seq1 = di--; return dest[seq1] = src[si--]; }();
                [&]() -> jlong { jint seq2 = di--; return dest[seq2] = src[si--]; }();
                [&]() -> jlong { jint seq3 = di--; return dest[seq3] = src[si--]; }();
                [&]() -> jlong { jint seq4 = di--; return dest[seq4] = src[si--]; }();
            }
            end -= 3;
            while (si >= end) {
                [&]() -> jlong { jint seq5 = di--; return dest[seq5] = src[si--]; }();
            }
            return;
        }
    }
    end = length + srcOff;
    jint unrolledEnd = end - 3;
    while (srcOff < unrolledEnd) {
        [&]() -> jlong { jint seq6 = destOff++; return dest[seq6] = src[srcOff++]; }();
        [&]() -> jlong { jint seq7 = destOff++; return dest[seq7] = src[srcOff++]; }();
        [&]() -> jlong { jint seq8 = destOff++; return dest[seq8] = src[srcOff++]; }();
        [&]() -> jlong { jint seq9 = destOff++; return dest[seq9] = src[srcOff++]; }();
    }
    end = unrolledEnd + 3;
    while (srcOff < end) {
        [&]() -> jlong { jint seq10 = destOff++; return dest[seq10] = src[srcOff++]; }();
    }
}

// client!kg.a ([II[III)V
void ArrayUtils::copy(jvm::JArray<jint> src, jint srcOff, jvm::JArray<jint> dest, jint destOff, jint length) {
    jint end = 0;
    if (src == dest) {
        if (srcOff == destOff) {
            return;
        }
        if (destOff > srcOff && destOff < srcOff + length) {
            end = length - 1;
            jint si = srcOff + end;
            jint di = destOff + end;
            end = si - end;
            end += 7;
            while (si >= end) {
                [&]() -> jint { jint seq1 = di--; return dest[seq1] = src[si--]; }();
                [&]() -> jint { jint seq2 = di--; return dest[seq2] = src[si--]; }();
                [&]() -> jint { jint seq3 = di--; return dest[seq3] = src[si--]; }();
                [&]() -> jint { jint seq4 = di--; return dest[seq4] = src[si--]; }();
                [&]() -> jint { jint seq5 = di--; return dest[seq5] = src[si--]; }();
                [&]() -> jint { jint seq6 = di--; return dest[seq6] = src[si--]; }();
                [&]() -> jint { jint seq7 = di--; return dest[seq7] = src[si--]; }();
                [&]() -> jint { jint seq8 = di--; return dest[seq8] = src[si--]; }();
            }
            end -= 7;
            while (si >= end) {
                [&]() -> jint { jint seq9 = di--; return dest[seq9] = src[si--]; }();
            }
            return;
        }
    }
    end = length + srcOff;
    jint unrolledEnd = end - 7;
    while (srcOff < unrolledEnd) {
        [&]() -> jint { jint seq10 = destOff++; return dest[seq10] = src[srcOff++]; }();
        [&]() -> jint { jint seq11 = destOff++; return dest[seq11] = src[srcOff++]; }();
        [&]() -> jint { jint seq12 = destOff++; return dest[seq12] = src[srcOff++]; }();
        [&]() -> jint { jint seq13 = destOff++; return dest[seq13] = src[srcOff++]; }();
        [&]() -> jint { jint seq14 = destOff++; return dest[seq14] = src[srcOff++]; }();
        [&]() -> jint { jint seq15 = destOff++; return dest[seq15] = src[srcOff++]; }();
        [&]() -> jint { jint seq16 = destOff++; return dest[seq16] = src[srcOff++]; }();
        [&]() -> jint { jint seq17 = destOff++; return dest[seq17] = src[srcOff++]; }();
    }
    end = unrolledEnd + 7;
    while (srcOff < end) {
        [&]() -> jint { jint seq18 = destOff++; return dest[seq18] = src[srcOff++]; }();
    }
}

// client!kg.a ([IIII)V
void ArrayUtils::fill(jvm::JArray<jint> dest, jint off, jint length, jint value) {
    jint unrolledEnd = off + length - 7;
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

// client!kg.a ([FI[FII)V
void ArrayUtils::copy(jvm::JArray<jfloat> src, jint srcOff, jvm::JArray<jfloat> dest, jint destOff, jint length) {
    if (src == dest) {
        return;
    }
    jint end = length;
    jint unrolledEnd = end - 7;
    while (srcOff < unrolledEnd) {
        [&]() -> jfloat { jint seq1 = destOff++; return dest[seq1] = src[srcOff++]; }();
        [&]() -> jfloat { jint seq2 = destOff++; return dest[seq2] = src[srcOff++]; }();
        [&]() -> jfloat { jint seq3 = destOff++; return dest[seq3] = src[srcOff++]; }();
        [&]() -> jfloat { jint seq4 = destOff++; return dest[seq4] = src[srcOff++]; }();
        [&]() -> jfloat { jint seq5 = destOff++; return dest[seq5] = src[srcOff++]; }();
        [&]() -> jfloat { jint seq6 = destOff++; return dest[seq6] = src[srcOff++]; }();
        [&]() -> jfloat { jint seq7 = destOff++; return dest[seq7] = src[srcOff++]; }();
        [&]() -> jfloat { jint seq8 = destOff++; return dest[seq8] = src[srcOff++]; }();
    }
    end = unrolledEnd + 7;
    while (srcOff < end) {
        [&]() -> jfloat { jint seq9 = destOff++; return dest[seq9] = src[srcOff++]; }();
    }
}

// client!kg.a ([SI[SII)V
void ArrayUtils::copy(jvm::JArray<jshort> src, jint srcOff, jvm::JArray<jshort> dest, jint destOff, jint length) {
    jint end = 0;
    if (src == dest) {
        if (srcOff == destOff) {
            return;
        }
        if (destOff > srcOff && destOff < srcOff + length) {
            end = length - 1;
            jint si = srcOff + end;
            jint di = destOff + end;
            end = si - end;
            end += 7;
            while (si >= end) {
                [&]() -> jshort { jint seq1 = di--; return dest[seq1] = src[si--]; }();
                [&]() -> jshort { jint seq2 = di--; return dest[seq2] = src[si--]; }();
                [&]() -> jshort { jint seq3 = di--; return dest[seq3] = src[si--]; }();
                [&]() -> jshort { jint seq4 = di--; return dest[seq4] = src[si--]; }();
                [&]() -> jshort { jint seq5 = di--; return dest[seq5] = src[si--]; }();
                [&]() -> jshort { jint seq6 = di--; return dest[seq6] = src[si--]; }();
                [&]() -> jshort { jint seq7 = di--; return dest[seq7] = src[si--]; }();
                [&]() -> jshort { jint seq8 = di--; return dest[seq8] = src[si--]; }();
            }
            end -= 7;
            while (si >= end) {
                [&]() -> jshort { jint seq9 = di--; return dest[seq9] = src[si--]; }();
            }
            return;
        }
    }
    end = length + srcOff;
    jint unrolledEnd = end - 7;
    while (srcOff < unrolledEnd) {
        [&]() -> jshort { jint seq10 = destOff++; return dest[seq10] = src[srcOff++]; }();
        [&]() -> jshort { jint seq11 = destOff++; return dest[seq11] = src[srcOff++]; }();
        [&]() -> jshort { jint seq12 = destOff++; return dest[seq12] = src[srcOff++]; }();
        [&]() -> jshort { jint seq13 = destOff++; return dest[seq13] = src[srcOff++]; }();
        [&]() -> jshort { jint seq14 = destOff++; return dest[seq14] = src[srcOff++]; }();
        [&]() -> jshort { jint seq15 = destOff++; return dest[seq15] = src[srcOff++]; }();
        [&]() -> jshort { jint seq16 = destOff++; return dest[seq16] = src[srcOff++]; }();
        [&]() -> jshort { jint seq17 = destOff++; return dest[seq17] = src[srcOff++]; }();
    }
    end = unrolledEnd + 7;
    while (srcOff < end) {
        [&]() -> jshort { jint seq18 = destOff++; return dest[seq18] = src[srcOff++]; }();
    }
}

// client!kg.a ([Ljava/lang/Object;I[Ljava/lang/Object;II)V
void ArrayUtils::copy(jvm::JArray<jvm::Ref<jvm::JObject> > src, jint srcOff, jvm::JArray<jvm::Ref<jvm::JObject> > dest, jint destOff, jint length) {
    jint end = 0;
    if (src == dest) {
        if (srcOff == destOff) {
            return;
        }
        if (destOff > srcOff && destOff < srcOff + length) {
            end = length - 1;
            jint si = srcOff + end;
            jint di = destOff + end;
            end = si - end;
            end += 7;
            while (si >= end) {
                [&]() -> jvm::Ref<jvm::JObject> { jint seq1 = di--; return dest[seq1] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { jint seq2 = di--; return dest[seq2] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { jint seq3 = di--; return dest[seq3] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { jint seq4 = di--; return dest[seq4] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { jint seq5 = di--; return dest[seq5] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { jint seq6 = di--; return dest[seq6] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { jint seq7 = di--; return dest[seq7] = src[si--]; }();
                [&]() -> jvm::Ref<jvm::JObject> { jint seq8 = di--; return dest[seq8] = src[si--]; }();
            }
            end -= 7;
            while (si >= end) {
                [&]() -> jvm::Ref<jvm::JObject> { jint seq9 = di--; return dest[seq9] = src[si--]; }();
            }
            return;
        }
    }
    end = length + srcOff;
    jint unrolledEnd = end - 7;
    while (srcOff < unrolledEnd) {
        [&]() -> jvm::Ref<jvm::JObject> { jint seq10 = destOff++; return dest[seq10] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { jint seq11 = destOff++; return dest[seq11] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { jint seq12 = destOff++; return dest[seq12] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { jint seq13 = destOff++; return dest[seq13] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { jint seq14 = destOff++; return dest[seq14] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { jint seq15 = destOff++; return dest[seq15] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { jint seq16 = destOff++; return dest[seq16] = src[srcOff++]; }();
        [&]() -> jvm::Ref<jvm::JObject> { jint seq17 = destOff++; return dest[seq17] = src[srcOff++]; }();
    }
    end = unrolledEnd + 7;
    while (srcOff < end) {
        [&]() -> jvm::Ref<jvm::JObject> { jint seq18 = destOff++; return dest[seq18] = src[srcOff++]; }();
    }
}

// client!kg.a ([III)V
void ArrayUtils::clear(jvm::JArray<jint> dest, jint off, jint length) {
    jint len = length - 7;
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

// client!nk.a (Z[J[I)V
void ArrayUtils::sort(jvm::JArray<jlong> keys, jvm::JArray<jint> values) {
    ArrayUtils::sort(keys, 0, keys.length() - 1, values);
}

// client!gj.a ([JII[II)V
void ArrayUtils::sort(jvm::JArray<jlong> keys, jint lo, jint hi, jvm::JArray<jint> values) {
    if (lo >= hi) {
        return;
    }
    jint i = lo;
    jint mid = (hi + lo) / 2;
    jlong pivotKey = keys[mid];
    keys[mid] = keys[hi];
    keys[hi] = pivotKey;
    jint pivotValue = values[mid];
    values[mid] = values[hi];
    values[hi] = pivotValue;
    for (jint j = lo; j < hi; j++) {
        if (keys[j] < pivotKey + (jlong)(j & 0x1)) {
            jlong key = keys[j];
            keys[j] = keys[i];
            keys[i] = key;
            jint value = values[j];
            values[j] = values[i];
            values[i++] = value;
        }
    }
    keys[hi] = keys[i];
    keys[i] = pivotKey;
    values[hi] = values[i];
    values[i] = pivotValue;
    ArrayUtils::sort(keys, lo, i - 1, values);
    ArrayUtils::sort(keys, i + 1, hi, values);
}

// client!ja.a ([II)[I
jvm::JArray<jint> ArrayUtils::copyOfNullable(jvm::JArray<jint> src) {
    if (src == nullptr) {
        return nullptr;
    } else {
        jvm::JArray<jint> copy = jvm::JArray<jint>(src.length());
        ArrayUtils::copy(src, 0, copy, 0, src.length());
        return copy;
    }
}

// client!vg.a (I[S)[S
jvm::JArray<jshort> ArrayUtils::copyOfNullable(jvm::JArray<jshort> src) {
    if (src == nullptr) {
        return nullptr;
    } else {
        jvm::JArray<jshort> copy = jvm::JArray<jshort>(src.length());
        ArrayUtils::copy(src, 0, copy, 0, src.length());
        return copy;
    }
}

// client!td.a ([SI)[S
jvm::JArray<jshort> ArrayUtils::copyOf(jvm::JArray<jshort> src, jint length) {
    jvm::JArray<jshort> copy = jvm::JArray<jshort>(length);
    ArrayUtils::copy(src, 0, copy, 0, length);
    return copy;
}

// client!td.a ([FI)[F
jvm::JArray<jfloat> ArrayUtils::copyOf(jvm::JArray<jfloat> src, jint length) {
    jvm::JArray<jfloat> copy = jvm::JArray<jfloat>(length);
    ArrayUtils::copy(src, 0, copy, 0, length);
    return copy;
}

// client!kd.a ([IIIII)V
void ArrayUtils::fillRange(jvm::JArray<jint> dest, jint from, jint to, jint value) {
    from--;
    jint end = to - 1;
    jint unrolledEnd = end - 7;
    while (unrolledEnd > from) {
        jint i0 = from + 1;
        dest[i0] = value;
        jint i1 = i0 + 1;
        dest[i1] = value;
        jint i2 = i1 + 1;
        dest[i2] = value;
        jint i3 = i2 + 1;
        dest[i3] = value;
        jint i4 = i3 + 1;
        dest[i4] = value;
        jint i5 = i4 + 1;
        dest[i5] = value;
        jint i6 = i5 + 1;
        dest[i6] = value;
        from = i6 + 1;
        dest[from] = value;
    }
    while (end > from) {
        from++;
        dest[from] = value;
    }
}

// client!ec.a ([Ljava/lang/Object;I[III)V
void ArrayUtils::sort(jvm::JArray<jvm::Ref<jvm::JObject> > values, jint hi, jvm::JArray<jint> keys, jint lo) {
    if (lo >= hi) {
        return;
    }
    jint mid = (lo + hi) / 2;
    jint pivotKey = keys[mid];
    jint i = lo;
    keys[mid] = keys[hi];
    keys[hi] = pivotKey;
    jvm::Ref<jvm::JObject> pivotValue = values[mid];
    values[mid] = values[hi];
    values[hi] = pivotValue;
    for (jint j = lo; j < hi; j++) {
        if ((j & 0x1) + pivotKey > keys[j]) {
            jint key = keys[j];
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
    ArrayUtils::sort(values, i - 1, keys, lo);
    ArrayUtils::sort(values, hi, keys, i + 1);
}

// client!oi.a (I[I[Ljava/lang/Object;)V
void ArrayUtils::sort(jvm::JArray<jint> keys, jvm::JArray<jvm::Ref<jvm::JObject> > values) {
    ArrayUtils::sort(values, keys.length() - 1, keys, 0);
}

// client!nj.a (IIZ[I[I)V
void ArrayUtils::sort(jint lo, jint hi, jvm::JArray<jint> keys, jvm::JArray<jint> values) {
    if (lo >= hi) {
        return;
    }
    jint mid = (hi + lo) / 2;
    jint i = lo;
    jint pivotKey = keys[mid];
    keys[mid] = keys[hi];
    keys[hi] = pivotKey;
    jint pivotValue = values[mid];
    values[mid] = values[hi];
    values[hi] = pivotValue;
    for (jint j = lo; j < hi; j++) {
        if (keys[j] > (j & 0x1) + pivotKey) {
            jint key = keys[j];
            keys[j] = keys[i];
            keys[i] = key;
            jint value = values[j];
            values[j] = values[i];
            values[i++] = value;
        }
    }
    keys[hi] = keys[i];
    keys[i] = pivotKey;
    values[hi] = values[i];
    values[i] = pivotValue;
    ArrayUtils::sort(lo, i - 1, keys, values);
    ArrayUtils::sort(i + 1, hi, keys, values);
}

// client!sh.a (I[JII[Ljava/lang/Object;)V
void ArrayUtils::sort(jint hi, jvm::JArray<jlong> keys, jint lo, jvm::JArray<jvm::Ref<jvm::JObject> > values) {
    if (lo >= hi) {
        return;
    }
    jint i = lo;
    jint mid = (lo + hi) / 2;
    jlong pivotKey = keys[mid];
    keys[mid] = keys[hi];
    keys[hi] = pivotKey;
    jvm::Ref<jvm::JObject> pivotValue = values[mid];
    values[mid] = values[hi];
    values[hi] = pivotValue;
    for (jint j = lo; j < hi; j++) {
        if (pivotKey + (jlong)(j & 0x1) > keys[j]) {
            jlong key = keys[j];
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
    ArrayUtils::sort(i - 1, keys, lo, values);
    ArrayUtils::sort(hi, keys, i + 1, values);
}

// client!ac.a ([J[Ljava/lang/Object;I)V
void ArrayUtils::sort(jvm::JArray<jlong> keys, jvm::JArray<jvm::Ref<jvm::JObject> > values) {
    ArrayUtils::sort(keys.length() - 1, keys, 0, values);
}


} // namespace rt4
