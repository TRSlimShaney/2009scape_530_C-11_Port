#ifndef RT4_STRINGUTILS_H
#define RT4_STRINGUTILS_H

#include <cstdint>

#include "core/Text.h"

namespace rt4 {

// A number as it is written in the player's language. The value counts the last decimal place:
// 1234 with two of them is 12.34.
Text formatNumber(int language, bool grouped, int decimalPlaces, int64_t value);

} // namespace rt4

#endif
