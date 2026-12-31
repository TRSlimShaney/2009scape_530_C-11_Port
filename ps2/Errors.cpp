// Instead of src/core/Errors.cpp, which looks for the names of functions on a PC
#include "core/Errors.h"

namespace rt4 {

int missedChecks() { return 0; }
void noteMissedCheck() {}
void traceError(const std::string&) {}
Error::Error(const char* kind, const std::string& message) : message_(message), text_(message.empty() ? std::string(kind) : kind + (": " + message)) {}

} // namespace rt4
