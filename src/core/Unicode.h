#ifndef RT4_CORE_UNICODE_H
#define RT4_CORE_UNICODE_H

#include <string>

namespace rt4 {
namespace unicode {

std::u16string fromUtf8(const std::string& s);
std::string toUtf8(const std::u16string& s);
std::string toLatin1(const std::string& utf8);  // letters it lacks become ?
std::string fromLatin1(const std::string& s);   // to UTF-8

} // namespace unicode
} // namespace rt4

#endif
