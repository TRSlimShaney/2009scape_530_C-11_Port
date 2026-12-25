// java.lang.String helpers. Game text is mostly JagString (bytes); real Java
// Strings appear in config, logging, URLs and a few UI paths, and those are
// held as std::string (UTF-8). Anything hashed with String.hashCode() must use
// the UTF-16 overload or be ASCII.
#ifndef RT4_JVM_JSTRING_H
#define RT4_JVM_JSTRING_H

#include <string>
#include "jmath.h"
#include "jtypes.h"

namespace jvm {

// java.lang.String as held by ported code: UTF-8 bytes. Java Strings are
// nullable references; where game logic tests a String against null, port that
// site to an explicit flag or an empty check. Kept as an alias so the
// representation can change in one place.
typedef std::string String;

// String.hashCode(): s[0]*31^(n-1) + ... + s[n-1], wrapping.
inline int stringHashCode(const std::u16string& s) {
    int h = 0;
    for (size_t i = 0; i < s.size(); ++i) h = iadd(imul(31, h), (int)(uint16_t)s[i]);
    return h;
}

// Same for a Latin-1 / ASCII std::string (each byte is one char, read unsigned).
inline int stringHashCodeLatin1(const std::string& s) {
    int h = 0;
    for (size_t i = 0; i < s.size(); ++i) h = iadd(imul(31, h), (int)(uint8_t)s[i]);
    return h;
}

// Integer.toString / Long.toString / String.valueOf(int|long) in base 10.
std::string toString(int v);
std::string toString(int64_t v);
// Integer.toString(v, radix) / Long.toString(v, radix): lower-case digits, leading '-'.
std::string toString(int64_t v, int radix);

std::u16string utf8ToUtf16(const std::string& s);

// One operand of a Java string concatenation (`"x" + v`), for code from tools/java2cpp.
// float/double use the C++ shortest round-trip form, which can differ from Float.toString.
inline const String& str(const String& s) { return s; }
inline String str(int v) { return toString(v); }
inline String str(int64_t v) { return toString(v); }
inline String str(int16_t v) { return toString((int)v); }
inline String str(int8_t v) { return toString((int)v); }
inline String str(bool v) { return v ? "true" : "false"; }
String str(uint16_t c);
String str(float v);
String str(double v);

// String.getBytes(ISO_8859_1): each char as one byte, '?' for chars above U+00FF.
std::string toLatin1(const String& s);
// new String(bytes, ISO_8859_1): each byte is one char.
String fromLatin1(const int8_t* bytes, int len);
std::string utf16ToUtf8(const std::u16string& s);

} // namespace jvm

#endif
