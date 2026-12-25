#ifndef RT4_JAGSTRING_H
#define RT4_JAGSTRING_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/StringInterface.h"

namespace rt4 {

class HashTable;

class JagString : public StringInterface {
public:
    static jvm::Ref<JagString> EMPTY;
    static jvm::Ref<JagString> NULL_STRING;
    static jvm::Ref<JagString> PERIOD;
    static jvm::JArray<int> CHAR_SORT_ORDER;
    static jvm::Ref<JagString> EMPTY_NAME;
    static jvm::Ref<JagString> PERCENT_SIGN;
    static jvm::Ref<JagString> LINE_BREAK;
    static jvm::Ref<JagString> CLOSE_COLOR_TIMES;
    static jvm::Ref<JagString> WHITE_COLOR_PREFIX;
    static jvm::Ref<JagString> GREEN_COLOR_PREFIX;
    static jvm::Ref<JagString> YELLOW_COLOR_PREFIX;
    static jvm::Ref<JagString> COMMA;
    static jvm::Ref<JagString> CLOSE_COLOR;
    static jvm::Ref<JagString> CLOSE_PAREN_CLOSE_COLOR;
    static jvm::Ref<JagString> COMMA_SPACE;
    static jvm::Ref<JagString> HYPHEN;
    static jvm::Ref<JagString> SPACE;
    static jvm::Ref<JagString> COLON;
    static jvm::Ref<JagString> TIMEZONE;
    static jvm::Ref<HashTable> internCache;
    jvm::JArray<int8_t> chars;
    int length_{};
    bool mutable_ = true;
    static jvm::Monitor classMonitor;  // synchronized (JagString.class) in intern()

    JagString();
    virtual ~JagString();

    static jvm::Ref<JagString> concatenate(jvm::JArray<jvm::Ref<JagString> > parts);
    static jvm::Ref<JagString> concatenateRange(int start, int count, jvm::JArray<jvm::Ref<JagString> > parts);
    static void copy(jvm::JArray<int8_t> src, int srcOff, jvm::JArray<int8_t> dst, int dstOff, int len);
    static jvm::Ref<JagString> parse(jvm::String str);
    static jvm::Ref<JagString> parseInt(int value);
    static jvm::Ref<JagString> parseInt(bool showSign, int value);
    static jvm::Ref<JagString> decodeString(jvm::JArray<int8_t> data, int len, int off);
    static bool isLigature(int ch);
    static jvm::Ref<JagString> parseIntTrue(int value);
    static jvm::Ref<JagString> formatIp(int ip);
    static jvm::Ref<JagString> getNbsp();
    static jvm::Ref<JagString> of(jvm::String string);
    static jvm::Ref<JagString> allocate(int capacity);
    static jvm::Ref<JagString> parseLong(int64_t value);
    static jvm::Ref<JagString> parseLongImpl(int64_t value);
    // Not ported: toUrl and toRelativeUrl. They build
    // URLs for AppletContext.showDocument, which the application lacks (see ScriptRunner::openUrl).
    bool strEquals(jvm::Ref<JagString> other);
    int parseHexString(int radix);
    bool equalsIgnoreCase(jvm::Ref<JagString> other);
    void drawString(int y, int x, jvm::Ref<jext::java_awt_Graphics> g);
    jvm::Ref<JagString> appendString(jvm::Ref<JagString> other);
    jvm::Ref<JagString> toLowerCase();
    jvm::Ref<JagString> encodeMessage();
    int64_t longHashCode();
    int length();
    jvm::Ref<JagString> appendSubstring(jvm::Ref<JagString> src, int from, int to);
    bool isInt();
    jvm::Ref<JagString> reverse();
    jvm::Ref<JagString> toTitleCase();
    int compare(jvm::Ref<JagString> other);
    jvm::Ref<JagString> concatChar(int ch);
    void print();
    bool endsWith(jvm::Ref<JagString> suffix);
    int indexOf(jvm::Ref<JagString> needle);
    int parseInt();
    void setLength(int newLength);
    virtual jvm::String toString();
    void evalInBrowser(jvm::Ref<jext::java_applet_Applet> applet);
    int indexOf(int ch, int fromIndex);
    jvm::Ref<JagString> substring(int from);
    jvm::Ref<JagString> substring(int to, int from);
    bool startsWith(jvm::Ref<JagString> prefix);
    bool equals(jvm::Ref<jvm::JObject> obj);
    int compareTo(jvm::Ref<JagString> other);
    jvm::Ref<JagString> replaceAll(jvm::Ref<JagString> replacement, jvm::Ref<JagString> search);
    int hashCode();
    bool isValidInt();
    bool startsWithIgnoreCase(jvm::Ref<JagString> prefix);
    jvm::Ref<JagString> asString();
    jvm::Ref<JagString> trim();
    jvm::Ref<JagString> replaceSlashWithSpace();
    int indexOf(jvm::Ref<JagString> needle, int fromIndex);
    jvm::JArray<jvm::Ref<JagString> > split(int delim);
    jvm::JArray<int8_t> toByteArray();
    int charAt(int index);
    jvm::Ref<JagString> intern();
    jvm::Ref<JagString> append(int ch);
    jvm::Ref<JagString> fromParameters(jvm::Ref<jext::java_applet_Applet> applet);
    int getHash();
    int stringWidth(jvm::Ref<jext::java_awt_FontMetrics> metrics);
    jvm::Ref<JagString> compact();
    jvm::Ref<jvm::JObject> browserControlCall(jvm::Ref<jext::java_applet_Applet> applet);
    int64_t encode37();
    jvm::Ref<JagString> toBase37Name();
    int encodeString(jvm::JArray<int8_t> dest, int destOff, int len);

    static void clinit();
};

} // namespace rt4

#endif
