// JDK library classes the client uses that are not AWT: Runtime, plus the String/Integer/System helpers that the
// translator maps through tools/java2cpp/jdk-api.txt. No platform (SDL) dependency.
#ifndef RT4_JVM_JDK_H
#define RT4_JVM_JDK_H

#include <cstdint>
#include <string>
#include <vector>

#include "core/Array.h"
#include "jvm/JString.h"

namespace jext {

// java.io.InputStream / OutputStream with Java's default methods (subclasses override read()/write(int)
// and, for speed, the array forms).
class java_io_InputStream : public virtual rt4::Object {
public:
    virtual int read() = 0;
    virtual int read(const rt4::Array<int8_t>& b, int off, int len);
    virtual int available() { return 0; }
    virtual void close() {}
};

class java_io_OutputStream : public virtual rt4::Object {
public:
    virtual void write(int b) = 0;
    virtual void write(const rt4::Array<int8_t>& b, int off, int len);
    virtual void flush() {}
    virtual void close() {}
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
rt4::Array<int8_t> getBytesLatin1(const String& s);
String newStringLatin1(const rt4::Array<int8_t>& bytes);
String newStringLatin1(const rt4::Array<int8_t>& bytes, int off, int len);

} // namespace jvm

#endif
