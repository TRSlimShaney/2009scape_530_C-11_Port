// rt4/JagString.java -> C++11. Hand-ported.
#include "rt4/JagString.h"

#include "rt4/Base37.h"
#include "rt4/BrowserControl.h"
#include "rt4/HashTable.h"
#include "rt4/StringInterface.h"
#include "rt4/StringNode.h"
#include "rt4/gen/JavaExternals.h"
#include <cstdio>

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- JagString -------------------------------------------------------------

jvm::Ref<JagString> JagString::EMPTY;
jvm::Ref<JagString> JagString::NULL_STRING;
jvm::Ref<JagString> JagString::PERIOD;
jvm::JArray<jint> JagString::CHAR_SORT_ORDER;
jvm::Monitor JagString::classMonitor;
jvm::Ref<JagString> JagString::EMPTY_NAME;
jvm::Ref<JagString> JagString::PERCENT_SIGN;
jvm::Ref<JagString> JagString::LINE_BREAK;
jvm::Ref<JagString> JagString::CLOSE_COLOR_TIMES;
jvm::Ref<JagString> JagString::WHITE_COLOR_PREFIX;
jvm::Ref<JagString> JagString::GREEN_COLOR_PREFIX;
jvm::Ref<JagString> JagString::YELLOW_COLOR_PREFIX;
jvm::Ref<JagString> JagString::COMMA;
jvm::Ref<JagString> JagString::CLOSE_COLOR;
jvm::Ref<JagString> JagString::CLOSE_PAREN_CLOSE_COLOR;
jvm::Ref<JagString> JagString::COMMA_SPACE;
jvm::Ref<JagString> JagString::HYPHEN;
jvm::Ref<JagString> JagString::SPACE;
jvm::Ref<JagString> JagString::COLON;
jvm::Ref<JagString> JagString::TIMEZONE;
jvm::Ref<HashTable> JagString::internCache;

JagString::JagString() {
}

JagString::~JagString() {
}

// client!ck.a ([Lclient!na;B)Lclient!na;
jvm::Ref<JagString> JagString::concatenate(jvm::JArray<jvm::Ref<JagString> > parts) {
    if (parts.length() < 2) {
        throw jvm::IllegalArgumentException();
    }
    return concatenateRange(0, parts.length(), parts);
}

// client!jd.a (II[Lclient!na;I)Lclient!na;
jvm::Ref<JagString> JagString::concatenateRange(jint start, jint count, jvm::JArray<jvm::Ref<JagString> > parts) {
    jint totalLen = 0;
    for (jint i = 0; i < count; i++) {
        if (parts[start + i] == nullptr) {
            parts[i + start] = NULL_STRING;
        }
        totalLen += parts[i + start]->length_;
    }
    JArray<jbyte> buf(totalLen);
    jint pos = 0;
    for (jint i = 0; i < count; i++) {
        Ref<JagString> part = parts[i + start];
        copy(part->chars, 0, buf, pos, part->length_);
        pos += part->length_;
    }
    Ref<JagString> result = jnew<JagString>();
    result->length_ = totalLen;
    result->chars = buf;
    return result;
}

// client!kg.a ([BI[BII)V
void JagString::copy(jvm::JArray<jbyte> src, jint srcOff, jvm::JArray<jbyte> dst, jint dstOff, jint len) {
    jint end;
    if (src == dst) {
        if (srcOff == dstOff) {
            return;
        }
        if (dstOff > srcOff && dstOff < srcOff + len) {
            end = len - 1;
            jint srcEnd = srcOff + end;
            jint dstEnd = dstOff + end;
            end = srcEnd - end;
            end += 7;
            while (srcEnd >= end) {
                dst[dstEnd--] = src[srcEnd--];
                dst[dstEnd--] = src[srcEnd--];
                dst[dstEnd--] = src[srcEnd--];
                dst[dstEnd--] = src[srcEnd--];
                dst[dstEnd--] = src[srcEnd--];
                dst[dstEnd--] = src[srcEnd--];
                dst[dstEnd--] = src[srcEnd--];
                dst[dstEnd--] = src[srcEnd--];
            }
            end -= 7;
            while (srcEnd >= end) {
                dst[dstEnd--] = src[srcEnd--];
            }
            return;
        }
    }
    end = len + srcOff;
    jint unrolledEnd = end - 7;
    while (srcOff < unrolledEnd) {
        dst[dstOff++] = src[srcOff++];
        dst[dstOff++] = src[srcOff++];
        dst[dstOff++] = src[srcOff++];
        dst[dstOff++] = src[srcOff++];
        dst[dstOff++] = src[srcOff++];
        dst[dstOff++] = src[srcOff++];
        dst[dstOff++] = src[srcOff++];
        dst[dstOff++] = src[srcOff++];
    }
    end = unrolledEnd + 7;
    while (srcOff < end) {
        dst[dstOff++] = src[srcOff++];
    }
}

// client!cd.a (Ljava/lang/String;B)Lclient!na;
jvm::Ref<JagString> JagString::parse(jvm::String str) {
    // str.getBytes(): the default charset, UTF-8 on Java 18+ (the oracle's JVM). Game literals are ASCII.
    jint len = (jint)str.size();
    Ref<JagString> result = jnew<JagString>();
    jint pos = 0;
    result->chars = JArray<jbyte>(len);
    while (len > pos) {
        jint b = (uint8_t)str[pos++];
        if (b <= 45 && b >= 40) {
            if (pos >= len) {
                break;
            }
            jint b2 = (uint8_t)str[pos++];
            result->chars[result->length_++] = jvm::i2b(b2 + (b + -40) * 43 - 48);
        } else if (b != 0) {
            result->chars[result->length_++] = jvm::i2b(b);
        }
    }
    result->compact();
    return result->intern();
}

// client!jj.b (BI)Lclient!na;
jvm::Ref<JagString> JagString::parseInt(jint value) {
    return parseInt(false, value);
}

// client!q.a (BZII)Lclient!na;
jvm::Ref<JagString> JagString::parseInt(jboolean showSign, jint value) {
    jint digitCount = 1;
    jint tmp = value / 10;
    while (tmp != 0) {
        tmp /= 10;
        digitCount++;
    }
    jint bufLen = digitCount;
    if (value < 0 || showSign) {
        bufLen = digitCount + 1;
    }
    JArray<jbyte> buf(bufLen);
    if (value < 0) {
        buf[0] = 45;
    } else if (showSign) {
        buf[0] = 43;
    }
    for (jint i = 0; i < digitCount; i++) {
        jint digit = value % 10;
        if (digit < 0) {
            digit = -digit;
        }
        if (digit > 9) {
            digit += 39;
        }
        buf[bufLen - i - 1] = jvm::i2b(digit + 48);
        value /= 10;
    }
    Ref<JagString> result = jnew<JagString>();
    result->chars = buf;
    result->length_ = bufLen;
    return result;
}

// client!an.a ([BIII)Lclient!na;
jvm::Ref<JagString> JagString::decodeString(jvm::JArray<jbyte> data, jint len, jint off) {
    Ref<JagString> result = jnew<JagString>();
    result->chars = JArray<jbyte>(len);
    result->length_ = 0;
    for (jint i = off; i < len + off; i++) {
        if (data[i] != 0) {
            result->chars[result->length_++] = data[i];
        }
    }
    return result;
}

// client!bg.d (II)Z
jboolean JagString::isLigature(jint ch) {
    return ch == 198 || ch == 230 || ch == 156 || ch == 140 || ch == 223;
}

// client!ih.a (ZII)Lclient!na;
jvm::Ref<JagString> JagString::parseIntTrue(jint value) {
    return parseInt(true, value);
}

// client!oi.a (II)Lclient!na;
jvm::Ref<JagString> JagString::formatIp(jint ip) {
    return concatenate(JArray<Ref<JagString> >{parseInt((ip >> 24) & 0xFF), PERIOD, parseInt((ip >> 16) & 0xFF), PERIOD, parseInt((ip >> 8) & 0xFF), PERIOD, parseInt(ip & 0xFF)});
}

// client!nb.a (II)Lclient!na;
jvm::Ref<JagString> JagString::getNbsp() {
    Ref<JagString> str = jnew<JagString>();
    str->length_ = 1;
    str->chars = JArray<jbyte>(1);
    str->chars[0] = -96;  // 0xA0 - NBSP
    return str;
}

// client!sj.a (Ljava/lang/String;I)Lclient!na;
jvm::Ref<JagString> JagString::of(jvm::String string) {
    std::string latin1 = jvm::toLatin1(string);
    JArray<jbyte> bytes((jint)latin1.size());
    for (jint i = 0; i < bytes.length(); i++) bytes[i] = (jbyte)(uint8_t)latin1[i];
    Ref<JagString> js = jnew<JagString>();
    js->chars = bytes;
    js->length_ = 0;
    for (jint i = 0; i < bytes.length(); i++) {
        if (bytes[i] != 0) {
            bytes[js->length_++] = bytes[i];
        }
    }
    return js;
}

// client!gn.a (BI)Lclient!na;
jvm::Ref<JagString> JagString::allocate(jint capacity) {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = 0;
    result->chars = JArray<jbyte>(capacity);
    return result;
}

// client!md.a (JB)Lclient!na;
jvm::Ref<JagString> JagString::parseLong(jlong value) {
    return parseLongImpl(value);
}

// client!ej.a (IZIJ)Lclient!na;
jvm::Ref<JagString> JagString::parseLongImpl(jlong value) {
    jlong tmp = value / (jlong)10;
    jint digitCount = 1;
    while (tmp != 0LL) {
        digitCount++;
        tmp /= 10;
    }
    jint bufLen = digitCount;
    if (value < 0LL) {
        bufLen = digitCount + 1;
    }
    JArray<jbyte> buf(bufLen);
    if (value < 0LL) {
        buf[0] = 45;
    }
    for (jint i = 0; i < digitCount; i++) {
        jint digit = (jint)(value % (jlong)10);
        value /= 10;
        if (digit < 0) {
            digit = -digit;
        }
        if (digit > 9) {
            digit += 39;
        }
        buf[bufLen - i - 1] = jvm::i2b(digit + 48);
    }
    Ref<JagString> result = jnew<JagString>();
    result->chars = buf;
    result->length_ = bufLen;
    return result;
}

// client!na.a (Z)Ljava/net/URL;
jvm::Ref<jext::java_net_URL> JagString::toUrl() {
    RT4_NOT_PORTED("JagString.toUrl()");
    /* Java:
    {
        return new URL(new String(this.chars, 0, this.length));
    }
    */
}

// client!na.a (BLclient!na;)Z
jboolean JagString::strEquals(jvm::Ref<JagString> other) {
    if (other == nullptr) {
        return false;
    } else if (other == this) {
        return true;
    } else if (this->length_ == other->length_) {
        JArray<jbyte> otherChars = other->chars;
        JArray<jbyte> thisChars = this->chars;
        for (jint i = 0; i < this->length_; i++) {
            if (thisChars[i] != otherChars[i]) {
                return false;
            }
        }
        return true;
    } else {
        return false;
    }
}

// client!na.a (BI)I
jint JagString::parseHexString(jint radix) {
    bool negative = false;
    bool hasDigit = false;
    jint result = 0;
    for (jint i = 0; i < this->length_; i++) {
        jint digit = this->chars[i] & 0xFF;
        if (i == 0) {
            if (digit == 45) {
                negative = true;
                continue;
            }
            if (digit == 43) {
                continue;
            }
        }
        if (digit >= 48 && digit <= 57) {
            digit -= 48;
        } else if (digit >= 65 && digit <= 90) {
            digit -= 55;
        } else if (digit >= 97 && digit <= 122) {
            digit -= 87;
        } else {
            throw jvm::NumberFormatException();
        }
        if (radix <= digit) {
            throw jvm::NumberFormatException();
        }
        if (negative) {
            digit = -digit;
        }
        jint next = digit + result * radix;
        if (jvm::idiv(next, radix) != result) {
            throw jvm::NumberFormatException();
        }
        result = next;
        hasDigit = true;
    }
    if (!hasDigit) {
        throw jvm::NumberFormatException();
    }
    return result;
}

// client!na.a (ILclient!na;)Z
jboolean JagString::equalsIgnoreCase(jvm::Ref<JagString> other) {
    if (other == nullptr) {
        return false;
    } else if (this->length_ == other->length_) {
        for (jint i = 0; i < this->length_; i++) {
            jbyte c1 = this->chars[i];
            if ((c1 >= 65 && c1 <= 90) || (c1 >= -64 && c1 <= -34 && c1 != -41)) {
                c1 = jvm::i2b(c1 + 32);
            }
            jbyte c2 = other->chars[i];
            if ((c2 >= 65 && c2 <= 90) || (c2 >= -64 && c2 <= -34 && c2 != -41)) {
                c2 = jvm::i2b(c2 + 32);
            }
            if (c1 != c2) {
                return false;
            }
        }
        return true;
    } else {
        return false;
    }
}

// client!na.a (IILjava/awt/Graphics;B)V
void JagString::drawString(jint y, jint x, jvm::Ref<jext::java_awt_Graphics> g) {
    RT4_NOT_PORTED("JagString.drawString(int, int, Graphics)");
    /* Java:
    {
        String str = new String(this.chars, 0, this.length, StandardCharsets.ISO_8859_1);
        g.drawString(str, x, y);
    }
    */
}

// client!na.a (Lclient!na;Z)Lclient!na;
jvm::Ref<JagString> JagString::appendString(jvm::Ref<JagString> other) {
    if (!this->mutable_) {
        throw jvm::IllegalArgumentException();
    }
    if (other->length_ + this->length_ > this->chars.length()) {
        jint newCapacity;
        for (newCapacity = 1; newCapacity < other->length_ + this->length_; newCapacity += newCapacity) {
        }
        JArray<jbyte> newChars(newCapacity);
        copy(this->chars, 0, newChars, 0, this->length_);
        this->chars = newChars;
    }
    copy(other->chars, 0, this->chars, this->length_, other->length_);
    this->length_ += other->length_;
    return Ref<JagString>(this);
}

// client!na.a (I)Lclient!na;
jvm::Ref<JagString> JagString::toLowerCase() {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = this->length_;
    result->chars = JArray<jbyte>(this->length_);
    for (jint i = 0; i < this->length_; i++) {
        jbyte c = this->chars[i];
        if ((c >= 65 && c <= 90) || (c >= -64 && c <= -34 && c != -41)) {
            c = jvm::i2b(c + 32);
        }
        result->chars[i] = c;
    }
    return result;
}

// client!na.b (I)Lclient!na;
jvm::Ref<JagString> JagString::encodeMessage() {
    jbyte state = 2;
    Ref<JagString> result = jnew<JagString>();
    result->length_ = this->length_;
    result->chars = JArray<jbyte>(this->length_);
    for (jint i = 0; i < this->length_; i++) {
        jbyte c = this->chars[i];
        if ((c >= 97 && c <= 122) || !(c < -32 || c > -2 || c == -9)) {
            if (state == 2) {
                c = jvm::i2b(c - 32);
            }
            state = 0;
        } else if ((c >= 65 && c <= 90) || !(c < -64 || c > -34 || c == -41)) {
            if (state == 0) {
                c = jvm::i2b(c + 32);
            }
            state = 0;
        } else if (c == 46 || c == 33 || c == 63) {
            state = 2;
        } else if (c != 32) {
            state = 1;
        } else if (state != 2) {
            state = 1;
        }
        result->chars[i] = c;
    }
    return result;
}

// client!na.c (I)J
jlong JagString::longHashCode() {
    jlong hash = 0LL;
    for (jint i = 0; i < this->length_; i++) {
        hash = (jlong)(this->chars[i] & 0xFF) + jvm::lshl(hash, 5) - hash;
    }
    return hash;
}

// client!na.d (I)I
jint JagString::length() {
    return this->length_;
}

// client!na.a (ILclient!na;II)Lclient!na;
jvm::Ref<JagString> JagString::appendSubstring(jvm::Ref<JagString> src, jint from, jint to) {
    if (!this->mutable_) {
        throw jvm::IllegalArgumentException();
    } else if (from >= 0 && from <= to && to <= src->length_) {
        if (this->length_ + to - from > this->chars.length()) {
            jint newCapacity;
            for (newCapacity = 1; newCapacity < this->length_ + src->length_; newCapacity += newCapacity) {
            }
            JArray<jbyte> newChars(newCapacity);
            copy(this->chars, 0, newChars, 0, this->length_);
            this->chars = newChars;
        }
        copy(src->chars, from, this->chars, this->length_, to - from);
        this->length_ += to - from;
        return Ref<JagString>(this);
    } else {
        throw jvm::IllegalArgumentException();
    }
}

// client!na.f (I)Z
jboolean JagString::isInt() {
    return this->isValidInt();
}

// client!na.b (Z)Lclient!na;
jvm::Ref<JagString> JagString::reverse() {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = this->length_;
    result->chars = JArray<jbyte>(result->length_);
    for (jint i = 0; i < this->length_; i++) {
        result->chars[this->length_ - i - 1] = this->chars[i];
    }
    return result;
}

// client!na.a (B)Lclient!na;
jvm::Ref<JagString> JagString::toTitleCase() {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = this->length_;
    result->chars = JArray<jbyte>(this->length_);
    bool capitalize = true;
    for (jint i = 0; i < this->length_; i++) {
        jbyte c = this->chars[i];
        if (c == 95) {
            capitalize = true;
            result->chars[i] = 32;
        } else if (c >= 97 && c <= 122 && capitalize) {
            capitalize = false;
            result->chars[i] = jvm::i2b(c - 32);
        } else {
            result->chars[i] = c;
            capitalize = false;
        }
    }
    return result;
}

// client!na.b (BLclient!na;)I
jint JagString::compare(jvm::Ref<JagString> other) {
    jint c1 = 0;
    jint c2 = 0;
    jint otherLen = other->length_;
    jint thisLen = this->length_;
    jint thisTotal = this->length_;
    jint otherTotal = other->length_;
    jint thisIdx = 0;
    jint otherIdx = 0;
    while (thisLen != 0 && otherLen != 0) {
        if (c1 == 156 || c1 == 230) {
            c1 = 101;
        } else if (c1 == 140 || c1 == 198) {
            c1 = 69;
        } else if (c1 == 223) {
            c1 = 115;
        } else {
            c1 = this->chars[thisIdx] & 0xFF;
            thisIdx++;
        }
        if (isLigature(c1)) {
            thisTotal++;
        } else {
            thisLen--;
        }
        if (c2 == 156 || c2 == 230) {
            c2 = 101;
        } else if (c2 == 140 || c2 == 198) {
            c2 = 69;
        } else if (c2 == 223) {
            c2 = 115;
        } else {
            c2 = other->chars[otherIdx] & 0xFF;
            otherIdx++;
        }
        if (isLigature(c2)) {
            otherTotal++;
        } else {
            otherLen--;
        }
        if (CHAR_SORT_ORDER[c1] < CHAR_SORT_ORDER[c2]) {
            return -1;
        }
        if (CHAR_SORT_ORDER[c2] < CHAR_SORT_ORDER[c1]) {
            return 1;
        }
    }
    if (otherTotal <= thisTotal) {
        return thisTotal > otherTotal ? 1 : 0;
    } else {
        return -1;
    }
}

// client!na.a (Ljava/net/URL;Z)Ljava/net/URL;
jvm::Ref<jext::java_net_URL> JagString::toRelativeUrl(jvm::Ref<jext::java_net_URL> baseUrl) {
    RT4_NOT_PORTED("JagString.toRelativeUrl(URL)");
    /* Java:
    {
        return new URL(baseUrl, new String(this.chars, 0, this.length));
    }
    */
}

// client!na.a (ZI)Lclient!na;
jvm::Ref<JagString> JagString::concatChar(jint ch) {
    if (ch <= 0 || ch > 255) {
        throw jvm::IllegalArgumentException("invalid char");
    }
    Ref<JagString> result = jnew<JagString>();
    result->chars = JArray<jbyte>(this->length_ + 1);
    result->length_ = this->length_ + 1;
    copy(this->chars, 0, result->chars, 0, this->length_);
    result->chars[this->length_] = jvm::i2b(ch);
    return result;
}

// client!na.c (Z)V
void JagString::print() {
    std::printf("%s\n", this->toString().c_str());
}

// client!na.c (BLclient!na;)Z
jboolean JagString::endsWith(jvm::Ref<JagString> suffix) {
    if (suffix->length_ > this->length_) {
        return false;
    }
    jint start = this->length_ - suffix->length_;
    for (jint i = 0; i < suffix->length_; i++) {
        if (this->chars[start + i] != suffix->chars[i]) {
            return false;
        }
    }
    return true;
}

// client!na.a (Lclient!na;I)I
jint JagString::indexOf(jvm::Ref<JagString> needle) {
    return this->indexOf(needle, 0);
}

// client!na.b (B)I
jint JagString::parseInt() {
    return this->parseHexString(10);
}

// client!na.a (IZ)V
void JagString::setLength(jint newLength) {
    if (!this->mutable_) {
        throw jvm::IllegalArgumentException();
    } else if (newLength < 0) {
        throw jvm::IllegalArgumentException();
    } else {
        jint i;
        if (newLength > this->chars.length()) {
            for (i = 1; i < newLength; i += i) {
            }
            JArray<jbyte> newChars(i);
            copy(this->chars, 0, newChars, 0, this->length_);
            this->chars = newChars;
        }
        for (i = this->length_; i < newLength; i++) {
            this->chars[i] = 32;
        }
        this->length_ = newLength;
    }
}

// client!na.toString ()Ljava/lang/String;
jvm::String JagString::toString() {
    return jvm::fromLatin1(this->chars.data(), this->length_);
}

// client!na.a (ZLjava/applet/Applet;)V
void JagString::evalInBrowser(jvm::Ref<jext::java_applet_Applet> applet) {
    RT4_NOT_PORTED("JagString.evalInBrowser(Applet)");
    /* Java:
    {
        String str = new String(this.chars, 0, this.length);
        BrowserControl.eval(applet, str);
    }
    */
}

// client!na.a (III)I
jint JagString::indexOf(jint ch, jint fromIndex) {
    jbyte b = jvm::i2b(ch);
    for (jint i = fromIndex; i < this->length_; i++) {
        if (this->chars[i] == b) {
            return i;
        }
    }
    return -1;
}

// client!na.a (IB)Lclient!na;
jvm::Ref<JagString> JagString::substring(jint from) {
    return this->substring(this->length_, from);
}

// client!na.b (III)Lclient!na;
jvm::Ref<JagString> JagString::substring(jint to, jint from) {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = to - from;
    result->chars = JArray<jbyte>(to - from);
    copy(this->chars, from, result->chars, 0, result->length_);
    return result;
}

// client!na.b (Lclient!na;I)Z
jboolean JagString::startsWith(jvm::Ref<JagString> prefix) {
    if (this->length_ < prefix->length_) {
        return false;
    }
    for (jint i = 0; i < prefix->length_; i++) {
        if (this->chars[i] != prefix->chars[i]) {
            return false;
        }
    }
    return true;
}

// client!na.equals (Ljava/lang/Object;)Z
jboolean JagString::equals(jvm::Ref<jvm::JObject> obj) {
    if (!jvm::instanceOf<JagString>(obj)) {
        throw jvm::IllegalArgumentException();
    }
    return this->strEquals(jvm::jcast<JagString>(obj));
}

// client!na.c (Lclient!na;I)I
jint JagString::compareTo(jvm::Ref<JagString> other) {
    jint minLen;
    if (other->length_ < this->length_) {
        minLen = other->length_;
    } else {
        minLen = this->length_;
    }
    for (jint i = 0; i < minLen; i++) {
        if ((this->chars[i] & 0xFF) < (other->chars[i] & 0xFF)) {
            return -1;
        }
        if ((other->chars[i] & 0xFF) < (this->chars[i] & 0xFF)) {
            return 1;
        }
    }
    if (other->length_ > this->length_) {
        return -1;
    } else if (other->length_ >= this->length_) {
        return 0;
    } else {
        return 1;
    }
}

// client!na.a (Lclient!na;ZLclient!na;)Lclient!na;
jvm::Ref<JagString> JagString::replaceAll(jvm::Ref<JagString> replacement, jvm::Ref<JagString> search) {
    jint newLen = this->length_;
    jint lenDiff = replacement->length_ - search->length_;
    jint pos = 0;
    while (true) {
        jint idx = this->indexOf(search, pos);
        if (idx < 0) {
            pos = 0;
            Ref<JagString> result = allocate(newLen);
            while (true) {
                jint foundIdx = this->indexOf(search, pos);
                if (foundIdx < 0) {
                    while (pos < this->length_) {
                        result->append(this->chars[pos++] & 0xFF);
                    }
                    return result;
                }
                while (pos < foundIdx) {
                    result->append(this->chars[pos++] & 0xFF);
                }
                result->appendString(replacement);
                pos += search->length_;
            }
        }
        pos = idx + search->length_;
        newLen += lenDiff;
    }
}

// client!na.hashCode ()I
jint JagString::hashCode() {
    return this->getHash();
}

// client!na.b (IZ)Z
jboolean JagString::isValidInt() {
    bool hasDigit = false;
    bool negative = false;
    jint result = 0;
    for (jint i = 0; i < this->length_; i++) {
        jint digit = this->chars[i] & 0xFF;
        if (i == 0) {
            if (digit == 45) {
                negative = true;
                continue;
            }
            if (digit == 43) {
                continue;
            }
        }
        if (digit >= 48 && digit <= 57) {
            digit -= 48;
        } else if (digit >= 65 && digit <= 90) {
            digit -= 55;
        } else if (digit >= 97 && digit <= 122) {
            digit -= 87;
        } else {
            return false;
        }
        if (digit >= 10) {
            return false;
        }
        if (negative) {
            digit = -digit;
        }
        jint next = digit + result * 10;
        if (result != next / 10) {
            return false;
        }
        result = next;
        hasDigit = true;
    }
    return hasDigit;
}

// client!na.d (BLclient!na;)Z
jboolean JagString::startsWithIgnoreCase(jvm::Ref<JagString> prefix) {
    if (this->length_ < prefix->length_) {
        return false;
    }
    for (jint i = 0; i < prefix->length_; i++) {
        jbyte c1 = this->chars[i];
        jbyte c2 = prefix->chars[i];
        if ((c2 >= 65 && c2 <= 90) || (c2 >= -64 && c2 <= -34 && c2 != -41)) {
            c2 = jvm::i2b(c2 + 32);
        }
        if ((c1 >= 65 && c1 <= 90) || (c1 >= -64 && c1 <= -34 && c1 != -41)) {
            c1 = jvm::i2b(c1 + 32);
        }
        if (c1 != c2) {
            return false;
        }
    }
    return true;
}

// client!na.g (I)Lclient!na;
jvm::Ref<JagString> JagString::asString() {
    return Ref<JagString>(this);
}

// client!na.h (I)Lclient!na;
jvm::Ref<JagString> JagString::trim() {
    jint start;
    for (start = 0; start < this->length_ && ((this->chars[start] >= 0 && this->chars[start] <= 32) || (this->chars[start] & 0xFF) == 160); start++) {
    }
    jint end;
    for (end = this->length_; end > start && ((this->chars[end - 1] >= 0 && this->chars[end - 1] <= 32) || (this->chars[end - 1] & 0xFF) == 160); end--) {
    }
    if (start == 0 && this->length_ == end) {
        return Ref<JagString>(this);
    }
    Ref<JagString> result = jnew<JagString>();
    result->length_ = end - start;
    result->chars = JArray<jbyte>(result->length_);
    for (jint i = 0; i < result->length_; i++) {
        result->chars[i] = this->chars[start + i];
    }
    return result;
}

// client!na.c (III)Lclient!na;
jvm::Ref<JagString> JagString::replaceSlashWithSpace() {
    Ref<JagString> str = jnew<JagString>();
    str->length_ = this->length_;
    str->chars = JArray<jbyte>(this->length_);
    for (jint i = 0; i < this->length_; i++) {
        jbyte c = this->chars[i];
        if (c == 47) {
            str->chars[i] = 32;
        } else {
            str->chars[i] = c;
        }
    }
    return str;
}

// client!na.a (Lclient!na;II)I
jint JagString::indexOf(jvm::Ref<JagString> needle, jint fromIndex) {
    jint needleLen = needle->length_;
    if (fromIndex >= this->length_) {
        return needleLen == 0 ? this->length_ : -1;
    }
    if (fromIndex < 0) {
        fromIndex = 0;
    }
    if (needleLen == 0) {
        return fromIndex;
    }
    jint lastStart = this->length_ - needleLen;
    JArray<jbyte> needleChars = needle->chars;
    jbyte firstChar = needleChars[0];
    for (jint i = fromIndex; i <= lastStart; i++) {
        if (firstChar != this->chars[i]) {
            do {
                i++;
                if (i > lastStart) {
                    return -1;
                }
            } while (firstChar != this->chars[i]);
        }
        bool matched = true;
        jint j = i + 1;
        for (jint k = 1; k < needleLen; k++) {
            if (needleChars[k] != this->chars[j]) {
                matched = false;
                break;
            }
            j++;
        }
        if (matched) {
            return i;
        }
    }
    return -1;
}

// client!na.b (IB)[Lclient!na;
jvm::JArray<jvm::Ref<JagString> > JagString::split(jint delim) {
    jint matches = 0;
    for (jint i = 0; i < this->length_; i++) {
        if (delim == this->chars[i]) {
            matches++;
        }
    }
    JArray<Ref<JagString> > parts(matches + 1);
    if (matches == 0) {
        parts[0] = Ref<JagString>(this);
        return parts;
    }
    jint part = 0;
    jint start = 0;
    for (jint i = 0; i < matches; i++) {
        jint end;
        for (end = 0; delim != this->chars[end + start]; end++) {
        }
        parts[part++] = this->substring(start + end, start);
        start += end + 1;
    }
    parts[matches] = this->substring(this->length_, start);
    return parts;
}

// client!na.i (I)[B
jvm::JArray<jbyte> JagString::toByteArray() {
    JArray<jbyte> bytes(this->length_);
    copy(this->chars, 0, bytes, 0, this->length_);
    return bytes;
}

// client!na.c (IB)I
jint JagString::charAt(jint index) {
    return this->chars[index] & 0xFF;
}

// client!na.c (B)Lclient!na;
jvm::Ref<JagString> JagString::intern() {
    jlong hash = this->longHashCode();
    JSYNCHRONIZED(classMonitor);
    Ref<StringNode> node;
    if (internCache == nullptr) {
        internCache = jnew<HashTable>(4096);
    } else {
        for (node = jvm::jcast<StringNode>(internCache->get(hash)); node != nullptr; node = jvm::jcast<StringNode>(internCache->nextWithKey())) {
            if (this->strEquals(node->value)) {
                return node->value;
            }
        }
    }
    node = jnew<StringNode>();
    node->value = Ref<JagString>(this);
    this->mutable_ = false;
    internCache->put(node, hash);
    return Ref<JagString>(this);
}

// client!na.d (IB)Lclient!na;
jvm::Ref<JagString> JagString::append(jint ch) {
    if (ch <= 0 || ch > 255) {
        throw jvm::IllegalArgumentException("invalid char:" + jvm::toString(ch));
    } else if (this->mutable_) {
        if (this->length_ == this->chars.length()) {
            jint newCapacity;
            for (newCapacity = 1; newCapacity <= this->length_; newCapacity += newCapacity) {
            }
            JArray<jbyte> newChars(newCapacity);
            copy(this->chars, 0, newChars, 0, this->length_);
            this->chars = newChars;
        }
        this->chars[this->length_++] = jvm::i2b(ch);
        return Ref<JagString>(this);
    } else {
        throw jvm::IllegalArgumentException();
    }
}

// client!na.a (BLjava/applet/Applet;)Lclient!na;
jvm::Ref<JagString> JagString::fromParameters(jvm::Ref<jext::java_applet_Applet> applet) {
    RT4_NOT_PORTED("JagString.fromParameters(Applet)");
    /* Java:
    {
        String key = new String(this.chars, 0, this.length);
        String value = applet.getParameter(key);
        return value == null ? null : of(value);
    }
    */
}

// client!na.d (Z)I
jint JagString::getHash() {
    jint hash = 0;
    for (jint c = 0; c < this->length_; c++) {
        hash = (this->chars[c] & 0xFF) + jvm::ishl(hash, 5) - hash;
    }
    return hash;
}

// client!na.a (ILjava/awt/FontMetrics;)I
jint JagString::stringWidth(jvm::Ref<jext::java_awt_FontMetrics> metrics) {
    RT4_NOT_PORTED("JagString.stringWidth(FontMetrics)");
    /* Java:
    {
        String str = new String(this.chars, 0, this.length, StandardCharsets.ISO_8859_1);
        return metrics.stringWidth(str);
    }
    */
}

// client!na.d (B)Lclient!na;
jvm::Ref<JagString> JagString::compact() {
    if (!this->mutable_) {
        throw jvm::IllegalArgumentException();
    }
    if (this->chars.length() != this->length_) {
        JArray<jbyte> newChars(this->length_);
        copy(this->chars, 0, newChars, 0, this->length_);
        this->chars = newChars;
    }
    return Ref<JagString>(this);
}

// client!na.a (ILjava/applet/Applet;)Ljava/lang/Object;
jvm::Ref<jvm::JObject> JagString::browserControlCall(jvm::Ref<jext::java_applet_Applet> applet) {
    RT4_NOT_PORTED("JagString.browserControlCall(Applet)");
    /* Java:
    {
        String str = new String(this.chars, 0, this.length);
        Object result = BrowserControl.call(str, applet);
        if (result instanceof String) {
            byte[] bytes = ((String) result).getBytes();
            result = decodeString(bytes, bytes.length, 0);
        }
        return result;
    }
    */
}

// client!na.j (I)J
jlong JagString::encode37() {
    jlong hash = 0LL;
    for (jint i = 0; this->length_ > i && i < 12; i++) {
        jbyte c = this->chars[i];
        hash *= 37LL;
        if (c >= 65 && c <= 90) {
            hash += c + 1 - 65;
        } else if (c >= 97 && c <= 122) {
            hash += c + 1 - 97;
        } else if (c >= 48 && c <= 57) {
            hash += c + 27 - 48;
        }
    }
    while (hash % 37LL == 0LL && hash != 0LL) {
        hash /= 37LL;
    }
    return hash;
}

// client!na.k (I)Lclient!na;
jvm::Ref<JagString> JagString::toBase37Name() {
    Ref<JagString> name = Base37::decode37(this->encode37());
    return name == nullptr ? EMPTY_NAME : name;
}

// client!na.a (Z[BIII)I
jint JagString::encodeString(jvm::JArray<jbyte> dest, jint destOff, jint len) {
    copy(this->chars, 0, dest, destOff, len);
    return len;
}

// static initializers, in Java's textual order
void JagString::clinit() {
    EMPTY = JagString::parse(jvm::String(""));
    NULL_STRING = JagString::parse(jvm::String("null"));
    PERIOD = JagString::parse(jvm::String(")3"));
    CHAR_SORT_ORDER = jvm::JArray<jint>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27,
        28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53,
        54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 73, 74, 76, 78, 83, 84, 85, 86, 91, 92, 93, 94, 95, 97,
        103, 104, 105, 106, 107, 108, 113, 114, 115, 116, 118, 119, 120, 121, 122, 123, 124, 125, 133, 134, 136,
        138, 143, 144, 145, 146, 151, 152, 153, 154, 155, 157, 163, 164, 165, 166, 168, 169, 174, 175, 176, 177,
        180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 97, 199, 200,
        201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 157, 215, 216, 117, 218, 219, 220, 221,
        222, 223, 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242,
        243, 244, 245, 246, 247, 248, 249, 66, 66, 66, 66, 66, 66, 65, 75, 79, 79, 79, 79, 87, 87, 87, 87, 77,
        96, 98, 98, 98, 98, 98, 250, 251, 109, 109, 109, 109, 117, 252, 167, 126, 126, 126, 126, 126, 126, 125,
        135, 139, 139, 139, 139, 147, 147, 147, 147, 137, 156, 158, 158, 158, 158, 158, 253, 254, 170, 170, 170,
        170, 178, 255, 178};
    EMPTY_NAME = JagString::parse(jvm::String(""));
    PERCENT_SIGN = JagString::parse(jvm::String("(U"));
    LINE_BREAK = JagString::parse(jvm::String("<br>"));
    CLOSE_COLOR_TIMES = JagString::parse(jvm::String("<)4col> x"));
    WHITE_COLOR_PREFIX = JagString::parse(jvm::String(" <col=ffffff>"));
    GREEN_COLOR_PREFIX = JagString::parse(jvm::String(" <col=00ff80>"));
    YELLOW_COLOR_PREFIX = JagString::parse(jvm::String(" <col=ffff00>"));
    COMMA = JagString::parse(jvm::String(")1"));
    CLOSE_COLOR = JagString::parse(jvm::String("<)4col>"));
    CLOSE_PAREN_CLOSE_COLOR = JagString::parse(jvm::String("(Y<)4col>"));
    COMMA_SPACE = JagString::parse(jvm::String(")1 "));
    HYPHEN = JagString::parse(jvm::String(")2"));
    SPACE = JagString::parse(jvm::String(" "));
    COLON = JagString::parse(jvm::String(":"));
    TIMEZONE = JagString::parse(jvm::String(" GMT"));
}


} // namespace rt4
