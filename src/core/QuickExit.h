#ifndef RT4_CORE_QUICKEXIT_H
#define RT4_CORE_QUICKEXIT_H

namespace rt4 {

// Ends the program without destroying what is static, which other threads may still use.
[[noreturn]] void quickExit(int code);
extern void (*beforeQuickExit)();  // null, or what to do first: tests/support/FuncCoverage.cpp has that

} // namespace rt4

#endif
