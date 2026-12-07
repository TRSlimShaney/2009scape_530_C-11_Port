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
    virtual jint read() = 0;
    virtual jint read(const jvm::JArray<jbyte>& b, jint off, jint len);
    virtual jint available() { return 0; }
    virtual void close() {}
};

class java_io_OutputStream : public virtual jvm::JObject {
public:
    virtual void write(jint b) = 0;
    virtual void write(const jvm::JArray<jbyte>& b, jint off, jint len);
    virtual void flush() {}
    virtual void close() {}
};

class java_util_zip_CRC32 : public virtual jvm::JObject {
public:
    java_util_zip_CRC32() : crc_(0) {}
    void reset() { crc_ = 0; }
    void update(jint b);
    void update(const jvm::JArray<jbyte>& data, jint off, jint len);
    void update(const jvm::JArray<jbyte>& data) { update(data, 0, data.length()); }
    jlong getValue() const { return (jlong)crc_; }
private:
    uint32_t crc_;
};

// Arbitrary-precision integers: just what RSA in Buffer.rsaenc needs.
class java_math_BigInteger : public virtual jvm::JObject {
public:
    explicit java_math_BigInteger(const jvm::String& decimal);      // new BigInteger(String)
    explicit java_math_BigInteger(const jvm::JArray<jbyte>& twosComplement);  // new BigInteger(byte[])
    jvm::Ref<java_math_BigInteger> modPow(const jvm::Ref<java_math_BigInteger>& exponent, const jvm::Ref<java_math_BigInteger>& m) const;
    jvm::JArray<jbyte> toByteArray() const;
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
    explicit java_util_Date(jlong millis) : millis_(millis) {}
    jlong getTime() const { return millis_; }
private:
    jlong millis_;
};

// java.util.Calendar / GregorianCalendar (Gregorian rules, GMT or the local time zone).
class java_util_Calendar : public virtual jvm::JObject {
public:
    static constexpr jint ERA = 0, YEAR = 1, MONTH = 2, DATE = 5, DAY_OF_MONTH = 5, DAY_OF_YEAR = 6, DAY_OF_WEEK = 7,
        AM_PM = 9, HOUR = 10, HOUR_OF_DAY = 11, MINUTE = 12, SECOND = 13, MILLISECOND = 14;
    static jvm::Ref<java_util_Calendar> getInstance();
    static jvm::Ref<java_util_Calendar> getInstance(const jvm::Ref<java_util_TimeZone>& zone);
    java_util_Calendar();
    void setTime(const jvm::Ref<java_util_Date>& date);
    jvm::Ref<java_util_Date> getTime();
    jlong getTimeInMillis();
    void setTimeInMillis(jlong millis);
    jint get(jint field);
    void set(jint field, jint value);
    void set(jint year, jint month, jint date);
    void clear();
protected:
    void computeFields();
    void computeTime();
    bool gmt_;
    jlong millis_;
    jint fields_[17];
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
    jint capacity() const { return capacity_; }
    jint position() const { return position_; }
    jint limit() const { return limit_; }
    jint remaining() const { return limit_ - position_; }
    jboolean hasRemaining() const { return position_ < limit_; }

    // For the GL layer: where JOGL would point GL (the element at position()).
    void* glAddress() const { return base_ + (size_t)position_ * (size_t)elemSize_; }

protected:
    java_nio_Buffer(const jvm::Ref<jvm::JObject>& storage, char* base, jint elemSize, jint capacity)
        : storage_(storage), base_(base), elemSize_(elemSize), capacity_(capacity), limit_(capacity), position_(0) {}
    void setPosition(jint p);
    void setLimit(jint l);
    jint checkIndex(jint i) const;   // IndexOutOfBoundsException unless 0 <= i < limit

    jvm::Ref<jvm::JObject> storage_;   // the array the buffer reads and writes
    char* base_;                       // element 0
    jint elemSize_;
    jint capacity_, limit_, position_;
};

class java_nio_IntBuffer;
class java_nio_FloatBuffer;

// java.nio.ByteBuffer. allocateDirect and allocate are the same here: "direct" only mattered to
// Java because JOGL needs a stable address, which every buffer here has. wrap() shares the
// array's storage, as Java does. Only the methods the client calls are implemented.
class java_nio_ByteBuffer : public java_nio_Buffer {
public:
    static jvm::Ref<java_nio_ByteBuffer> allocateDirect(jint capacity);
    static jvm::Ref<java_nio_ByteBuffer> allocate(jint capacity) { return allocateDirect(capacity); }
    static jvm::Ref<java_nio_ByteBuffer> wrap(const jvm::JArray<jbyte>& array);
    static jvm::Ref<java_nio_ByteBuffer> wrap(const jvm::JArray<jbyte>& array, jint offset, jint length);

    using java_nio_Buffer::position;
    using java_nio_Buffer::limit;
    jvm::Ref<java_nio_ByteBuffer> position(jint newPosition);
    jvm::Ref<java_nio_ByteBuffer> limit(jint newLimit);
    jvm::Ref<java_nio_ByteBuffer> flip();
    jvm::Ref<java_nio_ByteBuffer> clear();
    jvm::Ref<java_nio_ByteBuffer> rewind();
    jvm::Ref<java_nio_ByteBuffer> put(const jvm::JArray<jbyte>& src, jint offset, jint length);
    jvm::Ref<java_nio_ByteBuffer> put(const jvm::JArray<jbyte>& src) { return put(src, 0, src.length()); }
    jvm::Ref<java_nio_ByteBuffer> put(jbyte b);
    jbyte get(jint index) const;
    jvm::Ref<java_nio_ByteOrder> order() const { return order_; }
    jvm::Ref<java_nio_ByteBuffer> order(const jvm::Ref<java_nio_ByteOrder>& bo);
    // Views of the bytes from position() to limit(), in this buffer's byte order.
    jvm::Ref<java_nio_IntBuffer> asIntBuffer();
    jvm::Ref<java_nio_FloatBuffer> asFloatBuffer();

    // The first byte of the backing storage.
    jbyte* address() const { return reinterpret_cast<jbyte*>(base_); }

    explicit java_nio_ByteBuffer(const jvm::JArray<jbyte>& array);   // use allocateDirect/wrap

private:
    jvm::Ref<java_nio_ByteOrder> order_;
};

// java.nio.IntBuffer / FloatBuffer: an array-backed buffer (wrap, allocate) or a view of a
// ByteBuffer. A view reads in its ByteBuffer's order; Java's views do the same.
class java_nio_IntBuffer : public java_nio_Buffer {
public:
    static jvm::Ref<java_nio_IntBuffer> wrap(const jvm::JArray<jint>& array);
    java_nio_IntBuffer(const jvm::Ref<jvm::JObject>& storage, char* base, jint capacity, bool swap)
        : java_nio_Buffer(storage, base, 4, capacity), swap_(swap) {}
    using java_nio_Buffer::position;
    jvm::Ref<java_nio_IntBuffer> position(jint newPosition) { setPosition(newPosition); return jvm::Ref<java_nio_IntBuffer>(this); }
    jvm::Ref<java_nio_IntBuffer> rewind() { position_ = 0; return jvm::Ref<java_nio_IntBuffer>(this); }
    jint get(jint index) const;
    jvm::Ref<java_nio_IntBuffer> get(const jvm::JArray<jint>& dst, jint offset, jint length);
private:
    bool swap_;
};

class java_nio_FloatBuffer : public java_nio_Buffer {
public:
    static jvm::Ref<java_nio_FloatBuffer> allocate(jint capacity);
    java_nio_FloatBuffer(const jvm::Ref<jvm::JObject>& storage, char* base, jint capacity, bool swap)
        : java_nio_Buffer(storage, base, 4, capacity), swap_(swap) {}
    using java_nio_Buffer::position;
    jvm::Ref<java_nio_FloatBuffer> position(jint newPosition) { setPosition(newPosition); return jvm::Ref<java_nio_FloatBuffer>(this); }
    jvm::Ref<java_nio_FloatBuffer> rewind() { position_ = 0; return jvm::Ref<java_nio_FloatBuffer>(this); }
    jfloat get(jint index) const;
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
jlong runtimeMaxMemory();
jlong runtimeTotalMemory();
jlong runtimeFreeMemory();

// Integer
jint parseInt(const String& s);                 // throws NumberFormatException
jint parseInt(const String& s, jint radix);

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
jlong roundD(jdouble v);
jint roundF(jfloat v);

// java.lang.String (UTF-8 held; the client only uses these on ASCII/Latin-1 text)
String toLowerCase(const String& s);
String toUpperCase(const String& s);
String trim(const String& s);
jint indexOf(const String& s, const String& sub, jint from = 0);
jint indexOfChar(const String& s, jint ch, jint from = 0);
jint lastIndexOfChar(const String& s, jint ch);
String substring(const String& s, jint begin);
String substring(const String& s, jint begin, jint end);
jchar charAt(const String& s, jint index);
inline jint length(const String& s) { return (jint)s.size(); }
inline bool startsWith(const String& s, const String& p) { return s.compare(0, p.size(), p) == 0 && s.size() >= p.size(); }
inline bool endsWith(const String& s, const String& p) { return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0; }
inline bool contains(const String& s, const String& p) { return s.find(p) != String::npos; }
// String.getBytes(ISO_8859_1) / new String(bytes, ISO_8859_1) / new String(bytes) (platform default:
// Latin-1 is what the client's byte strings hold)
JArray<jbyte> getBytesLatin1(const String& s);
String newStringLatin1(const JArray<jbyte>& bytes);
String newStringLatin1(const JArray<jbyte>& bytes, jint off, jint len);

} // namespace jvm

#endif
