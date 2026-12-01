#include <chrono>
#include <cstdio>
#include <mutex>
#include "Exceptions.h"
#include "JRandom.h"
#include "JString.h"
#include "JSystem.h"

namespace jvm {

// ---- JSystem ----------------------------------------------------------------
jlong currentTimeMillis() {
    using namespace std::chrono;
    return (jlong)duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

jlong nanoTime() {
    using namespace std::chrono;
    return (jlong)duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
}

// ---- JRandom ----------------------------------------------------------------
namespace {
// Java's own seedUniquifier sequence, mixed with nanoTime.
jlong nextSeedUniquifier() {
    static std::mutex m;
    static jlong uniquifier = 8682522807148012LL;
    std::lock_guard<std::mutex> l(m);
    uniquifier = lmul(uniquifier, 1181783497276652981LL);
    return uniquifier;
}

std::mutex& mathRandomLock() { static std::mutex m; return m; }
JRandom*& mathRandomGen() { static JRandom* r = 0; return r; }
} // namespace

JRandom::JRandom() { setSeed(nextSeedUniquifier() ^ nanoTime()); }

jdouble mathRandom() {
    std::lock_guard<std::mutex> l(mathRandomLock());
    JRandom*& r = mathRandomGen();
    if (!r) r = new JRandom();
    return r->nextDouble();
}

void seedMathRandom(jlong seed) {
    std::lock_guard<std::mutex> l(mathRandomLock());
    JRandom*& r = mathRandomGen();
    if (!r) r = new JRandom(seed);
    else r->setSeed(seed);
}

// ---- JString ----------------------------------------------------------------
std::string toString(jint v) { return toString((jlong)v, 10); }
std::string toString(jlong v) { return toString(v, 10); }

std::string toString(jlong v, jint radix) {
    if (radix < 2 || radix > 36) radix = 10;
    if (v == 0) return "0";
    // Work with negative values so that MIN_VALUE needs no special case.
    bool neg = v < 0;
    jlong n = neg ? v : -v;
    char buf[66];
    int pos = 66;
    while (n != 0) {
        jint digit = (jint)-(n % radix);
        buf[--pos] = (char)(digit < 10 ? '0' + digit : 'a' + digit - 10);
        n /= radix;
    }
    if (neg) buf[--pos] = '-';
    return std::string(buf + pos, buf + 66);
}

std::u16string utf8ToUtf16(const std::string& s) {
    std::u16string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        uint32_t c = (uint8_t)s[i];
        int extra = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
        if (extra) c &= (0x3F >> extra);
        if (i + extra >= s.size()) { out.push_back(0xFFFD); break; }  // truncated sequence
        for (int k = 1; k <= extra; ++k) c = (c << 6) | ((uint8_t)s[i + k] & 0x3F);
        i += 1 + extra;
        if (c >= 0x10000) {
            c -= 0x10000;
            out.push_back((char16_t)(0xD800 + (c >> 10)));
            out.push_back((char16_t)(0xDC00 + (c & 0x3FF)));
        } else {
            out.push_back((char16_t)c);
        }
    }
    return out;
}

std::string toLatin1(const String& s) {
    std::u16string u = utf8ToUtf16(s);
    std::string out;
    out.reserve(u.size());
    for (size_t i = 0; i < u.size(); ++i) {
        char16_t c = u[i];
        // a surrogate pair is one unmappable code point: Java emits a single '?'
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < u.size() && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000) ++i;
        out.push_back(c <= 0xFF ? (char)(unsigned char)c : '?');
    }
    return out;
}

String fromLatin1(const jbyte* bytes, jint len) {
    std::u16string u;
    u.reserve((size_t)len);
    for (jint i = 0; i < len; ++i) u.push_back((char16_t)(uint8_t)bytes[i]);
    return utf16ToUtf8(u);
}

std::string utf16ToUtf8(const std::u16string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        uint32_t c = s[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < s.size() && s[i + 1] >= 0xDC00 && s[i + 1] < 0xE000) {
            c = 0x10000 + ((c - 0xD800) << 10) + (s[++i] - 0xDC00);
        }
        if (c < 0x80) {
            out.push_back((char)c);
        } else if (c < 0x800) {
            out.push_back((char)(0xC0 | (c >> 6)));
            out.push_back((char)(0x80 | (c & 0x3F)));
        } else if (c < 0x10000) {
            out.push_back((char)(0xE0 | (c >> 12)));
            out.push_back((char)(0x80 | ((c >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (c & 0x3F)));
        } else {
            out.push_back((char)(0xF0 | (c >> 18)));
            out.push_back((char)(0x80 | ((c >> 12) & 0x3F)));
            out.push_back((char)(0x80 | ((c >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (c & 0x3F)));
        }
    }
    return out;
}

String str(jchar c) { return utf16ToUtf8(std::u16string(1, (char16_t)c)); }

String str(jfloat v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.9g", (double)v);
    return buf;
}

String str(jdouble v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.17g", v);
    return buf;
}

void printStackTrace(const Throwable& t) {
    std::fprintf(stderr, "%s\n", t.what());
}

} // namespace jvm
