#ifndef RT4_CORE_OPTIONS_H
#define RT4_CORE_OPTIONS_H

#include <string>

namespace rt4 {
namespace options {

// What the program was started with: -Dname=value
void set(const std::string& name, const std::string& value);
bool get(const std::string& name, std::string& value);  // false if it isn't there
std::string get(const std::string& name);               // empty then

} // namespace options
} // namespace rt4

#endif
