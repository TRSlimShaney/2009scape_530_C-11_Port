#include "core/StringUtils.h"

#include <cstdint>
#include <string>

namespace rt4 {

Text formatNumber(int language, bool grouped, int decimalPlaces, int64_t value) {
    enum { ENGLISH, GERMAN, FRENCH, PORTUGUESE };
    const char point = language == ENGLISH ? '.' : ',';
    const char separator = language == ENGLISH ? ',' : language == FRENCH ? '\xA0' : '.';

    std::string digits = std::to_string(value < 0 ? 0 - (uint64_t)value : (uint64_t)value);
    if ((int)digits.size() <= decimalPlaces) digits.insert(0, decimalPlaces + 1 - digits.size(), '0');
    const size_t whole = digits.size() - decimalPlaces;

    std::string text = value < 0 ? "-" : "";
    for (size_t i = 0; i < whole; i++) {
        if (grouped && i > 0 && (whole - i) % 3 == 0) text += separator;
        text += digits[i];
    }
    if (decimalPlaces > 0) text += point + digits.substr(whole);
    return Text(text);
}

} // namespace rt4
