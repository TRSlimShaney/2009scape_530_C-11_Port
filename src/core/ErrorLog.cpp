#include "core/ErrorLog.h"

#include <cstdio>

namespace rt4 {

void reportError(const std::exception& error) { reportError(std::string("| ") + error.what()); }

void reportError(const std::string& where, const std::exception& error) {
    reportError(std::string("| ") + error.what() + " | " + where);
}

void reportError(const std::string& what) {
    std::printf("Error: %s\n", what.c_str());
    std::fflush(stdout);
}

} // namespace rt4
