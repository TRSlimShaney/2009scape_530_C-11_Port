// Not in the original: the small text files the port keeps for itself, beside the client's preferences.
#ifndef RT4_PORTFILE_H
#define RT4_PORTFILE_H

#include <string>

namespace rt4 {

class PortFile {
public:
    static std::string read(const std::string& name);  // empty when there is none
    static void write(const std::string& name, const std::string& text);
};

} // namespace rt4

#endif
