// Differential test of src/jvm against tests/golden/jvm_shim.txt
// (produced by tools/java-oracle/JvmShimOracle.java; keep the two in lockstep).
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>


#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Random.h"
#include "jvm/JString.h"
#include "jvm/Monitor.h"

using namespace jvm;
using namespace rt4;

// What the game does not need of the Java arithmetic, so that every expected line can be checked.
namespace {
inline int iadd(int a, int b) { return (int)((uint32_t)a + (uint32_t)b); }
inline int isub(int a, int b) { return (int)((uint32_t)a - (uint32_t)b); }
inline int imul(int a, int b) { return (int)((uint32_t)a * (uint32_t)b); }
inline int ineg(int a)         { return (int)(0u - (uint32_t)a); }
inline int64_t ladd(int64_t a, int64_t b) { return (int64_t)((uint64_t)a + (uint64_t)b); }
inline int64_t lsub(int64_t a, int64_t b) { return (int64_t)((uint64_t)a - (uint64_t)b); }
inline int64_t lmul(int64_t a, int64_t b) { return (int64_t)((uint64_t)a * (uint64_t)b); }
inline int64_t lneg(int64_t a)          { return (int64_t)(0ull - (uint64_t)a); }
inline int64_t lrem(int64_t a, int64_t b) {
    if (b == 0) throw ArithmeticException("/ by zero");
    if (b == -1) return 0;
    return a % b;
}
inline int64_t lshl(int64_t a, int n)  { return (int64_t)((uint64_t)a << (n & 63)); }
inline int64_t lshr(int64_t a, int n)  { return a >> (n & 63); }
inline uint16_t  i2c(int v) { return (uint16_t)(uint32_t)v; }
inline int16_t i2s(int v) { return (int16_t)(uint16_t)(uint32_t)v; }
inline int   l2i(int64_t v) { return (int)(uint32_t)(uint64_t)v; }
inline int64_t d2l(double v) {
    if (v != v) return 0;
    if (v >= 9223372036854775807.0) return INT64_MAX;
    if (v <= -9223372036854775808.0) return INT64_MIN;
    return (int64_t)v;
}
inline int64_t f2l(float v) { return d2l((double)v); }
inline int64_t doubleToRawLongBits(double d) { int64_t l; std::memcpy(&l, &d, 8); return l; }
inline double longBitsToDouble(int64_t l)    { double d; std::memcpy(&d, &l, 8); return d; }
inline int  iabs(int a)  { return a < 0 ? ineg(a) : a; }   // abs(MIN) == MIN
inline int64_t labs(int64_t a) { return a < 0 ? lneg(a) : a; }
inline int8_t  i2b(int v) { return (int8_t)(uint8_t)(uint32_t)v; }
inline int stringHashCode(const std::u16string& s) {
    int h = 0;
    for (size_t i = 0; i < s.size(); ++i) h = iadd(imul(31, h), (int)(uint16_t)s[i]);
    return h;
}
} // namespace

static std::ostringstream out;
static void p(const std::string& s) { out << s << '\n'; }
static std::string S(int64_t v) { return std::to_string((long long)v); }

static const int IV[] = {0, 1, -1, 2, 7, 31, 32, 33, 63, 64, 65, -33, INT32_MIN, INT32_MAX,
                          INT32_MIN + 1, 123456789, -987654321, 0x7f, 0x80, 0xff, 0x8000, 0xffff, 0x10000};
static const int64_t LV[] = {0LL, 1LL, -1LL, 2LL, 31LL, 32LL, 63LL, 64LL, 65LL, -65LL, INT64_MIN, INT64_MAX,
                           INT64_MIN + 1, 0x123456789ABCDEFLL, -0x0FEDCBA987654321LL, 0xFFFFFFFFLL, 0x80000000LL,
                           (int64_t)INT32_MIN};
static const int64_t SEEDS[] = {0LL, 1LL, 42LL, -1LL, 0x123456789ABCDEFLL, INT64_MIN, INT64_MAX, 0x5DEECE66DLL};
static const int BOUNDS[] = {1, 2, 3, 7, 10, 100, 128, 1000, 1 << 30, 0x40000001, 0x55555555, INT32_MAX};

static std::vector<double> doubles() {
    std::vector<double> v = {0.0, -0.0, 0.5, -0.5, 1.5, -1.5, 2147483647.0, 2147483647.5, 2147483648.0,
                              -2147483648.0, -2147483648.5, -2147483649.0, 1e10, -1e10, 1e19, -1e19,
                              9.223372036854775807E18, -9.223372036854775808E18};
    v.push_back(longBitsToDouble(0x7ff8000000000000LL));  // NaN
    v.push_back(longBitsToDouble(0x7ff0000000000000LL));  // +inf
    v.push_back(longBitsToDouble((int64_t)0xfff0000000000000ULL));  // -inf
    v.push_back(longBitsToDouble(1));                     // Double.MIN_VALUE
    v.push_back(16777217.0);
    v.push_back(3.9999999);
    return v;
}

static void generate() {
    p("# random");
    for (int64_t seed : SEEDS) {
        Random r(seed);
        std::string b = "seed " + S(seed) + ":";
        for (int i = 0; i < 4; i++) b += " " + S(r.nextInt());
        for (int bound : BOUNDS) for (int i = 0; i < 3; i++) b += " " + S(r.nextInt(bound));
        b += " " + S(r.nextLong());
        b += " " + S(r.nextBoolean() ? 1 : 0);
        b += " " + S(bitsOf(r.nextFloat()));
        b += " " + S(doubleToRawLongBits(r.nextDouble()));
        int8_t bytes[7];
        for (int i = 0, bits = 0; i < 7; i++, bits >>= 8) {
            if (i % 4 == 0) bits = r.nextInt();
            bytes[i] = (int8_t)bits;
        }
        for (int8_t x : bytes) b += " " + S(x);
        r.setSeed(seed ^ 0x1234);
        b += " " + S(r.nextInt(1000));
        p(b);
    }

    p("# hash");
    const char* strs[] = {"", "a", "hello", "RuneScape", "The quick brown fox jumps over the lazy dog",
                          "h\xC3\xA9llo \xE2\x82\xAC \xF0\x9F\x98\x80",
                          "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz"};
    for (const char* c : strs) {
        std::u16string u = utf8ToUtf16(c);
        p("hash " + S((int64_t)u.size()) + " " + S(stringHashCode(u)));
    }

    p("# int");
    for (int a : IV) for (int b : IV) {
        std::string s = "i " + S(a) + " " + S(b) + ":";
        s += " " + S(iadd(a, b)) + " " + S(isub(a, b)) + " " + S(imul(a, b));
        s += " " + (b == 0 ? std::string("x") : S(divide(a, b)));
        s += " " + (b == 0 ? std::string("x") : S(modulo(a, b)));
        s += " " + S(shl(a, b)) + " " + S(shr(a, b)) + " " + S(ushr(a, b));
        p(s);
    }
    for (int a : IV)
        p("ic " + S(a) + ": " + S(ineg(a)) + " " + S(iabs(a)) + " " + S(i2b(a)) + " " + S(i2c(a)) + " " + S(i2s(a)));

    p("# long");
    for (int64_t a : LV) for (int64_t b : LV) {
        std::string s = "l " + S(a) + " " + S(b) + ":";
        s += " " + S(ladd(a, b)) + " " + S(lsub(a, b)) + " " + S(lmul(a, b));
        s += " " + (b == 0 ? std::string("x") : S(divide64(a, b)));
        s += " " + (b == 0 ? std::string("x") : S(lrem(a, b)));
        int n = l2i(b);
        s += " " + S(lshl(a, n)) + " " + S(lshr(a, n)) + " " + S(ushr64(a, n));
        p(s);
    }
    for (int64_t a : LV)
        p("lc " + S(a) + ": " + S(lneg(a)) + " " + S(labs(a)) + " " + S(l2i(a)) + " " + toString(a, 2) + " " +
          toString(a, 16) + " " + toString(a, 36));

    p("# float");
    for (double d : doubles()) {
        float f = (float)d;
        p("d " + S(doubleToRawLongBits(d)) + ": " + S(truncToInt(d)) + " " + S(d2l(d)) + " " + S(truncToInt(f)) + " " + S(f2l(f)) +
          " " + S(bitsOf(f)));
    }
}

// ---- non-golden checks -------------------------------------------------------
static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #cond, __FILE__, __LINE__); ++failures; } } while (0)

struct Counted : Object {
    static int live;
    Counted() { ++live; }
    ~Counted() { --live; }
};
int Counted::live = 0;
struct Derived : Counted {};

static void selfChecks() {
    // Ref lifetime
    {
        Ref<Counted> a = makeRef<Counted>();
        Ref<Counted> b = a;
        CHECK(Counted::live == 1 && a->references() == 2);
        a = nullptr;
        CHECK(Counted::live == 1);
    }
    CHECK(Counted::live == 0);
    {
        Ref<Counted> d = makeRef<Derived>();
        CHECK(instanceOf<Derived>(d));
        CHECK(castRef<Derived>(d) != nullptr);
        bool threw = false;
        try { castRef<Derived>(makeRef<Counted>()); } catch (ClassCastException&) { threw = true; }
        CHECK(threw);
    }
    CHECK(Counted::live == 0);

    // Array
    Array<int> a(5);
    CHECK(a.length() == 5 && a[4] == 0);
    Array<int> b = {1, 2, 3, 4, 5};
    copyElements(b, 0, b, 1, 4);  // overlapping, like Java
    CHECK(b[0] == 1 && b[1] == 1 && b[2] == 2 && b[4] == 4);
    bool threw = false;
    try { a.at(5); } catch (ArrayIndexOutOfBoundsException&) { threw = true; }
    CHECK(threw);
    threw = false;
    try { Array<int> n; n.length(); } catch (NullPointerException&) { threw = true; }
    CHECK(threw);
    Array<Array<Array<int> > > c = newArray3D<int>(2, 3, 4);
    CHECK(c[1][2].length() == 4);
    Array<Ref<Counted> > objs(3);
    objs[0] = makeRef<Counted>();
    CHECK(objs[1] == nullptr && Counted::live == 1);
    objs = nullptr;
    CHECK(Counted::live == 0);

    // Division edge cases
    threw = false;
    try { divide(1, 0); } catch (ArithmeticException&) { threw = true; }
    CHECK(threw);

    // Monitor: nested hold fully released by wait(), restored afterwards.
    Monitor m;
    bool ready = false;
    std::thread t([&] {
        JSYNCHRONIZED(m);
        ready = true;
        m.notifyAll();
    });
    {
        JSYNCHRONIZED(m);
        JSYNCHRONIZED(m);  // reentrant
        while (!ready) m.wait(1000);
        m.notify();        // still owner after wait
    }
    t.join();
    CHECK(ready);
    threw = false;
    try { m.notify(); } catch (IllegalMonitorStateException&) { threw = true; }
    CHECK(threw);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <golden/jvm_shim.txt>\n", argv[0]);
        return 2;
    }
    selfChecks();
    generate();

    std::ifstream f(argv[1], std::ios::binary);
    if (!f) { std::fprintf(stderr, "cannot open %s\n", argv[1]); return 2; }
    std::string expected((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    std::string actual = out.str();

    std::istringstream es(expected), as(actual);
    std::string el, al;
    int line = 0, mismatches = 0;
    while (true) {
        bool eo = (bool)std::getline(es, el), ao = (bool)std::getline(as, al);
        if (!eo && !ao) break;
        ++line;
        if (!el.empty() && el.back() == '\r') el.pop_back();
        if (el != al) {
            if (++mismatches <= 10)
                std::fprintf(stderr, "line %d\n  java: %s\n  c++ : %s\n", line, el.c_str(), al.c_str());
        }
    }
    std::printf("jvm shim: %d golden lines, %d mismatches, %d self-check failures\n", line, mismatches, failures);
    return (mismatches || failures) ? 1 : 0;
}
