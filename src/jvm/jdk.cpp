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
#include <zlib.h>
#include "jvm/Exceptions.h"
#include "jvm/JSystem.h"

namespace jext {

// ---- InputStream / OutputStream ----------------------------------------------------------------

jint java_io_InputStream::read(const jvm::JArray<jbyte>& b, jint off, jint len) {
    if (off < 0 || len < 0 || off > b.length() - len) throw jvm::IndexOutOfBoundsException();
    if (len == 0) return 0;
    jint c = read();
    if (c == -1) return -1;
    b[off] = (jbyte)c;
    jint i = 1;
    try {
        for (; i < len; i++) {
            c = read();
            if (c == -1) break;
            b[off + i] = (jbyte)c;
        }
    } catch (const jvm::IOException&) {
    }
    return i;
}

void java_io_OutputStream::write(const jvm::JArray<jbyte>& b, jint off, jint len) {
    if (off < 0 || len < 0 || off > b.length() - len) throw jvm::IndexOutOfBoundsException();
    for (jint i = 0; i < len; i++) write(b[off + i]);
}

// ---- CRC32 -------------------------------------------------------------------------------------

void java_util_zip_CRC32::update(jint b) {
    unsigned char c = (unsigned char)b;
    crc_ = (uint32_t)::crc32(crc_, &c, 1);
}

void java_util_zip_CRC32::update(const jvm::JArray<jbyte>& data, jint off, jint len) {
    if (off < 0 || len < 0 || off > data.length() - len) throw jvm::ArrayIndexOutOfBoundsException();
    if (len == 0) return;
    crc_ = (uint32_t)::crc32(crc_, reinterpret_cast<const Bytef*>(data.data() + off), (uInt)len);
}

// ---- BigInteger --------------------------------------------------------------------------------

namespace {
typedef std::vector<uint32_t> Mag;

void trimMag(Mag& m) { while (!m.empty() && m.back() == 0) m.pop_back(); }

int cmpMag(const Mag& a, const Mag& b) {
    if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    for (size_t i = a.size(); i-- > 0;) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return 0;
}

void subMag(Mag& a, const Mag& b) {  // a -= b, a >= b
    int64_t borrow = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        int64_t d = (int64_t)a[i] - (i < b.size() ? b[i] : 0) - borrow;
        borrow = d < 0;
        a[i] = (uint32_t)(d + (borrow << 32));
    }
    trimMag(a);
}

Mag mulMag(const Mag& a, const Mag& b) {
    Mag r(a.size() + b.size(), 0);
    for (size_t i = 0; i < a.size(); ++i) {
        uint64_t carry = 0;
        for (size_t j = 0; j < b.size(); ++j) {
            uint64_t t = (uint64_t)a[i] * b[j] + r[i + j] + carry;
            r[i + j] = (uint32_t)t;
            carry = t >> 32;
        }
        size_t k = i + b.size();
        while (carry) {
            uint64_t t = (uint64_t)r[k] + carry;
            r[k++] = (uint32_t)t;
            carry = t >> 32;
        }
    }
    trimMag(r);
    return r;
}

size_t bitLength(const Mag& a) {
    if (a.empty()) return 0;
    size_t n = (a.size() - 1) * 32;
    uint32_t top = a.back();
    while (top) { ++n; top >>= 1; }
    return n;
}

bool testBit(const Mag& a, size_t bit) {
    size_t w = bit / 32;
    return w < a.size() && ((a[w] >> (bit % 32)) & 1) != 0;
}

// a mod m by binary long division (the operands are at most a few thousand bits)
Mag modMag(const Mag& a, const Mag& m) {
    if (cmpMag(a, m) < 0) return a;
    Mag r;
    for (size_t bit = bitLength(a); bit-- > 0;) {
        // r = r * 2 + bit
        uint32_t carry = testBit(a, bit) ? 1 : 0;
        for (size_t i = 0; i < r.size(); ++i) {
            uint32_t nc = r[i] >> 31;
            r[i] = (r[i] << 1) | carry;
            carry = nc;
        }
        if (carry) r.push_back(carry);
        if (cmpMag(r, m) >= 0) subMag(r, m);
    }
    trimMag(r);
    return r;
}
} // namespace

java_math_BigInteger::java_math_BigInteger(const jvm::String& decimal) {
    size_t i = 0;
    if (i < decimal.size() && (decimal[i] == '-' || decimal[i] == '+')) negative = decimal[i++] == '-';
    if (i >= decimal.size()) throw jvm::NumberFormatException("Zero length BigInteger");
    for (; i < decimal.size(); ++i) {
        char c = decimal[i];
        if (c < '0' || c > '9') throw jvm::NumberFormatException("For input string: \"" + decimal + "\"");
        uint64_t carry = (uint64_t)(c - '0');
        for (size_t k = 0; k < mag.size(); ++k) {
            uint64_t t = (uint64_t)mag[k] * 10 + carry;
            mag[k] = (uint32_t)t;
            carry = t >> 32;
        }
        if (carry) mag.push_back((uint32_t)carry);
    }
    trimMag(mag);
    if (mag.empty()) negative = false;
}

java_math_BigInteger::java_math_BigInteger(const jvm::JArray<jbyte>& b) {
    jint n = b.length();
    if (n == 0) throw jvm::NumberFormatException("Zero length BigInteger");
    negative = b[0] < 0;
    // two's complement -> magnitude
    std::vector<uint8_t> bytes(n);
    for (jint i = 0; i < n; ++i) bytes[i] = (uint8_t)b[i];
    if (negative) {
        for (jint i = 0; i < n; ++i) bytes[i] = (uint8_t)~bytes[i];
        for (jint i = n - 1; i >= 0; --i) if (++bytes[i] != 0) break;
    }
    mag.assign((n + 3) / 4, 0);
    for (jint i = 0; i < n; ++i) {
        jint fromEnd = n - 1 - i;
        mag[fromEnd / 4] |= (uint32_t)bytes[i] << (8 * (fromEnd % 4));
    }
    trimMag(mag);
    if (mag.empty()) negative = false;
}

jvm::Ref<java_math_BigInteger> java_math_BigInteger::modPow(const jvm::Ref<java_math_BigInteger>& exponent, const jvm::Ref<java_math_BigInteger>& m) const {
    if (m->negative || m->mag.empty()) throw jvm::ArithmeticException("BigInteger: modulus not positive");
    if (exponent->negative) throw jvm::ArithmeticException("BigInteger: negative exponent");
    Mag base = modMag(mag, m->mag);
    if (negative && !base.empty()) {  // Java: the result is non-negative, base taken mod m first
        Mag t = m->mag;
        subMag(t, base);
        base = t;
    }
    Mag result(1, 1);
    result = modMag(result, m->mag);
    for (size_t bit = bitLength(exponent->mag); bit-- > 0;) {
        result = modMag(mulMag(result, result), m->mag);
        if (testBit(exponent->mag, bit)) result = modMag(mulMag(result, base), m->mag);
    }
    java_math_BigInteger* r = new java_math_BigInteger();
    r->mag = result;
    return jvm::Ref<java_math_BigInteger>(r);
}

jvm::JArray<jbyte> java_math_BigInteger::toByteArray() const {
    // big-endian two's complement, minimal length (bitLength/8 + 1 bytes, as Java)
    size_t bits = bitLength(mag);
    size_t n = bits / 8 + 1;
    std::vector<uint8_t> out(n, 0);
    for (size_t i = 0; i < n; ++i) {
        size_t w = i / 4;
        if (w < mag.size()) out[n - 1 - i] = (uint8_t)(mag[w] >> (8 * (i % 4)));
    }
    if (negative) {
        for (size_t i = 0; i < n; ++i) out[i] = (uint8_t)~out[i];
        for (size_t i = n; i-- > 0;) if (++out[i] != 0) break;
    }
    jvm::JArray<jbyte> r((jint)n);
    for (size_t i = 0; i < n; ++i) r[(jint)i] = (jbyte)out[i];
    return r;
}

jvm::String java_math_BigInteger::toString() const {
    if (mag.empty()) return "0";
    Mag t = mag;
    std::string digits;
    while (!t.empty()) {
        uint64_t rem = 0;
        for (size_t i = t.size(); i-- > 0;) {
            uint64_t cur = (rem << 32) | t[i];
            t[i] = (uint32_t)(cur / 10);
            rem = cur % 10;
        }
        trimMag(t);
        digits.push_back((char)('0' + rem));
    }
    if (negative) digits.push_back('-');
    return std::string(digits.rbegin(), digits.rend());
}

// ---- TimeZone / Date / Calendar ---------------------------------------------------------------

jvm::Ref<java_util_TimeZone> java_util_TimeZone::getTimeZone(const jvm::String& id) {
    jvm::Ref<java_util_TimeZone> z = jvm::jnew<java_util_TimeZone>();
    z->gmt = id == "GMT" || id == "UTC";
    return z;
}

jvm::Ref<java_util_TimeZone> java_util_TimeZone::getDefault() { return jvm::jnew<java_util_TimeZone>(); }

java_util_Date::java_util_Date() : millis_(jvm::currentTimeMillis()) {}

constexpr jint java_util_Calendar::ERA, java_util_Calendar::YEAR, java_util_Calendar::MONTH, java_util_Calendar::DATE,
    java_util_Calendar::DAY_OF_MONTH, java_util_Calendar::DAY_OF_YEAR, java_util_Calendar::DAY_OF_WEEK,
    java_util_Calendar::AM_PM, java_util_Calendar::HOUR, java_util_Calendar::HOUR_OF_DAY, java_util_Calendar::MINUTE,
    java_util_Calendar::SECOND, java_util_Calendar::MILLISECOND;

namespace {
// days since 1970-01-01 of a proleptic Gregorian date (month 1..12)
int64_t daysFromCivil(int64_t y, int64_t m, int64_t d) {
    y -= m <= 2;
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    int64_t yoe = y - era * 400;
    int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

void civilFromDays(int64_t z, int64_t& y, int64_t& m, int64_t& d) {
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    int64_t doe = z - era * 146097;
    int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int64_t mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp + (mp < 10 ? 3 : -9);
    y += m <= 2;
}

int64_t floorDiv(int64_t a, int64_t b) { int64_t q = a / b; if ((a % b != 0) && ((a < 0) != (b < 0))) --q; return q; }

// offset of the local zone from UTC at the given UTC time, in ms
int64_t localOffsetMillis(int64_t utcMillis) {
    time_t t = (time_t)floorDiv(utcMillis, 1000);
    struct tm lt;
#if defined(_WIN32)
    if (localtime_s(&lt, &t) != 0) return 0;
#else
    if (!localtime_r(&t, &lt)) return 0;
#endif
    int64_t localAsUtc = daysFromCivil(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday) * 86400 + lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec;
    return (localAsUtc - (int64_t)t) * 1000;
}
} // namespace

java_util_Calendar::java_util_Calendar() : gmt_(false), millis_(jvm::currentTimeMillis()), fieldsValid_(false), timeValid_(true) {
    for (int i = 0; i < 17; ++i) fields_[i] = 0;
}

jvm::Ref<java_util_Calendar> java_util_Calendar::getInstance() { return jvm::jnew<java_util_Calendar>(); }

jvm::Ref<java_util_Calendar> java_util_Calendar::getInstance(const jvm::Ref<java_util_TimeZone>& zone) {
    jvm::Ref<java_util_Calendar> c = jvm::jnew<java_util_Calendar>();
    c->gmt_ = zone && zone->gmt;
    return c;
}

void java_util_Calendar::computeFields() {
    int64_t local = millis_ + (gmt_ ? 0 : localOffsetMillis(millis_));
    int64_t days = floorDiv(local, 86400000LL);
    int64_t msOfDay = local - days * 86400000LL;
    int64_t y, m, d;
    civilFromDays(days, y, m, d);
    fields_[ERA] = y > 0 ? 1 : 0;
    fields_[YEAR] = (jint)y;
    fields_[MONTH] = (jint)(m - 1);
    fields_[DATE] = (jint)d;
    fields_[DAY_OF_YEAR] = (jint)(days - daysFromCivil(y, 1, 1) + 1);
    fields_[DAY_OF_WEEK] = (jint)(((days % 7) + 7 + 4) % 7 + 1);  // 1970-01-01 was a Thursday (5)
    fields_[HOUR_OF_DAY] = (jint)(msOfDay / 3600000);
    fields_[AM_PM] = fields_[HOUR_OF_DAY] >= 12 ? 1 : 0;
    fields_[HOUR] = fields_[HOUR_OF_DAY] % 12;
    fields_[MINUTE] = (jint)(msOfDay / 60000 % 60);
    fields_[SECOND] = (jint)(msOfDay / 1000 % 60);
    fields_[MILLISECOND] = (jint)(msOfDay % 1000);
    fieldsValid_ = true;
}

void java_util_Calendar::computeTime() {
    // lenient: months and days outside their range roll over, as in Java
    int64_t y = fields_[YEAR];
    int64_t mo = fields_[MONTH];
    y += floorDiv(mo, 12);
    mo -= floorDiv(mo, 12) * 12;
    int64_t days = daysFromCivil(y, mo + 1, 1) + fields_[DATE] - 1;
    int64_t local = days * 86400000LL + (int64_t)fields_[HOUR_OF_DAY] * 3600000LL + (int64_t)fields_[MINUTE] * 60000LL
        + (int64_t)fields_[SECOND] * 1000LL + fields_[MILLISECOND];
    millis_ = gmt_ ? local : local - localOffsetMillis(local - localOffsetMillis(local));
    timeValid_ = true;
    fieldsValid_ = false;
}

void java_util_Calendar::setTime(const jvm::Ref<java_util_Date>& date) { setTimeInMillis(date->getTime()); }

void java_util_Calendar::setTimeInMillis(jlong millis) {
    millis_ = millis;
    timeValid_ = true;
    fieldsValid_ = false;
}

jlong java_util_Calendar::getTimeInMillis() {
    if (!timeValid_) computeTime();
    return millis_;
}

jvm::Ref<java_util_Date> java_util_Calendar::getTime() { return jvm::jnew<java_util_Date>(getTimeInMillis()); }

jint java_util_Calendar::get(jint field) {
    if (field < 0 || field >= 17) throw jvm::ArrayIndexOutOfBoundsException();
    if (!timeValid_) computeTime();
    if (!fieldsValid_) computeFields();
    return fields_[field];
}

void java_util_Calendar::set(jint field, jint value) {
    if (field < 0 || field >= 17) throw jvm::ArrayIndexOutOfBoundsException();
    if (timeValid_ && !fieldsValid_) computeFields();
    fields_[field] = value;
    if (field == HOUR) fields_[HOUR_OF_DAY] = value + (fields_[AM_PM] ? 12 : 0);
    timeValid_ = false;
    fieldsValid_ = true;
}

void java_util_Calendar::set(jint year, jint month, jint date) {
    set(YEAR, year);
    set(MONTH, month);
    set(DATE, date);
}

void java_util_Calendar::clear() {
    for (int i = 0; i < 17; ++i) fields_[i] = 0;
    fields_[YEAR] = 1970;
    fields_[DATE] = 1;
    fieldsValid_ = true;
    timeValid_ = false;
}

// ---- java.nio.ByteOrder / ByteBuffer ---------------------------------------

jvm::Ref<java_nio_ByteOrder> java_nio_ByteOrder::bigEndian() {
    static const jvm::Ref<java_nio_ByteOrder> instance(new java_nio_ByteOrder());
    return instance;
}

jvm::Ref<java_nio_ByteOrder> java_nio_ByteOrder::littleEndian() {
    static const jvm::Ref<java_nio_ByteOrder> instance(new java_nio_ByteOrder());
    return instance;
}

jvm::Ref<java_nio_ByteOrder> java_nio_ByteOrder::nativeOrder() {
    const uint16_t probe = 1;
    return *reinterpret_cast<const uint8_t*>(&probe) == 1 ? littleEndian() : bigEndian();
}

void java_nio_Buffer::setPosition(jint p) {
    if (p < 0 || p > limit_) throw jvm::IllegalArgumentException("Buffer.position");
    position_ = p;
}

void java_nio_Buffer::setLimit(jint l) {
    if (l < 0 || l > capacity_) throw jvm::IllegalArgumentException("Buffer.limit");
    limit_ = l;
    if (position_ > limit_) position_ = limit_;
}

jint java_nio_Buffer::checkIndex(jint i) const {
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

java_nio_ByteBuffer::java_nio_ByteBuffer(const jvm::JArray<jbyte>& array)
    : java_nio_Buffer(array.toObject(), reinterpret_cast<char*>(array.data()), 1, array.length()),
      order_(java_nio_ByteOrder::bigEndian()) {}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::allocateDirect(jint capacity) {
    if (capacity < 0) throw jvm::IllegalArgumentException("ByteBuffer capacity < 0");
    return jvm::jnew<java_nio_ByteBuffer>(jvm::JArray<jbyte>(capacity));
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::wrap(const jvm::JArray<jbyte>& array) {
    array.length();   // NullPointerException for a null array, as in Java
    return jvm::jnew<java_nio_ByteBuffer>(array);
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::wrap(const jvm::JArray<jbyte>& array, jint offset, jint length) {
    if (offset < 0 || length < 0 || offset > array.length() - length) throw jvm::IndexOutOfBoundsException("ByteBuffer.wrap");
    jvm::Ref<java_nio_ByteBuffer> b = jvm::jnew<java_nio_ByteBuffer>(array);
    b->position_ = offset;
    b->limit_ = offset + length;
    return b;
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::position(jint newPosition) {
    setPosition(newPosition);
    return jvm::Ref<java_nio_ByteBuffer>(this);
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::limit(jint newLimit) {
    setLimit(newLimit);
    return jvm::Ref<java_nio_ByteBuffer>(this);
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::flip() {
    limit_ = position_;
    position_ = 0;
    return jvm::Ref<java_nio_ByteBuffer>(this);
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::clear() {
    position_ = 0;
    limit_ = capacity_;
    return jvm::Ref<java_nio_ByteBuffer>(this);
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::rewind() {
    position_ = 0;
    return jvm::Ref<java_nio_ByteBuffer>(this);
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::put(const jvm::JArray<jbyte>& src, jint offset, jint length) {
    if (offset < 0 || length < 0 || offset > src.length() - length) throw jvm::IndexOutOfBoundsException("ByteBuffer.put");
    if (length > limit_ - position_) throw jvm::BufferOverflowException("ByteBuffer.put");
    if (length > 0) std::memcpy(base_ + position_, src.data() + offset, (size_t)length);
    position_ += length;
    return jvm::Ref<java_nio_ByteBuffer>(this);
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::put(jbyte b) {
    if (position_ >= limit_) throw jvm::BufferOverflowException("ByteBuffer.put");
    base_[position_++] = (char)b;
    return jvm::Ref<java_nio_ByteBuffer>(this);
}

jbyte java_nio_ByteBuffer::get(jint index) const {
    return (jbyte)base_[checkIndex(index)];
}

jvm::Ref<java_nio_ByteBuffer> java_nio_ByteBuffer::order(const jvm::Ref<java_nio_ByteOrder>& bo) {
    order_ = bo;
    return jvm::Ref<java_nio_ByteBuffer>(this);
}

jvm::Ref<java_nio_IntBuffer> java_nio_ByteBuffer::asIntBuffer() {
    return jvm::jnew<java_nio_IntBuffer>(storage_, base_ + position_, remaining() / 4, order_ != java_nio_ByteOrder::nativeOrder());
}

jvm::Ref<java_nio_FloatBuffer> java_nio_ByteBuffer::asFloatBuffer() {
    return jvm::jnew<java_nio_FloatBuffer>(storage_, base_ + position_, remaining() / 4, order_ != java_nio_ByteOrder::nativeOrder());
}

jvm::Ref<java_nio_IntBuffer> java_nio_IntBuffer::wrap(const jvm::JArray<jint>& array) {
    array.length();   // NullPointerException for a null array
    return jvm::jnew<java_nio_IntBuffer>(array.toObject(), reinterpret_cast<char*>(array.data()), array.length(), false);
}

jint java_nio_IntBuffer::get(jint index) const {
    return (jint)load32(base_ + (size_t)checkIndex(index) * 4, swap_);
}

jvm::Ref<java_nio_IntBuffer> java_nio_IntBuffer::get(const jvm::JArray<jint>& dst, jint offset, jint length) {
    if (offset < 0 || length < 0 || offset > dst.length() - length) throw jvm::IndexOutOfBoundsException("IntBuffer.get");
    if (length > remaining()) throw jvm::BufferUnderflowException("IntBuffer.get");
    for (jint i = 0; i < length; i++) dst[offset + i] = (jint)load32(base_ + (size_t)(position_ + i) * 4, swap_);
    position_ += length;
    return jvm::Ref<java_nio_IntBuffer>(this);
}

jvm::Ref<java_nio_FloatBuffer> java_nio_FloatBuffer::allocate(jint capacity) {
    if (capacity < 0) throw jvm::IllegalArgumentException("FloatBuffer capacity < 0");
    jvm::JArray<jfloat> array(capacity);
    return jvm::jnew<java_nio_FloatBuffer>(array.toObject(), reinterpret_cast<char*>(array.data()), capacity, false);
}

jfloat java_nio_FloatBuffer::get(jint index) const {
    uint32_t bits = load32(base_ + (size_t)checkIndex(index) * 4, swap_);
    jfloat f;
    std::memcpy(&f, &bits, 4);
    return f;
}

jvm::Ref<java_nio_FloatBuffer> java_nio_FloatBuffer::asReadOnlyBuffer() const {
    jvm::Ref<java_nio_FloatBuffer> b = jvm::jnew<java_nio_FloatBuffer>(storage_, base_, capacity_, swap_);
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

jlong roundD(jdouble v) {
    if (v != v) return 0;
    jdouble f = std::floor(v + 0.5);
    if (f >= 9.2233720368547758e18) return std::numeric_limits<jlong>::max();
    if (f <= -9.2233720368547758e18) return std::numeric_limits<jlong>::min();
    return (jlong)f;
}

jint roundF(jfloat v) {
    if (v != v) return 0;
    jdouble f = std::floor((jdouble)v + 0.5);
    if (f >= 2147483647.0) return 2147483647;
    if (f <= -2147483648.0) return (jint)-2147483647 - 1;
    return (jint)f;
}

jlong runtimeMaxMemory() { return 1024LL * 1024 * 1024; }
jlong runtimeTotalMemory() { return 256LL * 1024 * 1024; }
jlong runtimeFreeMemory() { return 128LL * 1024 * 1024; }

jint parseInt(const String& s, jint radix) {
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
    return (jint)v;
}

jint parseInt(const String& s) { return parseInt(s, 10); }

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

jint indexOf(const String& s, const String& sub, jint from) {
    if (from < 0) from = 0;
    if ((size_t)from > s.size()) return sub.empty() ? (jint)s.size() : -1;
    size_t p = s.find(sub, (size_t)from);
    return p == String::npos ? -1 : (jint)p;
}

jint indexOfChar(const String& s, jint ch, jint from) {
    if (from < 0) from = 0;
    for (size_t i = (size_t)from; i < s.size(); ++i) if ((unsigned char)s[i] == ch) return (jint)i;
    return -1;
}

jint lastIndexOfChar(const String& s, jint ch) {
    for (size_t i = s.size(); i-- > 0;) if ((unsigned char)s[i] == ch) return (jint)i;
    return -1;
}

String substring(const String& s, jint begin) {
    if (begin < 0 || (size_t)begin > s.size()) throw IndexOutOfBoundsException("String index out of range: " + toString(begin));
    return s.substr((size_t)begin);
}

String substring(const String& s, jint begin, jint end) {
    if (begin < 0 || end > (jint)s.size() || begin > end) throw IndexOutOfBoundsException("begin " + toString(begin) + ", end " + toString(end) + ", length " + toString((jint)s.size()));
    return s.substr((size_t)begin, (size_t)(end - begin));
}

jchar charAt(const String& s, jint index) {
    if (index < 0 || (size_t)index >= s.size()) throw IndexOutOfBoundsException("String index out of range: " + toString(index));
    return (jchar)(unsigned char)s[(size_t)index];
}

JArray<jbyte> getBytesLatin1(const String& s) {
    std::string l = toLatin1(s);
    JArray<jbyte> r((jint)l.size());
    for (size_t i = 0; i < l.size(); ++i) r[(jint)i] = (jbyte)l[i];
    return r;
}

String newStringLatin1(const JArray<jbyte>& bytes) { return fromLatin1(bytes.data(), bytes.length()); }

String newStringLatin1(const JArray<jbyte>& bytes, jint off, jint len) {
    if (off < 0 || len < 0 || off > bytes.length() - len) throw IndexOutOfBoundsException();
    return fromLatin1(bytes.data() + off, len);
}

} // namespace jvm
