#ifndef RT4_BASE37_H
#define RT4_BASE37_H

#include <cstdint>

#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

class Base37 {
public:
    static Array<int8_t> DECODE_CHARS;

    static Text decode37(int64_t value);
};

} // namespace rt4

#endif
