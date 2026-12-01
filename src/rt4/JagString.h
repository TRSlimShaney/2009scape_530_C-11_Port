// rt4/JagString.java -> C++11. Hand-ported.
#ifndef RT4_JAGSTRING_H
#define RT4_JAGSTRING_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/StringInterface.h"

namespace rt4 {

class HashTable;

// client!na
class JagString : public StringInterface {  // Java class
public:
    static jvm::Ref<JagString> EMPTY;  // client!pa.O Lclient!na;
    static jvm::Ref<JagString> NULL_STRING;  // client!pi.Q Lclient!na;
    static jvm::Ref<JagString> PERIOD;  // client!t.C Lclient!na;
    static jvm::JArray<jint> CHAR_SORT_ORDER;  // client!vk.a [I
    static jvm::Ref<JagString> EMPTY_NAME;  // client!sh.e Lclient!na;
    static jvm::Ref<JagString> PERCENT_SIGN;  // client!dm.n Lclient!na;
    static jvm::Ref<JagString> LINE_BREAK;  // client!wa.pb Lclient!na;
    static jvm::Ref<JagString> CLOSE_COLOR_TIMES;  // client!ed.H Lclient!na;
    static jvm::Ref<JagString> WHITE_COLOR_PREFIX;  // client!je.db Lclient!na;
    static jvm::Ref<JagString> GREEN_COLOR_PREFIX;  // client!uf.s Lclient!na;
    static jvm::Ref<JagString> YELLOW_COLOR_PREFIX;  // client!wj.b Lclient!na;
    static jvm::Ref<JagString> COMMA;  // client!mi.R Lclient!na;
    static jvm::Ref<JagString> CLOSE_COLOR;  // client!sj.w Lclient!na;
    static jvm::Ref<JagString> CLOSE_PAREN_CLOSE_COLOR;  // client!jb.c Lclient!na;
    static jvm::Ref<JagString> COMMA_SPACE;  // client!fn.Z Lclient!na;
    static jvm::Ref<JagString> HYPHEN;  // client!wb.a Lclient!na;
    static jvm::Ref<JagString> SPACE;  // client!dm.j Lclient!na;
    static jvm::Ref<JagString> COLON;  // client!vh.c Lclient!na;
    static jvm::Ref<JagString> TIMEZONE;  // client!ee.a Lclient!na;
    static jvm::Ref<HashTable> internCache;  // client!li.w Lclient!sc;
    jvm::JArray<jbyte> chars;  // client!na.T [B
    jint length_{};  // client!na.lb I
    jboolean mutable_ = true;  // client!na.N Z
    static jvm::Monitor classMonitor;  // synchronized (JagString.class) in intern()

    JagString();
    virtual ~JagString();

    static jvm::Ref<JagString> concatenate(jvm::JArray<jvm::Ref<JagString> > parts);  // client!ck.a ([Lclient!na;B)Lclient!na;
    static jvm::Ref<JagString> concatenateRange(jint start, jint count, jvm::JArray<jvm::Ref<JagString> > parts);  // client!jd.a (II[Lclient!na;I)Lclient!na;
    static void copy(jvm::JArray<jbyte> src, jint srcOff, jvm::JArray<jbyte> dst, jint dstOff, jint len);  // client!kg.a ([BI[BII)V
    static jvm::Ref<JagString> parse(jvm::String str);  // client!cd.a (Ljava/lang/String;B)Lclient!na;
    static jvm::Ref<JagString> parseInt(jint value);  // client!jj.b (BI)Lclient!na;
    static jvm::Ref<JagString> parseInt(jboolean showSign, jint value);  // client!q.a (BZII)Lclient!na;
    static jvm::Ref<JagString> decodeString(jvm::JArray<jbyte> data, jint len, jint off);  // client!an.a ([BIII)Lclient!na;
    static jboolean isLigature(jint ch);  // client!bg.d (II)Z
    static jvm::Ref<JagString> parseIntTrue(jint value);  // client!ih.a (ZII)Lclient!na;
    static jvm::Ref<JagString> formatIp(jint ip);  // client!oi.a (II)Lclient!na;
    static jvm::Ref<JagString> getNbsp();  // client!nb.a (II)Lclient!na;
    static jvm::Ref<JagString> of(jvm::String string);  // client!sj.a (Ljava/lang/String;I)Lclient!na;
    static jvm::Ref<JagString> allocate(jint capacity);  // client!gn.a (BI)Lclient!na;
    static jvm::Ref<JagString> parseLong(jlong value);  // client!md.a (JB)Lclient!na;
    static jvm::Ref<JagString> parseLongImpl(jlong value);  // client!ej.a (IZIJ)Lclient!na;
    jvm::Ref<jext::java_net_URL> toUrl();  // client!na.a (Z)Ljava/net/URL;
    jboolean strEquals(jvm::Ref<JagString> other);  // client!na.a (BLclient!na;)Z
    jint parseHexString(jint radix);  // client!na.a (BI)I
    jboolean equalsIgnoreCase(jvm::Ref<JagString> other);  // client!na.a (ILclient!na;)Z
    void drawString(jint y, jint x, jvm::Ref<jext::java_awt_Graphics> g);  // client!na.a (IILjava/awt/Graphics;B)V
    jvm::Ref<JagString> appendString(jvm::Ref<JagString> other);  // client!na.a (Lclient!na;Z)Lclient!na;
    jvm::Ref<JagString> toLowerCase();  // client!na.a (I)Lclient!na;
    jvm::Ref<JagString> encodeMessage();  // client!na.b (I)Lclient!na;
    jlong longHashCode();  // client!na.c (I)J
    jint length();  // client!na.d (I)I
    jvm::Ref<JagString> appendSubstring(jvm::Ref<JagString> src, jint from, jint to);  // client!na.a (ILclient!na;II)Lclient!na;
    jboolean isInt();  // client!na.f (I)Z
    jvm::Ref<JagString> reverse();  // client!na.b (Z)Lclient!na;
    jvm::Ref<JagString> toTitleCase();  // client!na.a (B)Lclient!na;
    jint compare(jvm::Ref<JagString> other);  // client!na.b (BLclient!na;)I
    jvm::Ref<jext::java_net_URL> toRelativeUrl(jvm::Ref<jext::java_net_URL> baseUrl);  // client!na.a (Ljava/net/URL;Z)Ljava/net/URL;
    jvm::Ref<JagString> concatChar(jint ch);  // client!na.a (ZI)Lclient!na;
    void print();  // client!na.c (Z)V
    jboolean endsWith(jvm::Ref<JagString> suffix);  // client!na.c (BLclient!na;)Z
    jint indexOf(jvm::Ref<JagString> needle);  // client!na.a (Lclient!na;I)I
    jint parseInt();  // client!na.b (B)I
    void setLength(jint newLength);  // client!na.a (IZ)V
    virtual jvm::String toString();  // client!na.toString ()Ljava/lang/String;
    void evalInBrowser(jvm::Ref<jext::java_applet_Applet> applet);  // client!na.a (ZLjava/applet/Applet;)V
    jint indexOf(jint ch, jint fromIndex);  // client!na.a (III)I
    jvm::Ref<JagString> substring(jint from);  // client!na.a (IB)Lclient!na;
    jvm::Ref<JagString> substring(jint to, jint from);  // client!na.b (III)Lclient!na;
    jboolean startsWith(jvm::Ref<JagString> prefix);  // client!na.b (Lclient!na;I)Z
    jboolean equals(jvm::Ref<jvm::JObject> obj);  // client!na.equals (Ljava/lang/Object;)Z
    jint compareTo(jvm::Ref<JagString> other);  // client!na.c (Lclient!na;I)I
    jvm::Ref<JagString> replaceAll(jvm::Ref<JagString> replacement, jvm::Ref<JagString> search);  // client!na.a (Lclient!na;ZLclient!na;)Lclient!na;
    jint hashCode();  // client!na.hashCode ()I
    jboolean isValidInt();  // client!na.b (IZ)Z
    jboolean startsWithIgnoreCase(jvm::Ref<JagString> prefix);  // client!na.d (BLclient!na;)Z
    jvm::Ref<JagString> asString();  // client!na.g (I)Lclient!na;
    jvm::Ref<JagString> trim();  // client!na.h (I)Lclient!na;
    jvm::Ref<JagString> replaceSlashWithSpace();  // client!na.c (III)Lclient!na;
    jint indexOf(jvm::Ref<JagString> needle, jint fromIndex);  // client!na.a (Lclient!na;II)I
    jvm::JArray<jvm::Ref<JagString> > split(jint delim);  // client!na.b (IB)[Lclient!na;
    jvm::JArray<jbyte> toByteArray();  // client!na.i (I)[B
    jint charAt(jint index);  // client!na.c (IB)I
    jvm::Ref<JagString> intern();  // client!na.c (B)Lclient!na;
    jvm::Ref<JagString> append(jint ch);  // client!na.d (IB)Lclient!na;
    jvm::Ref<JagString> fromParameters(jvm::Ref<jext::java_applet_Applet> applet);  // client!na.a (BLjava/applet/Applet;)Lclient!na;
    jint getHash();  // client!na.d (Z)I
    jint stringWidth(jvm::Ref<jext::java_awt_FontMetrics> metrics);  // client!na.a (ILjava/awt/FontMetrics;)I
    jvm::Ref<JagString> compact();  // client!na.d (B)Lclient!na;
    jvm::Ref<jvm::JObject> browserControlCall(jvm::Ref<jext::java_applet_Applet> applet);  // client!na.a (ILjava/applet/Applet;)Ljava/lang/Object;
    jlong encode37();  // client!na.j (I)J
    jvm::Ref<JagString> toBase37Name();  // client!na.k (I)Lclient!na;
    jint encodeString(jvm::JArray<jbyte> dest, jint destOff, jint len);  // client!na.a (Z[BIII)I

    static void clinit();
};

} // namespace rt4

#endif
