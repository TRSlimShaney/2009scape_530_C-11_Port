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

jvm::Ref<JagString> JagString::EMPTY;
jvm::Ref<JagString> JagString::NULL_STRING;
jvm::Ref<JagString> JagString::PERIOD;
jvm::JArray<int> JagString::CHAR_SORT_ORDER;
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

jvm::Ref<JagString> JagString::concatenate(jvm::JArray<jvm::Ref<JagString> > parts) {
    if (parts.length() < 2) {
        throw jvm::IllegalArgumentException();
    }
    return concatenateRange(0, parts.length(), parts);
}

jvm::Ref<JagString> JagString::concatenateRange(int start, int count, jvm::JArray<jvm::Ref<JagString> > parts) {
    int totalLen = 0;
    for (int i = 0; i < count; i++) {
        if (parts[start + i] == nullptr) {
            parts[i + start] = NULL_STRING;
        }
        totalLen += parts[i + start]->length_;
    }
    JArray<int8_t> buf(totalLen);
    int pos = 0;
    for (int i = 0; i < count; i++) {
        Ref<JagString> part = parts[i + start];
        copy(part->chars, 0, buf, pos, part->length_);
        pos += part->length_;
    }
    Ref<JagString> result = jnew<JagString>();
    result->length_ = totalLen;
    result->chars = buf;
    return result;
}

void JagString::copy(jvm::JArray<int8_t> src, int srcOff, jvm::JArray<int8_t> dst, int dstOff, int len) {
    int end;
    if (src == dst) {
        if (srcOff == dstOff) {
            return;
        }
        if (dstOff > srcOff && dstOff < srcOff + len) {
            end = len - 1;
            int srcEnd = srcOff + end;
            int dstEnd = dstOff + end;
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
    int unrolledEnd = end - 7;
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

jvm::Ref<JagString> JagString::parse(jvm::String str) {
    // str.getBytes(): the default charset, UTF-8 on Java 18+ (the oracle's JVM). Game literals are ASCII.
    int len = (int)str.size();
    Ref<JagString> result = jnew<JagString>();
    int pos = 0;
    result->chars = JArray<int8_t>(len);
    while (len > pos) {
        int b = (uint8_t)str[pos++];
        if (b <= 45 && b >= 40) {
            if (pos >= len) {
                break;
            }
            int b2 = (uint8_t)str[pos++];
            result->chars[result->length_++] = jvm::i2b(b2 + (b + -40) * 43 - 48);
        } else if (b != 0) {
            result->chars[result->length_++] = jvm::i2b(b);
        }
    }
    result->compact();
    return result->intern();
}

jvm::Ref<JagString> JagString::parseInt(int value) {
    return parseInt(false, value);
}

jvm::Ref<JagString> JagString::parseInt(bool showSign, int value) {
    int digitCount = 1;
    int tmp = value / 10;
    while (tmp != 0) {
        tmp /= 10;
        digitCount++;
    }
    int bufLen = digitCount;
    if (value < 0 || showSign) {
        bufLen = digitCount + 1;
    }
    JArray<int8_t> buf(bufLen);
    if (value < 0) {
        buf[0] = 45;
    } else if (showSign) {
        buf[0] = 43;
    }
    for (int i = 0; i < digitCount; i++) {
        int digit = value % 10;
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

jvm::Ref<JagString> JagString::decodeString(jvm::JArray<int8_t> data, int len, int off) {
    Ref<JagString> result = jnew<JagString>();
    result->chars = JArray<int8_t>(len);
    result->length_ = 0;
    for (int i = off; i < len + off; i++) {
        if (data[i] != 0) {
            result->chars[result->length_++] = data[i];
        }
    }
    return result;
}

bool JagString::isLigature(int ch) {
    return ch == 198 || ch == 230 || ch == 156 || ch == 140 || ch == 223;
}

jvm::Ref<JagString> JagString::parseIntTrue(int value) {
    return parseInt(true, value);
}

jvm::Ref<JagString> JagString::formatIp(int ip) {
    return concatenate(JArray<Ref<JagString> >{parseInt((ip >> 24) & 0xFF), PERIOD, parseInt((ip >> 16) & 0xFF), PERIOD, parseInt((ip >> 8) & 0xFF), PERIOD, parseInt(ip & 0xFF)});
}

jvm::Ref<JagString> JagString::getNbsp() {
    Ref<JagString> str = jnew<JagString>();
    str->length_ = 1;
    str->chars = JArray<int8_t>(1);
    str->chars[0] = -96;  // 0xA0 - NBSP
    return str;
}

jvm::Ref<JagString> JagString::of(jvm::String string) {
    std::string latin1 = jvm::toLatin1(string);
    JArray<int8_t> bytes((int)latin1.size());
    for (int i = 0; i < bytes.length(); i++) bytes[i] = (int8_t)(uint8_t)latin1[i];
    Ref<JagString> js = jnew<JagString>();
    js->chars = bytes;
    js->length_ = 0;
    for (int i = 0; i < bytes.length(); i++) {
        if (bytes[i] != 0) {
            bytes[js->length_++] = bytes[i];
        }
    }
    return js;
}

jvm::Ref<JagString> JagString::allocate(int capacity) {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = 0;
    result->chars = JArray<int8_t>(capacity);
    return result;
}

jvm::Ref<JagString> JagString::parseLong(int64_t value) {
    return parseLongImpl(value);
}

jvm::Ref<JagString> JagString::parseLongImpl(int64_t value) {
    int64_t tmp = value / (int64_t)10;
    int digitCount = 1;
    while (tmp != 0LL) {
        digitCount++;
        tmp /= 10;
    }
    int bufLen = digitCount;
    if (value < 0LL) {
        bufLen = digitCount + 1;
    }
    JArray<int8_t> buf(bufLen);
    if (value < 0LL) {
        buf[0] = 45;
    }
    for (int i = 0; i < digitCount; i++) {
        int digit = (int)(value % (int64_t)10);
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

bool JagString::strEquals(jvm::Ref<JagString> other) {
    if (other == nullptr) {
        return false;
    } else if (other == this) {
        return true;
    } else if (length_ == other->length_) {
        JArray<int8_t> otherChars = other->chars;
        JArray<int8_t> thisChars = chars;
        for (int i = 0; i < length_; i++) {
            if (thisChars[i] != otherChars[i]) {
                return false;
            }
        }
        return true;
    } else {
        return false;
    }
}

int JagString::parseHexString(int radix) {
    bool negative = false;
    bool hasDigit = false;
    int result = 0;
    for (int i = 0; i < length_; i++) {
        int digit = chars[i] & 0xFF;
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
        int next = digit + result * radix;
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

bool JagString::equalsIgnoreCase(jvm::Ref<JagString> other) {
    if (other == nullptr) {
        return false;
    } else if (length_ == other->length_) {
        for (int i = 0; i < length_; i++) {
            int8_t c1 = chars[i];
            if ((c1 >= 65 && c1 <= 90) || (c1 >= -64 && c1 <= -34 && c1 != -41)) {
                c1 = jvm::i2b(c1 + 32);
            }
            int8_t c2 = other->chars[i];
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

void JagString::drawString(int y, int x, jvm::Ref<jext::java_awt_Graphics> g) {
    jvm::String str = jvm::newStringLatin1(chars, 0, length_);
    g->drawString(str, x, y);
}

jvm::Ref<JagString> JagString::appendString(jvm::Ref<JagString> other) {
    if (!mutable_) {
        throw jvm::IllegalArgumentException();
    }
    if (other->length_ + length_ > chars.length()) {
        int newCapacity;
        for (newCapacity = 1; newCapacity < other->length_ + length_; newCapacity += newCapacity) {
        }
        JArray<int8_t> newChars(newCapacity);
        copy(chars, 0, newChars, 0, length_);
        chars = newChars;
    }
    copy(other->chars, 0, chars, length_, other->length_);
    length_ += other->length_;
    return Ref<JagString>(this);
}

jvm::Ref<JagString> JagString::toLowerCase() {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = length_;
    result->chars = JArray<int8_t>(length_);
    for (int i = 0; i < length_; i++) {
        int8_t c = chars[i];
        if ((c >= 65 && c <= 90) || (c >= -64 && c <= -34 && c != -41)) {
            c = jvm::i2b(c + 32);
        }
        result->chars[i] = c;
    }
    return result;
}

jvm::Ref<JagString> JagString::encodeMessage() {
    int8_t state = 2;
    Ref<JagString> result = jnew<JagString>();
    result->length_ = length_;
    result->chars = JArray<int8_t>(length_);
    for (int i = 0; i < length_; i++) {
        int8_t c = chars[i];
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

int64_t JagString::longHashCode() {
    int64_t hash = 0LL;
    for (int i = 0; i < length_; i++) {
        hash = (int64_t)(chars[i] & 0xFF) + jvm::lshl(hash, 5) - hash;
    }
    return hash;
}

int JagString::length() {
    return length_;
}

jvm::Ref<JagString> JagString::appendSubstring(jvm::Ref<JagString> src, int from, int to) {
    if (!mutable_) {
        throw jvm::IllegalArgumentException();
    } else if (from >= 0 && from <= to && to <= src->length_) {
        if (length_ + to - from > chars.length()) {
            int newCapacity;
            for (newCapacity = 1; newCapacity < length_ + src->length_; newCapacity += newCapacity) {
            }
            JArray<int8_t> newChars(newCapacity);
            copy(chars, 0, newChars, 0, length_);
            chars = newChars;
        }
        copy(src->chars, from, chars, length_, to - from);
        length_ += to - from;
        return Ref<JagString>(this);
    } else {
        throw jvm::IllegalArgumentException();
    }
}

bool JagString::isInt() {
    return isValidInt();
}

jvm::Ref<JagString> JagString::reverse() {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = length_;
    result->chars = JArray<int8_t>(result->length_);
    for (int i = 0; i < length_; i++) {
        result->chars[length_ - i - 1] = chars[i];
    }
    return result;
}

jvm::Ref<JagString> JagString::toTitleCase() {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = length_;
    result->chars = JArray<int8_t>(length_);
    bool capitalize = true;
    for (int i = 0; i < length_; i++) {
        int8_t c = chars[i];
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

int JagString::compare(jvm::Ref<JagString> other) {
    int c1 = 0;
    int c2 = 0;
    int otherLen = other->length_;
    int thisLen = length_;
    int thisTotal = length_;
    int otherTotal = other->length_;
    int thisIdx = 0;
    int otherIdx = 0;
    while (thisLen != 0 && otherLen != 0) {
        if (c1 == 156 || c1 == 230) {
            c1 = 101;
        } else if (c1 == 140 || c1 == 198) {
            c1 = 69;
        } else if (c1 == 223) {
            c1 = 115;
        } else {
            c1 = chars[thisIdx] & 0xFF;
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

jvm::Ref<JagString> JagString::concatChar(int ch) {
    if (ch <= 0 || ch > 255) {
        throw jvm::IllegalArgumentException("invalid char");
    }
    Ref<JagString> result = jnew<JagString>();
    result->chars = JArray<int8_t>(length_ + 1);
    result->length_ = length_ + 1;
    copy(chars, 0, result->chars, 0, length_);
    result->chars[length_] = jvm::i2b(ch);
    return result;
}

void JagString::print() {
    std::printf("%s\n", toString().c_str());
}

bool JagString::endsWith(jvm::Ref<JagString> suffix) {
    if (suffix->length_ > length_) {
        return false;
    }
    int start = length_ - suffix->length_;
    for (int i = 0; i < suffix->length_; i++) {
        if (chars[start + i] != suffix->chars[i]) {
            return false;
        }
    }
    return true;
}

int JagString::indexOf(jvm::Ref<JagString> needle) {
    return indexOf(needle, 0);
}

int JagString::parseInt() {
    return parseHexString(10);
}

void JagString::setLength(int newLength) {
    if (!mutable_) {
        throw jvm::IllegalArgumentException();
    } else if (newLength < 0) {
        throw jvm::IllegalArgumentException();
    } else {
        int i;
        if (newLength > chars.length()) {
            for (i = 1; i < newLength; i += i) {
            }
            JArray<int8_t> newChars(i);
            copy(chars, 0, newChars, 0, length_);
            chars = newChars;
        }
        for (i = length_; i < newLength; i++) {
            chars[i] = 32;
        }
        length_ = newLength;
    }
}

jvm::String JagString::toString() {
    return jvm::fromLatin1(chars.data(), length_);
}

void JagString::evalInBrowser(jvm::Ref<jext::java_applet_Applet> applet) {
    jvm::String str = jvm::newStringLatin1(chars, 0, length_);
    BrowserControl::eval(applet, str);
}

int JagString::indexOf(int ch, int fromIndex) {
    int8_t b = jvm::i2b(ch);
    for (int i = fromIndex; i < length_; i++) {
        if (chars[i] == b) {
            return i;
        }
    }
    return -1;
}

jvm::Ref<JagString> JagString::substring(int from) {
    return substring(length_, from);
}

jvm::Ref<JagString> JagString::substring(int to, int from) {
    Ref<JagString> result = jnew<JagString>();
    result->length_ = to - from;
    result->chars = JArray<int8_t>(to - from);
    copy(chars, from, result->chars, 0, result->length_);
    return result;
}

bool JagString::startsWith(jvm::Ref<JagString> prefix) {
    if (length_ < prefix->length_) {
        return false;
    }
    for (int i = 0; i < prefix->length_; i++) {
        if (chars[i] != prefix->chars[i]) {
            return false;
        }
    }
    return true;
}

bool JagString::equals(jvm::Ref<jvm::JObject> obj) {
    if (!jvm::instanceOf<JagString>(obj)) {
        throw jvm::IllegalArgumentException();
    }
    return strEquals(jvm::jcast<JagString>(obj));
}

int JagString::compareTo(jvm::Ref<JagString> other) {
    int minLen;
    if (other->length_ < length_) {
        minLen = other->length_;
    } else {
        minLen = length_;
    }
    for (int i = 0; i < minLen; i++) {
        if ((chars[i] & 0xFF) < (other->chars[i] & 0xFF)) {
            return -1;
        }
        if ((other->chars[i] & 0xFF) < (chars[i] & 0xFF)) {
            return 1;
        }
    }
    if (other->length_ > length_) {
        return -1;
    } else if (other->length_ >= length_) {
        return 0;
    } else {
        return 1;
    }
}

jvm::Ref<JagString> JagString::replaceAll(jvm::Ref<JagString> replacement, jvm::Ref<JagString> search) {
    int newLen = length_;
    int lenDiff = replacement->length_ - search->length_;
    int pos = 0;
    while (true) {
        int idx = indexOf(search, pos);
        if (idx < 0) {
            pos = 0;
            Ref<JagString> result = allocate(newLen);
            while (true) {
                int foundIdx = indexOf(search, pos);
                if (foundIdx < 0) {
                    while (pos < length_) {
                        result->append(chars[pos++] & 0xFF);
                    }
                    return result;
                }
                while (pos < foundIdx) {
                    result->append(chars[pos++] & 0xFF);
                }
                result->appendString(replacement);
                pos += search->length_;
            }
        }
        pos = idx + search->length_;
        newLen += lenDiff;
    }
}

int JagString::hashCode() {
    return getHash();
}

bool JagString::isValidInt() {
    bool hasDigit = false;
    bool negative = false;
    int result = 0;
    for (int i = 0; i < length_; i++) {
        int digit = chars[i] & 0xFF;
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
        int next = digit + result * 10;
        if (result != next / 10) {
            return false;
        }
        result = next;
        hasDigit = true;
    }
    return hasDigit;
}

bool JagString::startsWithIgnoreCase(jvm::Ref<JagString> prefix) {
    if (length_ < prefix->length_) {
        return false;
    }
    for (int i = 0; i < prefix->length_; i++) {
        int8_t c1 = chars[i];
        int8_t c2 = prefix->chars[i];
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

jvm::Ref<JagString> JagString::asString() {
    return Ref<JagString>(this);
}

jvm::Ref<JagString> JagString::trim() {
    int start;
    for (start = 0; start < length_ && ((chars[start] >= 0 && chars[start] <= 32) || (chars[start] & 0xFF) == 160); start++) {
    }
    int end;
    for (end = length_; end > start && ((chars[end - 1] >= 0 && chars[end - 1] <= 32) || (chars[end - 1] & 0xFF) == 160); end--) {
    }
    if (start == 0 && length_ == end) {
        return Ref<JagString>(this);
    }
    Ref<JagString> result = jnew<JagString>();
    result->length_ = end - start;
    result->chars = JArray<int8_t>(result->length_);
    for (int i = 0; i < result->length_; i++) {
        result->chars[i] = chars[start + i];
    }
    return result;
}

jvm::Ref<JagString> JagString::replaceSlashWithSpace() {
    Ref<JagString> str = jnew<JagString>();
    str->length_ = length_;
    str->chars = JArray<int8_t>(length_);
    for (int i = 0; i < length_; i++) {
        int8_t c = chars[i];
        if (c == 47) {
            str->chars[i] = 32;
        } else {
            str->chars[i] = c;
        }
    }
    return str;
}

int JagString::indexOf(jvm::Ref<JagString> needle, int fromIndex) {
    int needleLen = needle->length_;
    if (fromIndex >= length_) {
        return needleLen == 0 ? length_ : -1;
    }
    if (fromIndex < 0) {
        fromIndex = 0;
    }
    if (needleLen == 0) {
        return fromIndex;
    }
    int lastStart = length_ - needleLen;
    JArray<int8_t> needleChars = needle->chars;
    int8_t firstChar = needleChars[0];
    for (int i = fromIndex; i <= lastStart; i++) {
        if (firstChar != chars[i]) {
            do {
                i++;
                if (i > lastStart) {
                    return -1;
                }
            } while (firstChar != chars[i]);
        }
        bool matched = true;
        int j = i + 1;
        for (int k = 1; k < needleLen; k++) {
            if (needleChars[k] != chars[j]) {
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

jvm::JArray<jvm::Ref<JagString> > JagString::split(int delim) {
    int matches = 0;
    for (int i = 0; i < length_; i++) {
        if (delim == chars[i]) {
            matches++;
        }
    }
    JArray<Ref<JagString> > parts(matches + 1);
    if (matches == 0) {
        parts[0] = Ref<JagString>(this);
        return parts;
    }
    int part = 0;
    int start = 0;
    for (int i = 0; i < matches; i++) {
        int end;
        for (end = 0; delim != chars[end + start]; end++) {
        }
        parts[part++] = substring(start + end, start);
        start += end + 1;
    }
    parts[matches] = substring(length_, start);
    return parts;
}

jvm::JArray<int8_t> JagString::toByteArray() {
    JArray<int8_t> bytes(length_);
    copy(chars, 0, bytes, 0, length_);
    return bytes;
}

int JagString::charAt(int index) {
    return chars[index] & 0xFF;
}

jvm::Ref<JagString> JagString::intern() {
    int64_t hash = longHashCode();
    JSYNCHRONIZED(classMonitor);
    Ref<StringNode> node;
    if (internCache == nullptr) {
        internCache = jnew<HashTable>(4096);
    } else {
        for (node = jvm::jcast<StringNode>(internCache->get(hash)); node != nullptr; node = jvm::jcast<StringNode>(internCache->nextWithKey())) {
            if (strEquals(node->value)) {
                return node->value;
            }
        }
    }
    node = jnew<StringNode>();
    node->value = Ref<JagString>(this);
    mutable_ = false;
    internCache->put(node, hash);
    return Ref<JagString>(this);
}

jvm::Ref<JagString> JagString::append(int ch) {
    if (ch <= 0 || ch > 255) {
        throw jvm::IllegalArgumentException("invalid char:" + jvm::toString(ch));
    } else if (mutable_) {
        if (length_ == chars.length()) {
            int newCapacity;
            for (newCapacity = 1; newCapacity <= length_; newCapacity += newCapacity) {
            }
            JArray<int8_t> newChars(newCapacity);
            copy(chars, 0, newChars, 0, length_);
            chars = newChars;
        }
        chars[length_++] = jvm::i2b(ch);
        return Ref<JagString>(this);
    } else {
        throw jvm::IllegalArgumentException();
    }
}

jvm::Ref<JagString> JagString::fromParameters(jvm::Ref<jext::java_applet_Applet> applet) {
    // Java: applet.getParameter(key), which asks the page's AppletStub. The application has no page,
    // so there is no stub, and java.applet.Applet.getParameter throws this. (The one caller,
    // Protocol.saveSettingsCookie, returns first: the SignLink has no applet.)
    throw jvm::NullPointerException();
}

int JagString::getHash() {
    int hash = 0;
    for (int c = 0; c < length_; c++) {
        hash = (chars[c] & 0xFF) + jvm::ishl(hash, 5) - hash;
    }
    return hash;
}

int JagString::stringWidth(jvm::Ref<jext::java_awt_FontMetrics> metrics) {
    jvm::String str = jvm::newStringLatin1(chars, 0, length_);
    return metrics->stringWidth(str);
}

jvm::Ref<JagString> JagString::compact() {
    if (!mutable_) {
        throw jvm::IllegalArgumentException();
    }
    if (chars.length() != length_) {
        JArray<int8_t> newChars(length_);
        copy(chars, 0, newChars, 0, length_);
        chars = newChars;
    }
    return Ref<JagString>(this);
}

jvm::Ref<jvm::JObject> JagString::browserControlCall(jvm::Ref<jext::java_applet_Applet> applet) {
    jvm::String str = jvm::newStringLatin1(chars, 0, length_);
    jvm::Ref<jvm::JObject> result = BrowserControl::call(str, applet);
    if (jvm::instanceOf<jvm::JStringBox>(result)) {
        jvm::JArray<int8_t> bytes = jvm::getBytesLatin1(jvm::jcast<jvm::JStringBox>(result)->value);
        result = Ref<jvm::JObject>(decodeString(bytes, bytes.length(), 0));
    }
    return result;
}

int64_t JagString::encode37() {
    int64_t hash = 0LL;
    for (int i = 0; length_ > i && i < 12; i++) {
        int8_t c = chars[i];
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

jvm::Ref<JagString> JagString::toBase37Name() {
    Ref<JagString> name = Base37::decode37(encode37());
    return name == nullptr ? EMPTY_NAME : name;
}

int JagString::encodeString(jvm::JArray<int8_t> dest, int destOff, int len) {
    copy(chars, 0, dest, destOff, len);
    return len;
}

// static initializers, in Java's textual order
void JagString::clinit() {
    EMPTY = parse(jvm::String(""));
    NULL_STRING = parse(jvm::String("null"));
    PERIOD = parse(jvm::String(")3"));
    CHAR_SORT_ORDER = jvm::JArray<int>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27,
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
    EMPTY_NAME = parse(jvm::String(""));
    PERCENT_SIGN = parse(jvm::String("(U"));
    LINE_BREAK = parse(jvm::String("<br>"));
    CLOSE_COLOR_TIMES = parse(jvm::String("<)4col> x"));
    WHITE_COLOR_PREFIX = parse(jvm::String(" <col=ffffff>"));
    GREEN_COLOR_PREFIX = parse(jvm::String(" <col=00ff80>"));
    YELLOW_COLOR_PREFIX = parse(jvm::String(" <col=ffff00>"));
    COMMA = parse(jvm::String(")1"));
    CLOSE_COLOR = parse(jvm::String("<)4col>"));
    CLOSE_PAREN_CLOSE_COLOR = parse(jvm::String("(Y<)4col>"));
    COMMA_SPACE = parse(jvm::String(")1 "));
    HYPHEN = parse(jvm::String(")2"));
    SPACE = parse(jvm::String(" "));
    COLON = parse(jvm::String(":"));
    TIMEZONE = parse(jvm::String(" GMT"));
}

} // namespace rt4
