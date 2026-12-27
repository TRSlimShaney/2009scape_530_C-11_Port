#include "core/Base37.h"

#include <cstdint>
#include <string>

#include "core/Text.h"

namespace rt4 {

namespace {
const char DIGITS[] = "_abcdefghijklmnopqrstuvwxyz0123456789";
}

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
            name[(size_t)len] = DIGITS[prev - value * 37LL];
        }
        return Text(name);
    }
}

} // namespace rt4
