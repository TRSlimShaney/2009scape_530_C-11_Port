#ifndef RT4_TRACINGEXCEPTION_H
#define RT4_TRACINGEXCEPTION_H

#include <cstddef>
#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

// Nothing in rt4 throws a TracingException (the deobfuscator removed the wrapping), so only the
// static helpers are kept. Callers pass the caught jvm::Throwable, or nullptr where Java passed null.
class TracingException : public jext::java_lang_RuntimeException {
public:
    jvm::String message;

    TracingException();
    virtual ~TracingException();

    static void report(const jvm::String& message, const jvm::Throwable& throwable);
    static void report(const jvm::String& message, std::nullptr_t);
    static void report(std::nullptr_t, const jvm::Throwable& throwable) { report(jvm::String(), throwable); }
    static void printError(jvm::String error);
    static jvm::String getStackTraceString(const jvm::Throwable& throwable);
    static jvm::String replaceAll(jvm::String target, jvm::String replacement, jvm::String str);

private:
    static void reportString(const jvm::String* message, const jvm::Throwable* throwable);
};

} // namespace rt4

#endif
