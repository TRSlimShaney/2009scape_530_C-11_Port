// Things to do before std::_Exit, which the tests and the client use to leave without running
// static destructors (as a JVM does) and which also skips atexit handlers.
#ifndef RT4_JVM_QUICKEXIT_H
#define RT4_JVM_QUICKEXIT_H

namespace jvm {

// Set by src/jvm/FuncCoverage.cpp (CMake option RT4_FUNC_COVERAGE) to write its report; null otherwise.
extern void (*beforeQuickExit)();

inline void runBeforeQuickExit() {
    if (beforeQuickExit) beforeQuickExit();
}

}  // namespace jvm

#endif
