#include "rt4/TracingException.h"

#include <cstdio>

namespace rt4 {

TracingException::TracingException() {
}

TracingException::~TracingException() {
}

void TracingException::report(const jvm::String& message, const jvm::Throwable& throwable) {
    reportString(&message, &throwable);
}

void TracingException::report(const jvm::String& message, std::nullptr_t) {
    reportString(&message, nullptr);
}

void TracingException::reportString(const jvm::String* message, const jvm::Throwable* throwable) {
    // Java: message == null is passed as an empty String by the translated callers.
    jvm::String errorStr;
    if (throwable != nullptr) {
        errorStr = getStackTraceString(*throwable);
    }
    if (message != nullptr && !message->empty()) {
        if (throwable != nullptr) {
            errorStr = errorStr + " | ";
        }
        errorStr = errorStr + *message;
    }
    printError(errorStr);
    // The Java client then uploads the report to clienterror.ws, but only when it runs as an applet
    // (GameShell.signLink2.applet != null). The application never does, and neither does the port.
}

void TracingException::printError(jvm::String error) {
    std::printf("Error: %s\n", replaceAll("%0a", "\n", error).c_str());
    std::fflush(stdout);
}

// Java appends the class.method(line) of each stack frame; C++ has no stack trace, so this is the
// exception's toString() followed by the frame separator.
jvm::String TracingException::getStackTraceString(const jvm::Throwable& throwable) {
    return jvm::String("| ") + throwable.what();
}

jvm::String TracingException::replaceAll(jvm::String target, jvm::String replacement, jvm::String str) {
    for (std::string::size_type idx = str.find(target); idx != std::string::npos; idx = str.find(target, idx + replacement.length())) {
        str = str.substr(0, idx) + replacement + str.substr(target.length() + idx);
    }
    return str;
}

} // namespace rt4
