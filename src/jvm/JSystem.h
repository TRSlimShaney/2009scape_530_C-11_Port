// java.lang.System clocks.
#ifndef RT4_JVM_JSYSTEM_H
#define RT4_JVM_JSYSTEM_H

#include "jtypes.h"

namespace jvm {

jlong currentTimeMillis();  // wall clock, ms since the Unix epoch
jlong nanoTime();           // monotonic, arbitrary origin

} // namespace jvm

#endif
