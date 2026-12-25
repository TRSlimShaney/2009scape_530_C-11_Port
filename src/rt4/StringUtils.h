#ifndef RT4_STRINGUTILS_H
#define RT4_STRINGUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class StringUtils : public jvm::JObject {
public:
    static jvm::Ref<JagString> ZERO_STRING;
    static jvm::Ref<JagString> nonBreakingSpace;
    static jvm::Ref<JagString> ASTERISK;
    static jvm::Ref<JagString> MINUS_SIGN;
    static jvm::Ref<JagString> PERIOD;
    static jvm::Ref<JagString> COMMA;

    StringUtils();
    virtual ~StringUtils();

    static jvm::Ref<JagString> toString(int value);
    static jvm::Ref<JagString> formatNumber(int locale, bool useGrouping, int decimalPlaces, int64_t value);

    static void clinit();
};

} // namespace rt4

#endif
