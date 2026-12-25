#ifndef RT4_STRINGUTILS_H
#define RT4_STRINGUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class StringUtils : public jvm::JObject {
public:
    static Ref<JagString> ZERO_STRING;
    static Ref<JagString> nonBreakingSpace;
    static Ref<JagString> ASTERISK;
    static Ref<JagString> MINUS_SIGN;
    static Ref<JagString> PERIOD;
    static Ref<JagString> COMMA;

    StringUtils();
    virtual ~StringUtils();

    static Ref<JagString> toString(int value);
    static Ref<JagString> formatNumber(int locale, bool useGrouping, int decimalPlaces, int64_t value);

    static void clinit();
};

} // namespace rt4

#endif
