// rt4/StringUtils.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/StringUtils.h"

#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- StringUtils -----------------------------------------------------------

jvm::Ref<JagString> StringUtils::ZERO_STRING;
jvm::Ref<JagString> StringUtils::nonBreakingSpace;
jvm::Ref<JagString> StringUtils::ASTERISK;
jvm::Ref<JagString> StringUtils::MINUS_SIGN;
jvm::Ref<JagString> StringUtils::PERIOD;
jvm::Ref<JagString> StringUtils::COMMA;

StringUtils::StringUtils() {
}

StringUtils::~StringUtils() {
}

// client!vf.a (IB)Lclient!na;
jvm::Ref<JagString> StringUtils::toString(jint value) {
    return value >= 999999999 ? StringUtils::ASTERISK : JagString::parseInt(value);
}

// client!oj.a (IZIJI)Lclient!na;
jvm::Ref<JagString> StringUtils::formatNumber(jint locale, jboolean useGrouping, jint decimalPlaces, jlong value) {
    jvm::Ref<JagString> sign = JagString::allocate(0);
    if (value < INT64_C(0)) {
        value = -value;
        sign->appendString(StringUtils::MINUS_SIGN);
    }
    jvm::Ref<JagString> groupSep = StringUtils::COMMA;
    jvm::Ref<JagString> decimalSep = StringUtils::PERIOD;
    if (locale == 1) {
        groupSep = StringUtils::PERIOD;
        decimalSep = StringUtils::COMMA;
    }
    if (locale == 2) {
        decimalSep = StringUtils::COMMA;
        groupSep = StringUtils::nonBreakingSpace;
    }
    if (locale == 3) {
        groupSep = StringUtils::PERIOD;
        decimalSep = StringUtils::COMMA;
    }
    jvm::Ref<JagString> fractionalPart = JagString::allocate(0);
    jint digitCount = 0;
    for (digitCount = 0; digitCount < decimalPlaces; digitCount++) {
        fractionalPart->appendString(JagString::parseInt((jint)(value % INT64_C(10))));
        value /= INT64_C(10);
    }
    digitCount = 0;
    jvm::Ref<JagString> integerPart;
    if (value == INT64_C(0)) {
        integerPart = StringUtils::ZERO_STRING;
    } else {
        jvm::Ref<JagString> digits = JagString::allocate(0);
        while (value > INT64_C(0)) {
            if (useGrouping && digitCount != 0 && digitCount % 3 == 0) {
                digits->appendString(groupSep);
            }
            digits->appendString(JagString::parseInt((jint)(value % INT64_C(10))));
            digitCount++;
            value /= INT64_C(10);
        }
        integerPart = digits;
    }
    if (fractionalPart->length() > 0) {
        fractionalPart->appendString(decimalSep);
    }
    return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{sign, integerPart->reverse(), fractionalPart->reverse()});
}

// static initializers, in Java's textual order
void StringUtils::clinit() {
    ZERO_STRING = JagString::parse(jvm::String("0"));
    nonBreakingSpace = JagString::getNbsp();
    ASTERISK = JagString::parse(jvm::String("(Z"));
    MINUS_SIGN = JagString::parse(jvm::String(")2"));
    PERIOD = JagString::parse(jvm::String(")3"));
    COMMA = JagString::parse(jvm::String(")1"));
}


} // namespace rt4
