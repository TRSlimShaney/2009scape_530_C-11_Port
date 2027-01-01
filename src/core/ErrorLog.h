#ifndef RT4_CORE_ERRORLOG_H
#define RT4_CORE_ERRORLOG_H

#include <exception>
#include <string>

namespace rt4 {

// Writes an error to the standard output, with what the program was at. The game goes on.
void reportError(const std::exception& error);
void reportError(const std::string& where, const std::exception& error);
void reportError(const std::string& what);
const std::string& lastError();  // that was reported; empty if none was

void printLine(const std::string& line);  // on the standard output

} // namespace rt4

#endif
