// Java primitive types. Never use C++ `long`/`char` for Java values:
// C++ long is 32-bit on Windows and C++ char is 8-bit (and its sign is implementation-defined).
#ifndef RT4_JVM_JTYPES_H
#define RT4_JVM_JTYPES_H

#include <cstdint>

typedef bool     jboolean;
typedef int8_t   jbyte;
typedef uint16_t jchar;
typedef int16_t  jshort;
typedef int32_t  jint;
typedef int64_t  jlong;
typedef float    jfloat;
typedef double   jdouble;

#define JINT_MIN  ((jint)INT32_MIN)
#define JINT_MAX  ((jint)INT32_MAX)
#define JLONG_MIN ((jlong)INT64_MIN)
#define JLONG_MAX ((jlong)INT64_MAX)

static_assert(sizeof(jint) == 4 && sizeof(jlong) == 8, "Java int/long widths");
static_assert(sizeof(jfloat) == 4 && sizeof(jdouble) == 8, "IEEE float/double required");
static_assert((-1 >> 1) == -1, "arithmetic right shift on signed ints required");

#endif
