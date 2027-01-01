#include "core/ErrorLog.h"

#include <cstdio>

namespace rt4 {

void reportError(const std::exception& error) { reportError(std::string("| ") + error.what()); }

void reportError(const std::string& where, const std::exception& error) {
    reportError(std::string("| ") + error.what() + " | " + where);
}

namespace {
std::string& last() {
    static std::string what;
    return what;
}
}

const std::string& lastError() { return last(); }

void reportError(const std::string& what) {
    last() = what;
    std::printf("Error: %s\n", what.c_str());
    std::fflush(stdout);
}

void printLine(const std::string& line) {
    std::printf("%s\n", line.c_str());
    std::fflush(stdout);
}

} // namespace rt4
