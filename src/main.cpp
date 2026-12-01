// Entry point. Runs the static initializers, then the Java client's main().
// While the port is incomplete, the first stub reached reports itself and exits.
#include <cstdio>
#include "jvm/jvm.h"
#include "rt4/client.h"

namespace rt4 { void clinitAll(); }

int main(int argc, char** argv) {
    try {
        rt4::clinitAll();
        jvm::JArray<jvm::String> args(argc > 0 ? argc - 1 : 0);
        for (int i = 1; i < argc; ++i) args[i - 1] = argv[i];
        rt4::client::main_(args);
    } catch (const jvm::NotPorted& e) {
        std::fprintf(stderr, "rt4: reached unported code: %s\n", e.what());
        return 3;
    } catch (const jvm::Throwable& e) {
        std::fprintf(stderr, "rt4: uncaught %s\n", e.what());
        return 1;
    }
    return 0;
}
