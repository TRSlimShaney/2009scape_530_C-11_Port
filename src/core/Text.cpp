#include "core/Text.h"

#include "core/Base37.h"

namespace rt4 {

namespace {

// Where each letter comes in the alphabet, accented ones next to the plain ones.
const uint8_t SORT_ORDER[256] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23,
    24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
    48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 73, 74, 76, 78, 83, 84,
    85, 86, 91, 92, 93, 94, 95, 97, 103, 104, 105, 106, 107, 108, 113, 114, 115, 116, 118, 119, 120, 121, 122, 123,
    124, 125, 133, 134, 136, 138, 143, 144, 145, 146, 151, 152, 153, 154, 155, 157, 163, 164, 165, 166, 168, 169, 174, 175,
    176, 177, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 97, 199, 200, 201,
    202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 157, 215, 216, 117, 218, 219, 220, 221, 222, 223, 224, 225,
    226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249,
    66, 66, 66, 66, 66, 66, 65, 75, 79, 79, 79, 79, 87, 87, 87, 87, 77, 96, 98, 98, 98, 98, 98, 250,
    251, 109, 109, 109, 109, 117, 252, 167, 126, 126, 126, 126, 126, 126, 125, 135, 139, 139, 139, 139, 147, 147, 147, 147,
    137, 156, 158, 158, 158, 158, 158, 253, 254, 170, 170, 170, 170, 178, 255, 178,
};

// The letters that sort as two: ae, oe and ss.
bool isDoubleLetter(int c) { return c == 0xC6 || c == 0xE6 || c == 0x9C || c == 0x8C || c == 0xDF; }

int secondLetter(int c) {
    if (c == 0x9C || c == 0xE6) return 'e';
    if (c == 0x8C || c == 0xC6) return 'E';
    if (c == 0xDF) return 's';
    return 0;
}

bool isUpper(uint8_t c) { return (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7); }
bool isLower(uint8_t c) { return (c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7); }
char lower(char c) { return isUpper((uint8_t)c) ? (char)(c + 32) : c; }
bool isBlank(uint8_t c) { return c <= ' ' || c == 0xA0; }

// The number written in the text, in the given radix. False when it isn't one or is too big.
bool parse(const std::string& s, int radix, int& result) {
    const bool negative = !s.empty() && s[0] == '-';
    size_t i = negative || (!s.empty() && s[0] == '+') ? 1 : 0;
    if (i == s.size()) return false;
    int64_t value = 0;
    for (; i < s.size(); i++) {
        const uint8_t c = (uint8_t)s[i];
        int digit;
        if (c >= '0' && c <= '9') digit = c - '0';
        else if (c >= 'A' && c <= 'Z') digit = c - 'A' + 10;
        else if (c >= 'a' && c <= 'z') digit = c - 'a' + 10;
        else return false;
        if (digit >= radix) return false;
        value = value * radix + (negative ? -digit : digit);
        if (value < INT32_MIN || value > INT32_MAX) return false;
    }
    result = (int)value;
    return true;
}

} // namespace

void Text::throwMissing() { throw jvm::NullPointerException(); }

Text Text::number(int64_t value) { return Text(std::to_string((long long)value)); }

Text Text::signedNumber(int value) { return Text((value < 0 ? "" : "+") + std::to_string(value)); }

Text Text::fromBytes(const JArray<int8_t>& data, int from, int length) {
    std::string s;
    s.reserve((size_t)length);
    for (int i = from; i < from + length; i++) {
        if (data[i] != 0) s += (char)data[i];
    }
    return Text(std::move(s));
}

Text Text::fromUtf8(const jvm::String& utf8) {
    std::string s;
    for (char c : jvm::toLatin1(utf8)) {
        if (c != 0) s += c;
    }
    return Text(std::move(s));
}

Text Text::ipAddress(int ip) {
    return number((ip >> 24) & 0xFF) + "." + number((ip >> 16) & 0xFF) + "." + number((ip >> 8) & 0xFF) + "." + number(ip & 0xFF);
}

Text Text::join(std::initializer_list<Text> parts) {
    Text result("");
    for (const Text& part : parts) result += part;
    return result;
}

Text Text::join(const JArray<Text>& parts, int from, int count) {
    Text result("");
    for (int i = 0; i < count; i++) result += parts[from + i];
    return result;
}

int Text::charAt(int index) const {
    const std::string& s = bytes();
    if (index < 0 || (size_t)index >= s.size()) throw jvm::ArrayIndexOutOfBoundsException(std::to_string(index));
    return (uint8_t)s[(size_t)index];
}

jvm::String Text::toUtf8() const { return jvm::fromLatin1((const int8_t*)bytes().data(), length()); }

JArray<int8_t> Text::toByteArray() const {
    JArray<int8_t> result(length());
    for (int i = 0; i < result.length(); i++) result[i] = (int8_t)value_[(size_t)i];
    return result;
}

Text& Text::operator+=(const Text& other) {
    bytes();
    if (other.isMissing()) value_ += "null";
    else value_ += other.value_;
    return *this;
}

Text& Text::append(int letter) {
    if (letter <= 0 || letter > 255) throw jvm::IllegalArgumentException("invalid char:" + std::to_string(letter));
    bytes();
    value_ += (char)letter;
    return *this;
}

bool Text::equalsIgnoreCase(const Text& other) const { return !other.isMissing() && length() == other.length() && startsWithIgnoreCase(other); }

bool Text::startsWith(const Text& prefix) const { return bytes().compare(0, prefix.bytes().size(), prefix.value_) == 0; }

bool Text::startsWithIgnoreCase(const Text& prefix) const {
    if (length() < prefix.length()) return false;
    for (size_t i = 0; i < prefix.value_.size(); i++) {
        if (lower(value_[i]) != lower(prefix.value_[i])) return false;
    }
    return true;
}

bool Text::endsWith(const Text& suffix) const {
    return length() >= suffix.length() && value_.compare(value_.size() - suffix.value_.size(), std::string::npos, suffix.value_) == 0;
}

int Text::indexOf(const Text& other, int from) const {
    const size_t start = (size_t)(from < 0 ? 0 : from);
    if (start >= bytes().size()) return other.bytes().empty() ? length() : -1;
    const size_t at = value_.find(other.bytes(), start);
    return at == std::string::npos ? -1 : (int)at;
}

int Text::indexOf(int letter, int from) const {
    const size_t at = bytes().find((char)letter, (size_t)from);
    return at == std::string::npos ? -1 : (int)at;
}

int Text::compare(const Text& other) const {
    const int c = bytes().compare(other.bytes());  // char_traits compares letters as unsigned
    return c < 0 ? -1 : c > 0 ? 1 : 0;
}

int Text::compareAlphabetically(const Text& other) const {
    const std::string &a = bytes(), &b = other.bytes();
    size_t aLeft = a.size(), bLeft = b.size(), aLength = aLeft, bLength = bLeft, aAt = 0, bAt = 0;
    int aLetter = 0, bLetter = 0;
    while (aLeft != 0 && bLeft != 0) {
        const int aSecond = secondLetter(aLetter), bSecond = secondLetter(bLetter);
        aLetter = aSecond != 0 ? aSecond : aAt < a.size() ? (uint8_t)a[aAt++] : 0;
        if (isDoubleLetter(aLetter)) aLength++;
        else aLeft--;
        bLetter = bSecond != 0 ? bSecond : bAt < b.size() ? (uint8_t)b[bAt++] : 0;
        if (isDoubleLetter(bLetter)) bLength++;
        else bLeft--;
        if (SORT_ORDER[aLetter] != SORT_ORDER[bLetter]) return SORT_ORDER[aLetter] < SORT_ORDER[bLetter] ? -1 : 1;
    }
    return aLength < bLength ? -1 : aLength > bLength ? 1 : 0;
}

Text Text::substring(int from, int to) const {
    if (from < 0 || from > to || to > length()) throw jvm::ArrayIndexOutOfBoundsException(std::to_string(from) + " to " + std::to_string(to));
    return Text(value_.substr((size_t)from, (size_t)(to - from)));
}

Text Text::trim() const {
    int from = 0, to = length();
    while (from < to && isBlank((uint8_t)value_[(size_t)from])) from++;
    while (to > from && isBlank((uint8_t)value_[(size_t)to - 1])) to--;
    return substring(from, to);
}

Text Text::reverse() const { return Text(std::string(bytes().rbegin(), bytes().rend())); }

Text Text::replaceAll(const Text& search, const Text& replacement) const {
    std::string result;
    int at = 0;
    for (int found; (found = indexOf(search, at)) >= 0; at = found + search.length()) {
        result.append(value_, (size_t)at, (size_t)(found - at));
        result += replacement.bytes();
    }
    result.append(value_, (size_t)at, std::string::npos);
    return Text(std::move(result));
}

JArray<Text> Text::split(char separator) const {
    int count = 1;
    for (char c : bytes()) count += c == separator;
    JArray<Text> parts(count);
    size_t from = 0;
    for (int i = 0; i < count; i++) {
        const size_t to = i == count - 1 ? value_.size() : value_.find(separator, from);
        parts[i] = Text(value_.substr(from, to - from));
        from = to + 1;
    }
    return parts;
}

Text Text::toLowerCase() const {
    std::string s = bytes();
    for (char& c : s) c = lower(c);
    return Text(std::move(s));
}

Text Text::toSentenceCase() const {
    enum { IN_WORD, BETWEEN_WORDS, SENTENCE_START } state = SENTENCE_START;
    std::string s = bytes();
    for (char& c : s) {
        if (isLower((uint8_t)c)) {
            if (state == SENTENCE_START) c = (char)(c - 32);
            state = IN_WORD;
        } else if (isUpper((uint8_t)c)) {
            if (state == IN_WORD) c = (char)(c + 32);
            state = IN_WORD;
        } else if (c == '.' || c == '!' || c == '?') {
            state = SENTENCE_START;
        } else if (c != ' ' || state != SENTENCE_START) {
            state = BETWEEN_WORDS;
        }
    }
    return Text(std::move(s));
}

Text Text::toTitleCase() const {
    std::string s = bytes();
    bool wordStart = true;
    for (char& c : s) {
        const bool separator = c == '_';
        if (separator) c = ' ';
        else if (wordStart && c >= 'a' && c <= 'z') c = (char)(c - 32);
        wordStart = separator;
    }
    return Text(std::move(s));
}

Text Text::toPlayerName() const {
    const Text name = Base37::decode37(toBase37());
    return name == nullptr ? Text("") : name;
}

bool Text::isNumber() const {
    int ignored;
    return parse(bytes(), 10, ignored);
}

int Text::toNumber(int radix) const {
    int result;
    if (!parse(bytes(), radix, result)) throw jvm::NumberFormatException();
    return result;
}

int Text::hash() const {
    uint32_t hash = 0;
    for (char c : bytes()) hash = hash * 31 + (uint8_t)c;
    return (int)hash;
}

int64_t Text::hash64() const {
    uint64_t hash = 0;
    for (char c : bytes()) hash = hash * 31 + (uint8_t)c;
    return (int64_t)hash;
}

int64_t Text::toBase37() const {
    int64_t name = 0;
    for (size_t i = 0; i < bytes().size() && i < 12; i++) {
        const char c = value_[i];
        name *= 37;
        if (c >= 'A' && c <= 'Z') name += c - 'A' + 1;
        else if (c >= 'a' && c <= 'z') name += c - 'a' + 1;
        else if (c >= '0' && c <= '9') name += c - '0' + 27;
    }
    while (name != 0 && name % 37 == 0) name /= 37;
    return name;
}

} // namespace rt4
