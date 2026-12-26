#include "core/Base37.h"

#include <cstdint>
#include <string>

#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

Array<int8_t> Base37::DECODE_CHARS = Array<int8_t>{
    95, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118,
    119, 120, 121, 122, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57};

Text Base37::decode37(int64_t value) {
    if (value <= 0LL || value >= 6582952005840035281LL) {
        return nullptr;
    } else if (value % 37LL == 0LL) {
        return nullptr;
    } else {
        int len = 0;
        int64_t temp = value;
        while (temp != 0LL) {
            temp /= 37LL;
            len++;
        }
        std::string name((size_t)len, 0);
        while (value != 0LL) {
            int64_t prev = value;
            value /= 37LL;
            len--;
            name[(size_t)len] = (char)DECODE_CHARS[(int)(prev - value * 37LL)];
        }
        return Text(name);
    }
}

} // namespace rt4
