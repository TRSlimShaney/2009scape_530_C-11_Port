// Entry point. The main thread owns the platform layer (SDL) and runs its event loop, as AWT's
// event dispatch thread did; client.main() creates the frame and starts the game thread.
//
//   rt4 [-Dkey=value ...] [--config <path>] [--help] [worldListId modeWhat language game]
//
// -D options set the Java system properties the client reads (clientFps, clientHomeOverride, ...).
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "jvm/jvm.h"
#include "platform/Platform.h"
#include "rt4/client.h"

namespace rt4 { void clinitAll(); }

int main(int argc, char** argv) {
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
    if (!platform::init()) return 1;
    try {
        rt4::clinitAll();
        jvm::JArray<jvm::String> args((jint)rest.size());
        for (size_t i = 0; i < rest.size(); ++i) args[(jint)i] = rest[i];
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
