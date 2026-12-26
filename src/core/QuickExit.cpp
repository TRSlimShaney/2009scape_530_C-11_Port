#include "core/QuickExit.h"

#include <cstdio>
#include <cstdlib>

namespace rt4 {

void (*beforeQuickExit)() = nullptr;

void quickExit(int code) {
    if (beforeQuickExit != nullptr) beforeQuickExit();
    std::fflush(stdout);
    std::fflush(stderr);
    std::_Exit(code);
}

} // namespace rt4
