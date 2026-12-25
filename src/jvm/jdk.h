// JDK library classes the client uses that are not AWT: java.util.zip.CRC32, java.math.BigInteger,
// java.util.Calendar/Date/TimeZone, Runtime, plus the String/Integer/System helpers that the
// translator maps through tools/java2cpp/jdk-api.txt. No platform (SDL) dependency.
#ifndef RT4_JVM_JDK_H
#define RT4_JVM_JDK_H

#include <cstdint>
#include <string>
#include <vector>
#include "jvm/JArray.h"
#include "jvm/JObject.h"
#include "jvm/JString.h"
#include "jvm/Ref.h"
#include "jvm/jtypes.h"

namespace jext {

// java.io.InputStream / OutputStream with Java's default methods (subclasses override read()/write(int)
// and, for speed, the array forms).
class java_io_InputStream : public virtual jvm::JObject {
public:
    virtual int read() = 0;
    virtual int read(const jvm::JArray<int8_t>& b, int off, int len);
    virtual int available() { return 0; }
    virtual void close() {}
};

class java_io_OutputStream : public virtual jvm::JObject {
public:
    virtual void write(int b) = 0;
    virtual void write(const jvm::JArray<int8_t>& b, int off, int len);
    virtual void flush() {}
    virtual void close() {}
};

class java_util_zip_CRC32 : public virtual jvm::JObject {
public:
    java_util_zip_CRC32() : crc_(0) {}
    void reset() { crc_ = 0; }
    void update(int b);
    void update(const jvm::JArray<int8_t>& data, int off, int len);
    void update(const jvm::JArray<int8_t>& data) { update(data, 0, data.length()); }
    int64_t getValue() const { return (int64_t)crc_; }
private:
    uint32_t crc_;
};

// Arbitrary-precision integers: just what RSA in Buffer.rsaenc needs.
class java_math_BigInteger : public virtual jvm::JObject {
public:
    explicit java_math_BigInteger(const jvm::String& decimal);      // new BigInteger(String)
    explicit java_math_BigInteger(const jvm::JArray<int8_t>& twosComplement);  // new BigInteger(byte[])
    jvm::Ref<java_math_BigInteger> modPow(const jvm::Ref<java_math_BigInteger>& exponent, const jvm::Ref<java_math_BigInteger>& m) const;
    jvm::JArray<int8_t> toByteArray() const;
    jvm::String toString() const;
    // magnitude, least significant 32-bit word first; no leading zero words
    std::vector<uint32_t> mag;
    bool negative = false;
private:
    java_math_BigInteger() {}
};

class java_util_TimeZone : public virtual jvm::JObject {
public:
    static jvm::Ref<java_util_TimeZone> getTimeZone(const jvm::String& id);
    static jvm::Ref<java_util_TimeZone> getDefault();
    bool gmt = false;
};

class java_util_Date : public virtual jvm::JObject {
public:
    java_util_Date() ;
    explicit java_util_Date(int64_t millis) : millis_(millis) {}
    int64_t getTime() const { return millis_; }
private:
    int64_t millis_;
};

// java.util.Calendar / GregorianCalendar (Gregorian rules, GMT or the local time zone).
class java_util_Calendar : public virtual jvm::JObject {
public:
    static constexpr int ERA = 0, YEAR = 1, MONTH = 2, DATE = 5, DAY_OF_MONTH = 5, DAY_OF_YEAR = 6, DAY_OF_WEEK = 7,
        AM_PM = 9, HOUR = 10, HOUR_OF_DAY = 11, MINUTE = 12, SECOND = 13, MILLISECOND = 14;
    static jvm::Ref<java_util_Calendar> getInstance();
    static jvm::Ref<java_util_Calendar> getInstance(const jvm::Ref<java_util_TimeZone>& zone);
    java_util_Calendar();
    void setTime(const jvm::Ref<java_util_Date>& date);
    jvm::Ref<java_util_Date> getTime();
    int64_t getTimeInMillis();
    void setTimeInMillis(int64_t millis);
    int get(int field);
    void set(int field, int value);
    void set(int year, int month, int date);
    void clear();
protected:
    void computeFields();
    void computeTime();
    bool gmt_;
    int64_t millis_;
    int fields_[17];
    bool fieldsValid_, timeValid_;
};

class java_util_GregorianCalendar : public java_util_Calendar {
};

// java.nio.ByteOrder: two shared instances, compared by identity as in Java. The constants are
// functions because BIG_ENDIAN/LITTLE_ENDIAN are macros in some C headers.
class java_nio_ByteOrder : public virtual jvm::JObject {
public:
    static jvm::Ref<java_nio_ByteOrder> bigEndian();
    static jvm::Ref<java_nio_ByteOrder> littleEndian();
    static jvm::Ref<java_nio_ByteOrder> nativeOrder();
};

// java.nio.Buffer: capacity, limit and position, and the address JOGL hands to GL for the buffer
// (the element at position()). Storage is heap-backed and kept alive by the buffer; views
// (asIntBuffer, asFloatBuffer) share their ByteBuffer's storage, as in Java.
class java_nio_Buffer : public virtual jvm::JObject {
public:
    int capacity() const { return capacity_; }
    int position() const { return position_; }
    int limit() const { return limit_; }
    int remaining() const { return limit_ - position_; }
    bool hasRemaining() const { return position_ < limit_; }

    // For the GL layer: where JOGL would point GL (the element at position()).
    void* glAddress() const { return base_ + (size_t)position_ * (size_t)elemSize_; }

protected:
    java_nio_Buffer(const jvm::Ref<jvm::JObject>& storage, char* base, int elemSize, int capacity)
        : storage_(storage), base_(base), elemSize_(elemSize), capacity_(capacity), limit_(capacity), position_(0) {}
    void setPosition(int p);
    void setLimit(int l);
    int checkIndex(int i) const;   // IndexOutOfBoundsException unless 0 <= i < limit

    jvm::Ref<jvm::JObject> storage_;   // the array the buffer reads and writes
    char* base_;                       // element 0
    int elemSize_;
    int capacity_, limit_, position_;
};

class java_nio_IntBuffer;
class java_nio_FloatBuffer;

// java.nio.ByteBuffer. allocateDirect and allocate are the same here: "direct" only mattered to
// Java because JOGL needs a stable address, which every buffer here has. wrap() shares the
// array's storage, as Java does. Only the methods the client calls are implemented.
class java_nio_ByteBuffer : public java_nio_Buffer {
public:
    static jvm::Ref<java_nio_ByteBuffer> allocateDirect(int capacity);
    static jvm::Ref<java_nio_ByteBuffer> allocate(int capacity) { return allocateDirect(capacity); }
    static jvm::Ref<java_nio_ByteBuffer> wrap(const jvm::JArray<int8_t>& array);
    static jvm::Ref<java_nio_ByteBuffer> wrap(const jvm::JArray<int8_t>& array, int offset, int length);

    using java_nio_Buffer::position;
    using java_nio_Buffer::limit;
    jvm::Ref<java_nio_ByteBuffer> position(int newPosition);
    jvm::Ref<java_nio_ByteBuffer> limit(int newLimit);
    jvm::Ref<java_nio_ByteBuffer> flip();
    jvm::Ref<java_nio_ByteBuffer> clear();
    jvm::Ref<java_nio_ByteBuffer> rewind();
    jvm::Ref<java_nio_ByteBuffer> put(const jvm::JArray<int8_t>& src, int offset, int length);
    jvm::Ref<java_nio_ByteBuffer> put(const jvm::JArray<int8_t>& src) { return put(src, 0, src.length()); }
    jvm::Ref<java_nio_ByteBuffer> put(int8_t b);
    int8_t get(int index) const;
    jvm::Ref<java_nio_ByteOrder> order() const { return order_; }
    jvm::Ref<java_nio_ByteBuffer> order(const jvm::Ref<java_nio_ByteOrder>& bo);
    // Views of the bytes from position() to limit(), in this buffer's byte order.
    jvm::Ref<java_nio_IntBuffer> asIntBuffer();
    jvm::Ref<java_nio_FloatBuffer> asFloatBuffer();

    // The first byte of the backing storage.
    int8_t* address() const { return reinterpret_cast<int8_t*>(base_); }

    explicit java_nio_ByteBuffer(const jvm::JArray<int8_t>& array);   // use allocateDirect/wrap

private:
    jvm::Ref<java_nio_ByteOrder> order_;
};

// java.nio.IntBuffer / FloatBuffer: an array-backed buffer (wrap, allocate) or a view of a
// ByteBuffer. A view reads in its ByteBuffer's order; Java's views do the same.
class java_nio_IntBuffer : public java_nio_Buffer {
public:
    static jvm::Ref<java_nio_IntBuffer> wrap(const jvm::JArray<int>& array);
    java_nio_IntBuffer(const jvm::Ref<jvm::JObject>& storage, char* base, int capacity, bool swap)
        : java_nio_Buffer(storage, base, 4, capacity), swap_(swap) {}
    using java_nio_Buffer::position;
    jvm::Ref<java_nio_IntBuffer> position(int newPosition) { setPosition(newPosition); return jvm::Ref<java_nio_IntBuffer>(this); }
    jvm::Ref<java_nio_IntBuffer> rewind() { position_ = 0; return jvm::Ref<java_nio_IntBuffer>(this); }
    int get(int index) const;
    jvm::Ref<java_nio_IntBuffer> get(const jvm::JArray<int>& dst, int offset, int length);
private:
    bool swap_;
};

class java_nio_FloatBuffer : public java_nio_Buffer {
public:
    static jvm::Ref<java_nio_FloatBuffer> allocate(int capacity);
    java_nio_FloatBuffer(const jvm::Ref<jvm::JObject>& storage, char* base, int capacity, bool swap)
        : java_nio_Buffer(storage, base, 4, capacity), swap_(swap) {}
    using java_nio_Buffer::position;
    jvm::Ref<java_nio_FloatBuffer> position(int newPosition) { setPosition(newPosition); return jvm::Ref<java_nio_FloatBuffer>(this); }
    jvm::Ref<java_nio_FloatBuffer> rewind() { position_ = 0; return jvm::Ref<java_nio_FloatBuffer>(this); }
    float get(int index) const;
    // A read-only view sharing this buffer's content, with its own position (writes are not
    // implemented at all, so it is this buffer's twin).
    jvm::Ref<java_nio_FloatBuffer> asReadOnlyBuffer() const;
private:
    bool swap_;
};

} // namespace jext

namespace jvm {

// Runtime.getRuntime().maxMemory()/totalMemory()/freeMemory(): the port has no heap limit; report
// the values the Java client would see with -Xmx1g so memory-based choices behave the same.
int64_t runtimeMaxMemory();
int64_t runtimeTotalMemory();
int64_t runtimeFreeMemory();

// Integer
int parseInt(const String& s);                 // throws NumberFormatException
int parseInt(const String& s, int radix);

// System.out / System.err
void println(const String& s);
void print(const String& s);
void eprintln(const String& s);

// System.getProperty / setProperty (-D options) and System.getenv. getProperty returns false
// where Java returns null; getPropertyOrEmpty is for translated code that never tests for null.
bool getProperty(const String& key, String& out);
String getPropertyOrEmpty(const String& key);
void setProperty(const String& key, const String& value);
bool getEnv(const String& key, String& out);

// Math.round
int64_t roundD(double v);
int roundF(float v);

// java.lang.String (UTF-8 held; the client only uses these on ASCII/Latin-1 text)
String toLowerCase(const String& s);
String toUpperCase(const String& s);
String trim(const String& s);
int indexOf(const String& s, const String& sub, int from = 0);
int indexOfChar(const String& s, int ch, int from = 0);
int lastIndexOfChar(const String& s, int ch);
String substring(const String& s, int begin);
String substring(const String& s, int begin, int end);
uint16_t charAt(const String& s, int index);
inline int length(const String& s) { return (int)s.size(); }
inline bool startsWith(const String& s, const String& p) { return s.compare(0, p.size(), p) == 0 && s.size() >= p.size(); }
inline bool endsWith(const String& s, const String& p) { return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0; }
inline bool contains(const String& s, const String& p) { return s.find(p) != String::npos; }
// String.getBytes(ISO_8859_1) / new String(bytes, ISO_8859_1) / new String(bytes) (platform default:
// Latin-1 is what the client's byte strings hold)
JArray<int8_t> getBytesLatin1(const String& s);
String newStringLatin1(const JArray<int8_t>& bytes);
String newStringLatin1(const JArray<int8_t>& bytes, int off, int len);

} // namespace jvm

#endif
