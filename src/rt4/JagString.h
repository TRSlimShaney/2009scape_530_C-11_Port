#ifndef RT4_JAGSTRING_H
#define RT4_JAGSTRING_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/StringInterface.h"

namespace rt4 {

class HashTable;

class JagString : public StringInterface {
public:
    static Ref<JagString> EMPTY;
    static Ref<JagString> NULL_STRING;
    static Ref<JagString> PERIOD;
    static JArray<int> CHAR_SORT_ORDER;
    static Ref<JagString> EMPTY_NAME;
    static Ref<JagString> PERCENT_SIGN;
    static Ref<JagString> LINE_BREAK;
    static Ref<JagString> CLOSE_COLOR_TIMES;
    static Ref<JagString> WHITE_COLOR_PREFIX;
    static Ref<JagString> GREEN_COLOR_PREFIX;
    static Ref<JagString> YELLOW_COLOR_PREFIX;
    static Ref<JagString> COMMA;
    static Ref<JagString> CLOSE_COLOR;
    static Ref<JagString> CLOSE_PAREN_CLOSE_COLOR;
    static Ref<JagString> COMMA_SPACE;
    static Ref<JagString> HYPHEN;
    static Ref<JagString> SPACE;
    static Ref<JagString> COLON;
    static Ref<JagString> TIMEZONE;
    static Ref<HashTable> internCache;
    JArray<int8_t> chars;
    int length_{};
    bool mutable_ = true;
    static jvm::Monitor classMonitor;  // synchronized (JagString.class) in intern()

    JagString();
    virtual ~JagString();

    static Ref<JagString> concatenate(JArray<Ref<JagString>> parts);
    static Ref<JagString> concatenateRange(int start, int count, JArray<Ref<JagString>> parts);
    static void copy(JArray<int8_t> src, int srcOff, JArray<int8_t> dst, int dstOff, int len);
    static Ref<JagString> parse(jvm::String str);
    static Ref<JagString> parseInt(int value);
    static Ref<JagString> parseInt(bool showSign, int value);
    static Ref<JagString> decodeString(JArray<int8_t> data, int len, int off);
    static bool isLigature(int ch);
    static Ref<JagString> parseIntTrue(int value);
    static Ref<JagString> formatIp(int ip);
    static Ref<JagString> getNbsp();
    static Ref<JagString> of(jvm::String string);
    static Ref<JagString> allocate(int capacity);
    static Ref<JagString> parseLong(int64_t value);
    static Ref<JagString> parseLongImpl(int64_t value);
    // Not ported: toUrl and toRelativeUrl. They build
    // URLs for AppletContext.showDocument, which the application lacks (see ScriptRunner::openUrl).
    bool strEquals(Ref<JagString> other);
    int parseHexString(int radix);
    bool equalsIgnoreCase(Ref<JagString> other);
    void drawString(int y, int x, Ref<jext::java_awt_Graphics> g);
    Ref<JagString> appendString(Ref<JagString> other);
    Ref<JagString> toLowerCase();
    Ref<JagString> encodeMessage();
    int64_t longHashCode();
    int length();
    Ref<JagString> appendSubstring(Ref<JagString> src, int from, int to);
    bool isInt();
    Ref<JagString> reverse();
    Ref<JagString> toTitleCase();
    int compare(Ref<JagString> other);
    Ref<JagString> concatChar(int ch);
    void print();
    bool endsWith(Ref<JagString> suffix);
    int indexOf(Ref<JagString> needle);
    int parseInt();
    void setLength(int newLength);
    virtual jvm::String toString();
    void evalInBrowser(Ref<jext::java_applet_Applet> applet);
    int indexOf(int ch, int fromIndex);
    Ref<JagString> substring(int from);
    Ref<JagString> substring(int to, int from);
    bool startsWith(Ref<JagString> prefix);
    bool equals(Ref<jvm::JObject> obj);
    int compareTo(Ref<JagString> other);
    Ref<JagString> replaceAll(Ref<JagString> replacement, Ref<JagString> search);
    int hashCode();
    bool isValidInt();
    bool startsWithIgnoreCase(Ref<JagString> prefix);
    Ref<JagString> asString();
    Ref<JagString> trim();
    Ref<JagString> replaceSlashWithSpace();
    int indexOf(Ref<JagString> needle, int fromIndex);
    JArray<Ref<JagString>> split(int delim);
    JArray<int8_t> toByteArray();
    int charAt(int index);
    Ref<JagString> intern();
    Ref<JagString> append(int ch);
    Ref<JagString> fromParameters(Ref<jext::java_applet_Applet> applet);
    int getHash();
    int stringWidth(Ref<jext::java_awt_FontMetrics> metrics);
    Ref<JagString> compact();
    Ref<jvm::JObject> browserControlCall(Ref<jext::java_applet_Applet> applet);
    int64_t encode37();
    Ref<JagString> toBase37Name();
    int encodeString(JArray<int8_t> dest, int destOff, int len);

    static void clinit();
};

} // namespace rt4

#endif
