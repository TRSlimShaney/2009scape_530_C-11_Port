#ifndef RT4_CHARUTILS_H
#define RT4_CHARUTILS_H

namespace rt4 {

// Letters of the game's character set (see Text), by number.
namespace letters {

inline bool isLetter(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }  // of the English alphabet
inline bool isDigit(int c) { return c >= '0' && c <= '9'; }
inline bool isLetterOrDigit(int c) { return isLetter(c) || isDigit(c); }
inline bool isPrintable(int c) {
    return (c >= 32 && c <= 126) || (c >= 160 && c <= 255) || c == 128 || c == 140 || c == 151 || c == 156 || c == 159;
}
inline int toUpperCase(int c) {
    if ((c >= 'a' && c <= 'z') || (c >= 224 && c <= 254 && c != 247)) return c - 32;
    return c == 255 ? 159 : c == 156 ? 140 : c;
}
inline int toLowerCase(int c) {
    if ((c >= 'A' && c <= 'Z') || (c >= 192 && c <= 222 && c != 215)) return c + 32;
    return c == 159 ? 255 : c == 140 ? 156 : c;
}

} // namespace letters
} // namespace rt4

#endif
