#ifndef RT4_STRINGUTILS_H
#define RT4_STRINGUTILS_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class StringUtils {
public:

    static Text toString(int value);
    static Text formatNumber(int locale, bool useGrouping, int decimalPlaces, int64_t value);
};

} // namespace rt4

#endif
