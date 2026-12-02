// rt4/TracingException.java -> C++11. Hand-ported.
#ifndef RT4_TRACINGEXCEPTION_H
#define RT4_TRACINGEXCEPTION_H

#include <cstddef>
#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

// client!ld
// Nothing in rt4 throws a TracingException (the deobfuscator removed the wrapping), so only the
// static helpers are kept. Callers pass the caught jvm::Throwable, or nullptr where Java passed null.
class TracingException : public jext::java_lang_RuntimeException {  // Java class
public:
    jvm::String message;  // client!ld.e Ljava/lang/String;

    TracingException();
    virtual ~TracingException();

    // client!ha.a (Ljava/lang/String;Ljava/lang/Throwable;B)V
    static void report(const jvm::String& message, const jvm::Throwable& throwable);
    static void report(const jvm::String& message, std::nullptr_t);
    static void report(std::nullptr_t, const jvm::Throwable& throwable) { report(jvm::String(), throwable); }
    static void printError(jvm::String error);  // client!af.a (ILjava/lang/String;)V
    static jvm::String getStackTraceString(const jvm::Throwable& throwable);  // client!hi.a (ILjava/lang/Throwable;)Ljava/lang/String;
    static jvm::String replaceAll(jvm::String target, jvm::String replacement, jvm::String str);  // client!da.a (Ljava/lang/String;Ljava/lang/String;ILjava/lang/String;)Ljava/lang/String;

private:
    static void reportString(const jvm::String* message, const jvm::Throwable* throwable);
};

} // namespace rt4

#endif
