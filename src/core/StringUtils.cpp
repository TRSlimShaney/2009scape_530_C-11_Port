#include "core/StringUtils.h"

#include "core/Text.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Text StringUtils::toString(int value) {
    return value >= 999999999 ? "*" : Text::number(value);
}

Text StringUtils::formatNumber(int locale, bool useGrouping, int decimalPlaces, int64_t value) {
    Text sign = "";
    if (value < INT64_C(0)) {
        value = -value;
        sign += "-";
    }
    Text groupSep = ",";
    Text decimalSep = ".";
    if (locale == 1) {
        groupSep = ".";
        decimalSep = ",";
    }
    if (locale == 2) {
        decimalSep = ",";
        groupSep = "\xA0";
    }
    if (locale == 3) {
        groupSep = ".";
        decimalSep = ",";
    }
    Text fractionalPart = "";
    int digitCount = 0;
    for (digitCount = 0; digitCount < decimalPlaces; digitCount++) {
        fractionalPart += Text::number((int)(value % INT64_C(10)));
        value /= INT64_C(10);
    }
    digitCount = 0;
    Text integerPart;
    if (value == INT64_C(0)) {
        integerPart = "0";
    } else {
        Text digits = "";
        while (value > INT64_C(0)) {
            if (useGrouping && digitCount != 0 && digitCount % 3 == 0) {
                digits += groupSep;
            }
            digits += Text::number((int)(value % INT64_C(10)));
            digitCount++;
            value /= INT64_C(10);
        }
        integerPart = digits;
    }
    if (fractionalPart.length() > 0) {
        fractionalPart += decimalSep;
    }
    return sign + integerPart.reverse() + fractionalPart.reverse();
}

} // namespace rt4
