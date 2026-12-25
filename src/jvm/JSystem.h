// java.lang.System clocks and exit.
#ifndef RT4_JVM_JSYSTEM_H
#define RT4_JVM_JSYSTEM_H

#include <cstdint>

namespace jvm {

int64_t currentTimeMillis();  // wall clock, ms since the Unix epoch
int64_t nanoTime();           // monotonic, arbitrary origin


} // namespace jvm

#endif
