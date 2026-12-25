// Entry point. The main thread owns the platform layer (SDL) and runs its event loop, as AWT's
// event dispatch thread did; client.main() creates the frame and starts the game thread.
//
//   rt4 [-Dkey=value ...] [--config <path>] [--help] [worldListId modeWhat language game]
//
// -D options set the Java system properties the client reads (clientFps, clientHomeOverride, ...).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <exception>
#include <string>
#include <vector>
#include "jvm/jvm.h"
#include "platform/Platform.h"
#include "client/client.h"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace rt4 { void clinitAll(); }

int main(int argc, char** argv) {
    platform::keepArguments(argv);
    std::vector<std::string> rest;
    for (int i = 1; i < argc; ++i) {
        if (std::strncmp(argv[i], "-D", 2) == 0) {
            std::string kv(argv[i] + 2);
            std::string::size_type eq = kv.find('=');
            platform::setProperty(kv.substr(0, eq), eq == std::string::npos ? std::string() : kv.substr(eq + 1));
        } else {
            rest.push_back(argv[i]);
        }
    }
    // With RT4_TRACE=terminate or RT4_TRACE=crash (or *), an uncaught C++ exception or a crash
    // prints the native stack first.
    std::set_terminate([]() {
        jvm::Throwable::traceThrowable("std::terminate");
        std::abort();
    });
#if defined(_WIN32)
    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* info) -> LONG {
        char what[64];
        std::snprintf(what, sizeof what, "crash: exception 0x%08lx", (unsigned long)info->ExceptionRecord->ExceptionCode);
        jvm::Throwable::traceThrowable(what);
        return EXCEPTION_CONTINUE_SEARCH;
    });
#endif
    if (!platform::init()) return 1;
    try {
        rt4::clinitAll();
        jvm::JArray<jvm::String> args((int)rest.size());
        for (size_t i = 0; i < rest.size(); ++i) args[(int)i] = rest[i];
        rt4::client::main_(args);
    } catch (const jvm::NotPorted& e) {
        std::fprintf(stderr, "rt4: reached unported code: %s\n", e.what());
        return 3;
    } catch (const jvm::Throwable& e) {
        std::fprintf(stderr, "rt4: uncaught %s\n", e.what());
        return 1;
    }
    return platform::runEventLoop();
}
