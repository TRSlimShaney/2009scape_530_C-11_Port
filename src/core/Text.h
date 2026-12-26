// Text in the game's own character set (Latin-1, with a few Windows-1252 letters), one byte a letter.
//
// A Text may also be missing, which isn't the same as empty: an item without a name, an option that
// isn't there. A missing Text equals nullptr; asking anything else of it throws.
#ifndef RT4_CORE_TEXT_H
#define RT4_CORE_TEXT_H

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>

#include "core/Array.h"


namespace rt4 {

class Text {
public:
    Text() : present_(false) {}
    Text(std::nullptr_t) : present_(false) {}
    Text(const char* latin1) : value_(latin1), present_(true) {}
    explicit Text(std::string latin1) : value_(std::move(latin1)), present_(true) {}

    static Text number(int64_t value);
    static Text signedNumber(int value);                              // with a + when it isn't negative
    static Text fromBytes(const Array<int8_t>& data, int from, int length);  // zero bytes are left out
    static Text fromUtf8(const std::string& utf8);                    // letters the game lacks become ?
    static Text ipAddress(int ip);
    static Text join(std::initializer_list<Text> parts);              // in the order given; a missing one reads "null"
    static Text join(const Array<Text>& parts, int from, int count);

    bool isMissing() const { return !present_; }
    bool isEmpty() const { return bytes().empty(); }
    int length() const { return (int)bytes().size(); }
    int charAt(int index) const;  // 0 to 255
    const std::string& bytes() const {
        if (!present_) throwMissing();
        return value_;
    }
    std::string toUtf8() const;
    Array<int8_t> toByteArray() const;

    Text& operator+=(const Text& other);  // a missing Text reads "null"
    Text& append(int letter);             // 1 to 255

    bool equalsIgnoreCase(const Text& other) const;
    bool startsWith(const Text& prefix) const;
    bool startsWithIgnoreCase(const Text& prefix) const;
    bool endsWith(const Text& suffix) const;
    int indexOf(const Text& other, int from = 0) const;  // -1 when it isn't there
    int indexOf(int letter, int from) const;
    int compare(const Text& other) const;                // -1, 0 or 1, by letter value
    int compareAlphabetically(const Text& other) const;  // -1, 0 or 1, as the game sorts names

    Text substring(int from) const { return substring(from, length()); }
    Text substring(int from, int to) const;
    Text trim() const;
    Text reverse() const;
    Text replaceAll(const Text& search, const Text& replacement) const;
    Array<Text> split(char separator) const;
    Text toLowerCase() const;
    Text toSentenceCase() const;  // capitals only where a sentence starts, as chat is shown
    Text toTitleCase() const;     // a capital first, and after each _, which becomes a space
    Text toPlayerName() const;    // only what a name can hold; empty when nothing is left

    bool isNumber() const;
    int toNumber(int radix = 10) const;  // throws NumberFormatException
    int hash() const;                    // how the cache's files are found by name
    int64_t hash64() const;
    int64_t toBase37() const;            // a player's name as the server knows it

private:
    [[noreturn]] static void throwMissing();

    std::string value_;
    bool present_;
};

inline bool operator==(const Text& a, const Text& b) {
    return a.isMissing() || b.isMissing() ? a.isMissing() && b.isMissing() : a.bytes() == b.bytes();
}
inline bool operator!=(const Text& a, const Text& b) { return !(a == b); }
inline bool operator==(const Text& a, std::nullptr_t) { return a.isMissing(); }
inline bool operator!=(const Text& a, std::nullptr_t) { return !a.isMissing(); }
inline bool operator==(const Text& a, const char* b) { return !a.isMissing() && a.bytes() == b; }
inline bool operator!=(const Text& a, const char* b) { return !(a == b); }

inline Text operator+(Text a, const Text& b) {
    if (a.isMissing()) a = "null";
    return a += b;
}

} // namespace rt4

#endif
