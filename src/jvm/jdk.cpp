#include "jvm/jdk.h"

#include <cstring>

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <map>
#include <mutex>
#include <cstdio>
#include <ctime>
#include "jvm/Exceptions.h"
#include "jvm/JSystem.h"

namespace jext {

// ---- InputStream / OutputStream ----------------------------------------------------------------

int java_io_InputStream::read(const rt4::Array<int8_t>& b, int off, int len) {
    if (off < 0 || len < 0 || off > b.length() - len) throw jvm::IndexOutOfBoundsException();
    if (len == 0) return 0;
    int c = read();
    if (c == -1) return -1;
    b[off] = (int8_t)c;
    int i = 1;
    try {
        for (; i < len; i++) {
            c = read();
            if (c == -1) break;
            b[off + i] = (int8_t)c;
        }
    } catch (const jvm::IOException&) {
    }
    return i;
}

void java_io_OutputStream::write(const rt4::Array<int8_t>& b, int off, int len) {
    if (off < 0 || len < 0 || off > b.length() - len) throw jvm::IndexOutOfBoundsException();
    for (int i = 0; i < len; i++) write(b[off + i]);
}

// ---- java.nio.ByteOrder / ByteBuffer ---------------------------------------

rt4::Ref<java_nio_ByteOrder> java_nio_ByteOrder::bigEndian() {
    static const rt4::Ref<java_nio_ByteOrder> instance(new java_nio_ByteOrder());
    return instance;
}

rt4::Ref<java_nio_ByteOrder> java_nio_ByteOrder::littleEndian() {
    static const rt4::Ref<java_nio_ByteOrder> instance(new java_nio_ByteOrder());
    return instance;
}

rt4::Ref<java_nio_ByteOrder> java_nio_ByteOrder::nativeOrder() {
    const uint16_t probe = 1;
    return *reinterpret_cast<const uint8_t*>(&probe) == 1 ? littleEndian() : bigEndian();
}

void java_nio_Buffer::setPosition(int p) {
    if (p < 0 || p > limit_) throw jvm::IllegalArgumentException("Buffer.position");
    position_ = p;
}

void java_nio_Buffer::setLimit(int l) {
    if (l < 0 || l > capacity_) throw jvm::IllegalArgumentException("Buffer.limit");
    limit_ = l;
    if (position_ > limit_) position_ = limit_;
}

int java_nio_Buffer::checkIndex(int i) const {
    if (i < 0 || i >= limit_) throw jvm::IndexOutOfBoundsException("Buffer.get");
    return i;
}

namespace {

uint32_t load32(const char* p, bool swap) {
    uint32_t v;
    std::memcpy(&v, p, 4);
    if (swap) v = (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24);
    return v;
}

} // namespace

java_nio_ByteBuffer::java_nio_ByteBuffer(const rt4::Array<int8_t>& array)
    : java_nio_Buffer(array.toObject(), reinterpret_cast<char*>(array.data()), 1, array.length()),
      order_(java_nio_ByteOrder::bigEndian()) {}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::allocateDirect(int capacity) {
    if (capacity < 0) throw jvm::IllegalArgumentException("ByteBuffer capacity < 0");
    return rt4::makeRef<java_nio_ByteBuffer>(rt4::Array<int8_t>(capacity));
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::wrap(const rt4::Array<int8_t>& array) {
    array.length();   // NullPointerException for a null array, as in Java
    return rt4::makeRef<java_nio_ByteBuffer>(array);
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::wrap(const rt4::Array<int8_t>& array, int offset, int length) {
    if (offset < 0 || length < 0 || offset > array.length() - length) throw jvm::IndexOutOfBoundsException("ByteBuffer.wrap");
    rt4::Ref<java_nio_ByteBuffer> b = rt4::makeRef<java_nio_ByteBuffer>(array);
    b->position_ = offset;
    b->limit_ = offset + length;
    return b;
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::position(int newPosition) {
    setPosition(newPosition);
    return rt4::Ref<java_nio_ByteBuffer>(this);
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::limit(int newLimit) {
    setLimit(newLimit);
    return rt4::Ref<java_nio_ByteBuffer>(this);
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::flip() {
    limit_ = position_;
    position_ = 0;
    return rt4::Ref<java_nio_ByteBuffer>(this);
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::clear() {
    position_ = 0;
    limit_ = capacity_;
    return rt4::Ref<java_nio_ByteBuffer>(this);
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::rewind() {
    position_ = 0;
    return rt4::Ref<java_nio_ByteBuffer>(this);
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::put(const rt4::Array<int8_t>& src, int offset, int length) {
    if (offset < 0 || length < 0 || offset > src.length() - length) throw jvm::IndexOutOfBoundsException("ByteBuffer.put");
    if (length > limit_ - position_) throw jvm::BufferOverflowException("ByteBuffer.put");
    if (length > 0) std::memcpy(base_ + position_, src.data() + offset, (size_t)length);
    position_ += length;
    return rt4::Ref<java_nio_ByteBuffer>(this);
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::put(int8_t b) {
    if (position_ >= limit_) throw jvm::BufferOverflowException("ByteBuffer.put");
    base_[position_++] = (char)b;
    return rt4::Ref<java_nio_ByteBuffer>(this);
}

int8_t java_nio_ByteBuffer::get(int index) const {
    return (int8_t)base_[checkIndex(index)];
}

rt4::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::order(const rt4::Ref<java_nio_ByteOrder>& bo) {
    order_ = bo;
    return rt4::Ref<java_nio_ByteBuffer>(this);
}

rt4::Ref<java_nio_IntBuffer> java_nio_ByteBuffer::asIntBuffer() {
    return rt4::makeRef<java_nio_IntBuffer>(storage_, base_ + position_, remaining() / 4, order_ != java_nio_ByteOrder::nativeOrder());
}

rt4::Ref<java_nio_FloatBuffer> java_nio_ByteBuffer::asFloatBuffer() {
    return rt4::makeRef<java_nio_FloatBuffer>(storage_, base_ + position_, remaining() / 4, order_ != java_nio_ByteOrder::nativeOrder());
}

rt4::Ref<java_nio_IntBuffer> java_nio_IntBuffer::wrap(const rt4::Array<int>& array) {
    array.length();   // NullPointerException for a null array
    return rt4::makeRef<java_nio_IntBuffer>(array.toObject(), reinterpret_cast<char*>(array.data()), array.length(), false);
}

int java_nio_IntBuffer::get(int index) const {
    return (int)load32(base_ + (size_t)checkIndex(index) * 4, swap_);
}

rt4::Ref<java_nio_IntBuffer> java_nio_IntBuffer::get(const rt4::Array<int>& dst, int offset, int length) {
    if (offset < 0 || length < 0 || offset > dst.length() - length) throw jvm::IndexOutOfBoundsException("IntBuffer.get");
    if (length > remaining()) throw jvm::BufferUnderflowException("IntBuffer.get");
    for (int i = 0; i < length; i++) dst[offset + i] = (int)load32(base_ + (size_t)(position_ + i) * 4, swap_);
    position_ += length;
    return rt4::Ref<java_nio_IntBuffer>(this);
}

rt4::Ref<java_nio_FloatBuffer> java_nio_FloatBuffer::allocate(int capacity) {
    if (capacity < 0) throw jvm::IllegalArgumentException("FloatBuffer capacity < 0");
    rt4::Array<float> array(capacity);
    return rt4::makeRef<java_nio_FloatBuffer>(array.toObject(), reinterpret_cast<char*>(array.data()), capacity, false);
}

float java_nio_FloatBuffer::get(int index) const {
    uint32_t bits = load32(base_ + (size_t)checkIndex(index) * 4, swap_);
    float f;
    std::memcpy(&f, &bits, 4);
    return f;
}

rt4::Ref<java_nio_FloatBuffer> java_nio_FloatBuffer::asReadOnlyBuffer() const {
    rt4::Ref<java_nio_FloatBuffer> b = rt4::makeRef<java_nio_FloatBuffer>(storage_, base_, capacity_, swap_);
    b->limit_ = limit_;
    b->position_ = position_;
    return b;
}

} // namespace jext

namespace jvm {

namespace {
std::mutex& propsLock() { static std::mutex m; return m; }
std::map<String, String>& props() { static std::map<String, String> m; return m; }
}

bool getProperty(const std::string& key, std::string& out) {
    {
        std::lock_guard<std::mutex> l(propsLock());
        std::map<String, String>::const_iterator it = props().find(key);
        if (it != props().end()) { out = it->second; return true; }
    }
    if (key == "java.vendor") { out = "rt4-c++11"; return true; }
    if (key == "java.version") { out = "1.8.0"; return true; }
    if (key == "os.name") {
#if defined(_WIN32)
        out = "Windows 10";
#elif defined(__APPLE__)
        out = "Mac OS X";
#else
        out = "Linux";
#endif
        return true;
    }
    if (key == "os.arch") { out = sizeof(void*) == 8 ? "amd64" : "x86"; return true; }
    if (key == "os.version") { out = "10.0"; return true; }
    if (key == "user.home") {
        std::string v;
#if defined(_WIN32)
        if (getEnv("USERPROFILE", v)) { out = v; return true; }
#endif
        if (getEnv("HOME", v)) { out = v; return true; }
        out = ".";
        return true;
    }
    if (key == "file.separator") {
#if defined(_WIN32)
        out = "\\";
#else
        out = "/";
#endif
        return true;
    }
    return false;
}

void setProperty(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> l(propsLock());
    props()[key] = value;
}

bool getEnv(const std::string& key, std::string& out) {
    const char* v = std::getenv(key.c_str());
    if (!v) return false;
    out = v;
    return true;
}

String getPropertyOrEmpty(const String& key) {
    String v;
    return getProperty(key, v) ? v : String();
}

int64_t roundD(double v) {
    if (v != v) return 0;
    double f = std::floor(v + 0.5);
    if (f >= 9.2233720368547758e18) return std::numeric_limits<int64_t>::max();
    if (f <= -9.2233720368547758e18) return std::numeric_limits<int64_t>::min();
    return (int64_t)f;
}

int roundF(float v) {
    if (v != v) return 0;
    double f = std::floor((double)v + 0.5);
    if (f >= 2147483647.0) return 2147483647;
    if (f <= -2147483648.0) return (int)-2147483647 - 1;
    return (int)f;
}

int64_t runtimeMaxMemory() { return 1024LL * 1024 * 1024; }
int64_t runtimeTotalMemory() { return 256LL * 1024 * 1024; }
int64_t runtimeFreeMemory() { return 128LL * 1024 * 1024; }

int parseInt(const String& s, int radix) {
    if (s.empty()) throw NumberFormatException("For input string: \"\"");
    size_t i = 0;
    bool neg = false;
    if (s[0] == '-' || s[0] == '+') { neg = s[0] == '-'; i = 1; if (s.size() == 1) throw NumberFormatException("For input string: \"" + s + "\""); }
    int64_t v = 0;
    for (; i < s.size(); ++i) {
        int c = (unsigned char)s[i], d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'z') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'Z') d = c - 'A' + 10;
        else d = 99;
        if (d >= radix) throw NumberFormatException("For input string: \"" + s + "\"");
        v = v * radix + d;
        if (v > 2147483648LL) throw NumberFormatException("For input string: \"" + s + "\"");
    }
    if (neg) v = -v;
    if (v > 2147483647LL || v < -2147483648LL) throw NumberFormatException("For input string: \"" + s + "\"");
    return (int)v;
}

int parseInt(const String& s) { return parseInt(s, 10); }

void println(const String& s) { std::fwrite(s.data(), 1, s.size(), stdout); std::fputc('\n', stdout); std::fflush(stdout); }
void print(const String& s) { std::fwrite(s.data(), 1, s.size(), stdout); std::fflush(stdout); }
void eprintln(const String& s) { std::fwrite(s.data(), 1, s.size(), stderr); std::fputc('\n', stderr); std::fflush(stderr); }

String toLowerCase(const String& s) {
    String r(s);
    for (size_t i = 0; i < r.size(); ++i) if (r[i] >= 'A' && r[i] <= 'Z') r[i] = (char)(r[i] - 'A' + 'a');
    return r;
}

String toUpperCase(const String& s) {
    String r(s);
    for (size_t i = 0; i < r.size(); ++i) if (r[i] >= 'a' && r[i] <= 'z') r[i] = (char)(r[i] - 'a' + 'A');
    return r;
}

String trim(const String& s) {
    size_t b = 0, e = s.size();
    while (b < e && (unsigned char)s[b] <= ' ') ++b;
    while (e > b && (unsigned char)s[e - 1] <= ' ') --e;
    return s.substr(b, e - b);
}

int indexOf(const String& s, const String& sub, int from) {
    if (from < 0) from = 0;
    if ((size_t)from > s.size()) return sub.empty() ? (int)s.size() : -1;
    size_t p = s.find(sub, (size_t)from);
    return p == String::npos ? -1 : (int)p;
}

int indexOfChar(const String& s, int ch, int from) {
    if (from < 0) from = 0;
    for (size_t i = (size_t)from; i < s.size(); ++i) if ((unsigned char)s[i] == ch) return (int)i;
    return -1;
}

int lastIndexOfChar(const String& s, int ch) {
    for (size_t i = s.size(); i-- > 0;) if ((unsigned char)s[i] == ch) return (int)i;
    return -1;
}

String substring(const String& s, int begin) {
    if (begin < 0 || (size_t)begin > s.size()) throw IndexOutOfBoundsException("String index out of range: " + toString(begin));
    return s.substr((size_t)begin);
}

String substring(const String& s, int begin, int end) {
    if (begin < 0 || end > (int)s.size() || begin > end) throw IndexOutOfBoundsException("begin " + toString(begin) + ", end " + toString(end) + ", length " + toString((int)s.size()));
    return s.substr((size_t)begin, (size_t)(end - begin));
}

uint16_t charAt(const String& s, int index) {
    if (index < 0 || (size_t)index >= s.size()) throw IndexOutOfBoundsException("String index out of range: " + toString(index));
    return (uint16_t)(unsigned char)s[(size_t)index];
}

rt4::Array<int8_t> getBytesLatin1(const String& s) {
    std::string l = toLatin1(s);
    rt4::Array<int8_t> r((int)l.size());
    for (size_t i = 0; i < l.size(); ++i) r[(int)i] = (int8_t)l[i];
    return r;
}

String newStringLatin1(const rt4::Array<int8_t>& bytes) { return fromLatin1(bytes.data(), bytes.length()); }

String newStringLatin1(const rt4::Array<int8_t>& bytes, int off, int len) {
    if (off < 0 || len < 0 || off > bytes.length() - len) throw IndexOutOfBoundsException();
    return fromLatin1(bytes.data() + off, len);
}

} // namespace jvm
